"""How the compiler chose a function's registers and stack slots, and which other choice gives the original's code.
Runs wcc386 under the Windows debug API (cgtemps.py) and reads, from the code generator:
- each pass of the register allocator: the values waiting for a register ("conflicts") in the order it serves them, highest
  savings first, with name, savings, source lines, registers already taken by their neighbours, and what each one got;
- the stack temps in the order they get their slots.
With --solve it goes on to change those orders inside the compiler and looks for the smallest change that gives the original's
instructions. That says what the source has to bring about: two values the other way round with equal savings is a matter of
which temp the compiler creates first; with different savings, one of them is used once more or less in the original.
With --ir it prints the code generator's intermediate code instead: every block and instruction (opcode, type, operands, result,
source line) before register allocation and again after the stack slots are assigned.
Usage: python tools/cgtrace.py <src/file.c> <hex address> [--solve [rounds] | --ir]"""
import collections, csv, difflib, functools, itertools, os, pathlib, re, shutil, struct, sys
sys.path.insert(0, os.path.dirname(__file__))
import capstone, pefile
import cgtemps, jobs, match

ROOT = match.ROOT
CONFLICTS, SORTED_CONFLICTS, GIVEN = 0x694720ea, 0x694720ef, 0x69471f51  # before and after SortConflicts' SortList; after GiveRegister's GiveBestReg
SPILL = 0x69471e06  # PutInMemory (OW regalloc.c, at 0x69471e00), EAX = the conflict that gets no register
TEMPS, TEMPS_SORTED, TEMPS_DONE = 0x6946f0c2, 0x6946f0c7, 0x6946f12a  # AssignOtherLocals' SortList, after it; its end
LAST_TEMP, NAMES_TEMP = cgtemps.LAST_TEMP, cgtemps.NAMES_TEMP
SYMBOLS, LOW_SYMBOLS, NUM_LOW_SYMBOLS = 0x6949b110, 0x6949d7f0, 0x6949d7f4  # the front end's symbol blocks
NO_LOCATION = 0x7fffffff
HEAD_BLOCK = 0x6949fd28  # HeadBlock: block.next_block at +0x2c; instruction: next +4, line +0x20, opcode +0x24, result +0x34,
# id +0x38, type +0x3c, number of operands +0x43, operands +0x48 (one field fewer than OW's inslist.h); names: class +4 (constant, memory, temp, register, indexed)
OPCODES = ('NOP ADD EXT_ADD SUB EXT_SUB MUL EXT_MUL DIV MOD AND OR XOR RSHIFT LSHIFT POW P5DIV ATAN2 FMOD NEGATE COMPLEMENT LOG COS '
           'SIN TAN SQRT FABS ACOS ASIN ATAN COSH EXP LOG10 SINH TANH PTR_TO_NATIVE PTR_TO_FOREIGN SLACK_19 CONVERT LA CAREFUL_LA ROUND '
           'MOV CALL_INDIRECT PUSH POP PARM_DEF SELECT BIT_TEST_TRUE BIT_TEST_FALSE CMP_EQUAL CMP_NOT_EQUAL CMP_GREATER CMP_LESS_EQUAL '
           'CMP_LESS CMP_GREATER_EQUAL CALL SET_EQUAL SET_NOT_EQUAL SET_GREATER SET_LESS_EQUAL SET_LESS SET_GREATER_EQUAL').split()
TYPES = 'u1 i1 u2 i2 u4 i4 u8 i8 cp pt fs fd fl xx'.split()  # type_class_def, checked: int is 5 (i4)
# block: id +0xbc, inputs +0xc4, targets +0xc8, class +0xcc, edges +0xd8 (0x14 each: destination, source, next, level, flags +0x10)
CLASSES = {0x1: 'return', 0x2: 'jump', 0x4: 'conditional', 0x8: 'select', 0x20: 'big label', 0x40: 'call label',
           0x80: 'label return', 0x100: 'loop header', 0x200: 'in loop', 0x400: 'loop exit'}
CONDITIONS = range(47, 55)  # BIT_TEST_TRUE .. CMP_GREATER_EQUAL: flags.u.dest_idx +0x40, true index low nibble, false high


def register_name(bits):
    """OW cgx86reg.h: AH 1, AL 2, BH 4, BL 8, CH 0x10, CL 0x20, DH 0x40, DL 0x80, SI, DI, BP, SP, segments, ST0-7 from
    0x10000, the high halves of EAX EBX ECX EDX ESI EDI EBP ESP from 0x1000000."""
    out = [f'st{k}' for k in range(8) if bits & (0x10000 << k)]
    for n, r in enumerate('abcd'):
        high, low, top = bits & (1 << 2 * n), bits & (2 << 2 * n), bits & (0x1000000 << n)
        if top or (high and low):
            out.append(('e' if top else '') + r + 'x')
        elif low or high:
            out.append(r + ('l' if low else 'h'))
    for n, r in enumerate(('si', 'di', 'bp', 'sp')):
        if bits & (0x100 << n):
            out.append(('e' if bits & (0x10000000 << n) else '') + r)
    return ':'.join(out) or hex(bits)
LIMIT = 4000  # orders tried in a round of --solve
REGISTERS = {'eax': 0x3, 'ebx': 0xc, 'ecx': 0x30, 'edx': 0xc0, 'esi': 0x100, 'edi': 0x200, 'ebp': 0x400}
Conflict = collections.namedtuple('Conflict', 'address name temp savings first last state')
Slot = collections.namedtuple('Slot', 'address name id size usage location')
Function = collections.namedtuple('Function', 'passes given before after created unsorted spilled')  # given: [{conflict address: (registers, taken)}]
# spilled: [(register pass, Conflict)] in the order PutInMemory saw them


def registers(bits):
    return '+'.join(r for r, mask in REGISTERS.items() if bits & mask) or ('-' if not bits else hex(bits))


def move(items, frm, to):
    items = list(items)
    items.insert(to, items.pop(frm))
    return items


class Tracer:
    """Compiles like match.compile_text and records every function in self.functions. edits[n] changes function n:
    ('conflicts', pass, from, to) and ('temps', from, to) move one entry of the sorted list; ('order', [...]) gives the temps."""

    def __init__(self, edits=(), lines=False, ir=False):
        self.edits, self.lines, self.functions, self.current = edits, lines, [], None
        self.ir, self.dumps = ir, []  # dumps: [(before register allocation, after the stack slots)] per function

    def function(self):
        if self.current is None:
            self.current = Function([], [], [], [], [], [], [])
        return self.current

    def mine(self, kind):
        n = len(self.functions)
        return [e[1:] for e in (self.edits[n] if n < len(self.edits) else ()) if e[0] == kind]

    def name(self, read, slide, symbol):
        u32 = lambda a: struct.unpack('<I', read(a, 4))[0]
        if not symbol:
            return ''
        if symbol > 0xffff:
            return 'const'
        if symbol < u32(NUM_LOW_SYMBOLS + slide):
            entry = u32(u32(LOW_SYMBOLS + slide) + 4 * symbol)
        else:
            block, at = divmod(symbol, 25)
            entry = u32(SYMBOLS + slide + (block >> 4) * 8) + (block & 15) * 0x400 + at * 0x28
        try:
            return read(u32(entry), 64).split(b'\0')[0].decode('latin-1')
        except OSError:
            return f'symbol {symbol}'

    def line(self, read, instruction):
        """The source line: only the first instruction of a statement has it. Without one in its block before it, the next one's."""
        for link in (0, 4):  # previous, next
            at = instruction
            for _ in range(500):
                if not at:
                    break
                b = read(at, 0x28)
                if b[0x24] == 0x55:  # back at the head of the block
                    break
                if number := struct.unpack_from('<H', b, 0x20)[0]:
                    return number
                at = struct.unpack_from('<I', b, link)[0]
        return 0

    def relink(self, read, addresses, last=0):
        for a, b in zip(addresses, [*addresses[1:], last]):
            read.write(a, struct.pack('<I', b))
        return addresses[0]

    def operand(self, read, slide, at, depth=0):
        if not at:
            return '-'
        try:
            head = read(at, 0xc)
        except OSError:
            return f'?{at:x}'
        kind, size = head[4], struct.unpack_from('<I', head, 8)[0]
        b = head + read(at + 0xc, (0x20, 0x20, 0x20, 0x4, 0x10)[kind] if kind < 5 else 0)
        b = b.ljust(0x2c, b'\0')
        if kind == 0:
            return f'#{struct.unpack_from("<i", b, 0x10)[0]}'
        if kind in (1, 2):
            name = self.name(read, slide, struct.unpack_from('<I', b, 0x14)[0])
            if kind == 2:
                name = f'{name or "t"}.{struct.unpack_from("<i", b, 0x24)[0]}'
                offset = struct.unpack_from('<i', b, 0x10)[0]
            else:
                offset = struct.unpack_from('<i', b, 0x10)[0]
            return f'{name}{"+" + str(offset) if offset else ""}:{size}'
        if kind == 3:
            return register_name(struct.unpack_from('<I', b, 0xc)[0])
        if kind == 4 and depth < 3:
            index, base_name, constant = struct.unpack_from('<IIi', b, 0xc)
            scale = b[0x1a]
            base = '' if not base_name else self.operand(read, slide, base_name, depth + 1) + '+'
            return f'[{base}{self.operand(read, slide, index, depth + 1)}{"*" + str(1 << scale) if scale else ""}{constant:+d}]:{size}'
        return f'?{kind}'

    def dump(self, read, slide):
        """The blocks and instructions as text."""
        u32 = lambda a: struct.unpack('<I', read(a, 4))[0]
        blocks, blk = [], u32(HEAD_BLOCK + slide)
        while blk and len(blocks) < 2000:
            blocks.append(blk)
            blk = u32(blk + 0x2c)
        index = {a: n for n, a in enumerate(blocks)}
        out = []
        for number, blk in enumerate(blocks):
            head = read(blk + 0xbc, 0x14)
            kind = struct.unpack_from('<I', head, 0x10)[0]
            edges = []
            for k in range(min(struct.unpack_from('<I', head, 0xc)[0], 64)):
                e = read(blk + 0xd8 + 0x14 * k, 0x14)
                to = struct.unpack_from('<I', e)[0]
                edges.append(f'block {index[to]}' if e[0x10] & 8 and to in index else 'label')
            names = [name for bit, name in CLASSES.items() if kind & bit]
            out.append(f'block {number} ({", ".join(names) or hex(kind)}){" -> " + ", ".join(edges) if edges else ""}')
            ins, count = u32(blk + 4), 0
            while ins != blk and count < 5000:
                b = read(ins, 0x60)
                op = b[0x24]
                operands = [self.operand(read, slide, a) for a in struct.unpack_from(f'<{min(b[0x43], 4)}I', b, 0x48)]
                result = struct.unpack_from('<I', b, 0x34)[0]
                line = struct.unpack_from('<H', b, 0x20)[0]
                text = f'{OPCODES[op] if op < len(OPCODES) else op}.{TYPES[b[0x3c]] if b[0x3c] < len(TYPES) else b[0x3c]} {", ".join(operands)}'
                if result:
                    text += f' => {self.operand(read, slide, result)}'
                if op in CONDITIONS and edges:
                    pick = lambda k: edges[k] if k < len(edges) else '?'
                    text += f'  true: {pick(b[0x40] & 15)}, false: {pick(b[0x40] >> 4)}'
                out.append(f'  {line or "":>5} {text}')
                ins, count = u32(ins + 4), count + 1
        return out

    def at_created(self, read, context, slide):
        """The addresses in the order the sort starts from, the newest first."""
        if self.ir and len(self.dumps) == len(self.functions):
            self.dumps.append([self.dump(read, slide), None])
        found, at = [], context.eax
        while at:
            found.append(at)
            at = struct.unpack('<I', read(at, 4))[0]
        self.function().created.append(found)

    def conflict(self, read, slide, at):
        b = read(at, 0x58)
        n = read(struct.unpack_from('<I', b, 8)[0], 0x2c)
        first, last = (self.line(read, p) if self.lines else 0 for p in struct.unpack_from('<II', b, 0x38))
        return Conflict(at, self.name(read, slide, struct.unpack_from('<I', n, 0x14)[0]),
                        struct.unpack_from('<i', n, 0x24)[0] if n[4] == 2 else 'memory',
                        *struct.unpack_from('<I', b, 0x14), first, last, struct.unpack_from('<H', b, 0x54)[0])

    def at_spilled(self, read, context, slide):
        f = self.function()
        f.spilled.append((len(f.passes) - 1, self.conflict(read, slide, context.eax)))

    def at_conflicts(self, read, context, slide):
        f, found, at = self.function(), [], context.eax
        while at:
            found.append(self.conflict(read, slide, at))
            at = struct.unpack('<I', read(at, 4))[0]
        changed = found
        for number, frm, to in self.mine('conflicts'):
            if number == len(f.passes) and max(frm, to) < len(found):
                changed = move(changed, frm, to)
        if changed is not found:
            context.eax = self.relink(read, [c.address for c in changed])
        f.passes.append(changed)
        f.given.append({})

    def at_given(self, read, context, slide):
        f = self.function()
        if f.given:
            f.given[-1][context.esi] = context.eax, struct.unpack('<I', read(context.esi + 0x20, 4))[0]

    def temps(self, read, slide, at):
        out, stop = [], struct.unpack('<I', read(LAST_TEMP + slide, 4))[0]
        while at and at != stop:
            b = read(at, 0x2c)
            out.append(Slot(at, self.name(read, slide, struct.unpack_from('<I', b, 0x14)[0]), struct.unpack_from('<i', b, 0x24)[0],
                            struct.unpack_from('<i', b, 8)[0], b[0x18], struct.unpack_from('<i', b, 0x20)[0]))
            at = struct.unpack_from('<I', b)[0]
        return out

    def at_unsorted(self, read, context, slide):
        self.function().unsorted.extend(self.temps(read, slide, context.eax))

    def at_temps(self, read, context, slide):
        found = self.temps(read, slide, context.eax)
        changed = found
        for frm, to in self.mine('temps'):
            if max(frm, to) < len(found):
                changed = move(changed, frm, to)
        for (order,) in self.mine('order'):
            if len(order) == len(found):  # another register order can leave more or fewer temps
                changed = [found[n] for n in order]
        if changed is not found:  # what follows the last one is linked by the code after this breakpoint
            context.eax = self.relink(read, [t.address for t in changed], struct.unpack('<I', read(found[-1].address, 4))[0])
        self.function().before.extend(changed)

    def at_temps_done(self, read, context, slide):
        f = self.function()
        f.after.extend(self.temps(read, slide, struct.unpack('<I', read(NAMES_TEMP + slide, 4))[0]))
        if self.ir:
            if len(self.dumps) == len(self.functions):  # no register pass: nothing to allocate
                self.dumps.append([[], None])
            self.dumps[-1][1] = self.dump(read, slide)
        self.functions.append(f)
        self.current = None

    def __call__(self, src, text):
        folder = src.parent / f'_tmp{os.getpid()}_{next(match._folders)}'
        if folder.exists():  # left by a killed run that had the same process id
            shutil.rmtree(folder, ignore_errors=True)
        folder.mkdir()
        try:
            tmp, obj = folder / src.name, folder / 'o.obj'
            match.write_temp(tmp, text.replace('\n', '\r\n').encode('latin-1'))
            command = [match.win(match.W / 'binnt' / 'wcc386.exe'), f'-i={match.win(src.parent)}', *match.flags_for(tmp), '-e=1000', f'-fo={match.win(obj)}', match.win(tmp)]
            cgtemps.trace(command, match.win(folder), match.ENV, {CONFLICTS: self.at_created, SORTED_CONFLICTS: self.at_conflicts, GIVEN: self.at_given, SPILL: self.at_spilled,
                                                       TEMPS: self.at_unsorted, TEMPS_SORTED: self.at_temps, TEMPS_DONE: self.at_temps_done})
            if obj.exists():
                return obj.read_bytes()
            match.compile_text.error = ''
            return None
        finally:
            shutil.rmtree(folder, ignore_errors=True)


class Target:
    """One function of the original and our current text of it."""

    def __init__(self, src, addr):
        self.src, self.addr = pathlib.Path(src).resolve(), addr
        self.text = self.src.read_bytes().decode('latin-1').replace('\r\n', '\n')
        start = self.text.index(f'// FUNCTION: 0x{addr:x}\n')
        end = self.text.find('// FUNCTION:', start + 5)
        self.body = self.text[start:end if end > 0 else len(self.text)]
        pe = pefile.PE(str(ROOT / 'ghidra' / 'fr3.exe'), fast_load=True)
        pe.parse_data_directories([pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_BASERELOC']])
        img, base = pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
        based = {base + e.rva + k for b in pe.DIRECTORY_ENTRY_BASERELOC for e in b.entries if e.type == 3 for k in range(4)}
        size = next(int(r['size']) for r in csv.DictReader(open(ROOT / 'docs' / 'functions.csv')) if int(r['address'], 16) == addr)
        self.original = self.instructions(img[addr - base:addr - base + size], addr, based.__contains__)
        self.difference = functools.lru_cache(None)(self._difference)

    def instructions(self, data, start, relocated):
        """[(bytes without addresses, shape without registers and slots, text, [ebp offsets])]"""
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        md.detail = True
        out = []
        for i in md.disasm(data, start):
            branch = i.group(capstone.CS_GRP_JUMP) or i.group(capstone.CS_GRP_CALL)
            masked = i.mnemonic if branch else tuple(None if relocated(i.address + k) else i.bytes[k] for k in range(i.size))
            slots = [] if i.mnemonic == 'lea' and i.op_str.startswith('esp') else [  # the epilogue's lea esp,[ebp-n] is no slot
                o.mem.disp for o in i.operands if o.type == capstone.x86.X86_OP_MEM and i.reg_name(o.mem.base) == 'ebp']
            shape = i.mnemonic if branch else i.mnemonic + re.sub(r'0x[0-9a-f]+|\b\d+\b', 'N', re.sub(
                r'\b(e?[abcd]x|[abcd][hl]|e?[sd]i)\b', 'R', i.op_str))
            out.append((masked, shape, f'{i.mnemonic} {i.op_str}', slots))
        while out and (m := re.fullmatch(r'(?:nop|(?:lea|mov) (\w+), \[?(\w+)\]?)', out[-1][2])) and m[1] == m[2]:
            out.pop()
        return out

    def _difference(self, code, relocated):
        ours = self.instructions(code, 0, relocated.__contains__)
        ops = difflib.SequenceMatcher(None, [i[0] for i in self.original], [i[0] for i in ours], autojunk=False).get_opcodes()
        return sum(max(b - a, d - c) for op, a, b, c, d in ops if op != 'equal')

    def slots(self, code, relocated):
        """{our ebp offset: the original's} by the instructions of equal shape."""
        ours = self.instructions(code, 0, relocated.__contains__)
        votes = collections.defaultdict(collections.Counter)
        for b in difflib.SequenceMatcher(None, [i[1] for i in self.original], [i[1] for i in ours], autojunk=False).get_matching_blocks():
            for k in range(b.size):
                for theirs, mine in zip(self.original[b.a + k][3], ours[b.b + k][3]):
                    votes[mine][theirs] += 1
        return {mine: v.most_common(1)[0][0] for mine, v in votes.items()}

    def compile(self, edits, body=None):
        """[(difference, code, relocated, Function)] for copies of the function, each compiled with its list of edits."""
        tracer = Tracer(edits)
        made = match.compile_variants(self.src, self.text, self.addr, [body or self.body] * len(edits), tracer)
        return [(9999, b'', frozenset(), None) if m is None else (self.difference(*m), *m, f) for m, f in zip(made, tracer.functions)]

    def trace(self, edits=(), ir=False):
        """The Function with the file's own line numbers, which the copies of compile() don't have."""
        before, body, after = match.split_function(self.text, self.addr)
        first = self.text[:self.text.index(body)].count('\n') + 1
        tracer = Tracer([edits], True, ir)
        tracer(self.src, f'{before}#line {first}\n{body}#line {first}\n{after}')
        return (tracer.functions[0], tracer.dumps[0]) if ir else tracer.functions[0]


def report(target, code, relocated, f):
    for number, (found, given) in enumerate(zip(f.passes, f.given)):
        print(f'\nregister pass {number}: place, savings, lines, value, register (taken by neighbours)')
        for n, c in enumerate(found):
            got, taken = given.get(c.address, (0, 0))
            print(f'{n:4} {c.savings:7} {c.first:5}-{c.last:<5} {c.name or "temp " + str(c.temp):24} {registers(got) if got else "memory" if c.address in given else "-":8} ({registers(taken)})')
    print('\nput in memory (PutInMemory), in order: register pass, savings, lines, value')
    for number, c in f.spilled:
        print(f'{number:4} {c.savings:7} {c.first:5}-{c.last:<5} {c.name or "temp " + str(c.temp)}')
    wanted = target.slots(code, relocated)
    print('\nstack: place, size, temp, slot (original)')
    top = frame(f, wanted, code)
    for n, t in enumerate(f.after):
        if t.location != NO_LOCATION and t.location < 0:
            at = t.location + top
            inside = {m: w for m, w in wanted.items() if at <= m < at + max(4, t.size)}
            theirs = {w - (m - at) for m, w in inside.items()}
            note = 'not seen' if not theirs else 'same' if theirs == {at} else ' '.join(f'-{-w:x}' for w in theirs)
            print(f'{n:4} {t.size:4} {t.name or "temp " + str(t.id):24} -{-at:x} ({note})')


def saved_registers(code):
    """Bytes of registers saved between ebp and the first temp, from the pops before the last `pop ebp`; None without a frame.
    The pushes at the start can't tell: a last `push eax` may be a variable's own slot."""
    last = None
    count = 0
    for i in capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32).disasm(bytes(code), 0):
        if i.mnemonic == 'pop':
            if i.op_str == 'ebp':
                last = count
            count += 4
        else:
            count = 0
    return last


def frame(f, wanted, code=None):
    """What to add to a temp's location to get its ebp offset: the saved registers lie between. Without the code it is
    guessed: slots are mostly 4 bytes apart, so a shift by one slot matches almost as well as the right one; the nearest
    and the farthest slot decide."""
    saved = saved_registers(code) if code else None
    if saved is not None:
        return -saved
    places = {t.location for t in f.after if t.location != NO_LOCATION and t.location < 0}
    if not places or not wanted:
        return 0
    score = lambda d: (sum(m in {p + d for p in places} for m in wanted),
                       (max(places) + d == max(wanted)) + (min(places) + d == min(wanted)))
    best = max(range(0, -64, -4), key=lambda d: (score(d)[1], score(d)[0]))
    return best


def wanted_order(target, code, relocated, f):
    """The order of the temps that puts every slot where the original has it, or None if it's right already."""
    wanted, top = target.slots(code, relocated), frame(f, target.slots(code, relocated), code)
    place = {}
    for n, t in enumerate(f.after):
        if t.location != NO_LOCATION and t.location < 0:
            at = t.location + top
            theirs = [w - (m - at) for m, w in wanted.items() if at <= m < at + max(4, t.size)]
            place[n] = max(theirs) if theirs else at
    held = sorted(place)
    order = list(range(len(f.after)))
    for n, t in zip(held, sorted(held, key=lambda n: -place[n])):
        order[n] = t
    return None if order == sorted(order) else order


def solve(target, rounds):
    """Climb from the compiler's own orders, one moved entry at a time."""
    best = [(target.compile([()])[0][0], ())]
    seen = {()}
    for step in range(rounds):
        tries = []
        for score, edits in best[:4]:
            _, code, relocated, f = target.compile([edits])[0]
            order = wanted_order(target, code, relocated, f)
            if order and not any(e[0] == 'order' for e in edits):
                tries.append((*edits, ('order', order)))
                held = [n for n, t in enumerate(f.before) if t.location != NO_LOCATION and t.location < 0]
                tries += [(*edits, ('temps', a, b)) for a in held for b in held if a != b]  # the smallest change may do
            for number, found in enumerate(f.passes):
                useful = [n for n, c in enumerate(found) if c.address in f.given[number]]
                for a, b in itertools.permutations(useful, 2):
                    if abs(a - b) > 1 or a < b:
                        tries.append((*edits, ('conflicts', number, a, b)))
        tries = [t for t in tries if repr(t) not in seen]
        tries.sort(key=lambda t: abs(t[-1][2] - t[-1][3]) if t[-1][0] == 'conflicts' else 0)  # in big functions, near moves only
        del tries[max(300, LIMIT * 100 // max(100, len(target.original))):]  # comparing is Python, on one core
        seen.update(map(repr, tries))
        parts = [tries[n:n + 30] for n in range(0, len(tries), 30)]
        results = [(r[0], t) for part, made in zip(parts, match.parallel(target.compile, parts)) for r, t in zip(made, part)]
        best = sorted(best + results, key=lambda r: (r[0], sum(abs(e[2] - e[3]) for e in r[1] if e[0] == 'conflicts')))[:40]
        print(f'round {step}: {len(tries)} orders tried, {best[0][0]} instructions differ', flush=True)
        if best[0][0] == 0 or not tries:
            break
    return best


def causes(items, key, wanted, label, show=lambda v: v):
    """Single changes to the list before the sort (in creation order, newest first) after which the sort puts the entries
    of `wanted` (the same objects) in wanted's order: what the source has to change."""
    def ok(changed, keys):
        order = [changed[n] for n in cgtemps.shell_sort(keys)]
        return [x for x in order if any(x is w for w in wanted)] == wanted
    found = []
    for n, item in enumerate(items):
        rest = items[:n] + items[n + 1:]
        if ok(rest, [key(c) for c in rest]):
            found.append(f'without {label(item)}')
    for n in range(len(items) - 1):
        swapped = items[:n] + [items[n + 1], items[n]] + items[n + 2:]
        if ok(swapped, [key(c) for c in swapped]):
            found.append(f'{label(items[n + 1])} created before {label(items[n])}')
    values = sorted({key(c) for c in items})
    keys = {key(w) for w in wanted}
    for value in [values[0] - 1, *values, values[-1] + 1]:
        if len(items) > 60 and value not in keys:  # ponytail: O(n^2 log n) per value; big lists try the values in play only
            continue
        places = [n for n in range(len(items) + 1)
                  if ok(items[:n] + [None] + items[n:], [key(c) for c in items[:n]] + [value] + [key(c) for c in items[n:]])]
        spans = []
        for n in places:
            if spans and spans[-1][1] == n - 1:
                spans[-1][1] = n
            else:
                spans.append([n, n])
        when = lambda n: 'last' if n == 0 else 'first' if n == len(items) else f'between {label(items[n])} and {label(items[n - 1])}'
        if spans:
            found.append(f'one more of {show(value)}, created ' + '; '.join(when(a) if a == b else f'anywhere from {when(b)} to {when(a)}' for a, b in spans))
    return found


def creation_order(unsorted, wanted):
    """The list before the sort (newest first) that the sort turns into `wanted`: the stack's order traced back through
    SortList, whose permutation depends only on the sizes. Both lists must come from one run (temps are matched by
    address: a struct's field aliases share an id). None if they don't hold the same temps."""
    sizes = [t.size for t in unsorted]
    at = {t.address: t for t in unsorted}
    wanted = sorted(wanted, key=lambda t: t.size)  # --solve's forced order can mix sizes (struct field aliases); the sort can't
    if len(wanted) != len(unsorted) or any(t.address not in at for t in wanted):
        return None
    perm = cgtemps.shell_sort(sizes)
    out = [None] * len(unsorted)
    for k, n in enumerate(perm):
        out[n] = at[wanted[k].address]
    return out


def explain(target, edits):
    """The edits in words, then the changes in the source's list (newest first) that give the same order."""
    f = target.trace()
    g = target.trace(edits)
    for number, (old, new) in enumerate(zip(f.passes, g.passes)):
        if [c.first for c in old] == [c.first for c in new] and [c.name for c in old] == [c.name for c in new] and \
                not any(e[0] == 'conflicts' and e[1] == number for e in edits):
            continue
        at = {(c.first, c.last, c.name, c.temp, c.savings): c for c in old}
        wanted = [at.get((c.first, c.last, c.name, c.temp, c.savings)) for c in new]
        if None in wanted:
            print(f'  register pass {number}: the list itself changed')
            continue
        by = {c.address: c for c in old}
        created = [by[a] for a in f.created[number]]
        label = lambda c: f'{c.name or "temp " + str(c.temp)} ({c.savings}, line {c.first})'
        moved = [label(c) for c, d in zip(old, wanted) if c is not d]
        print(f'  register pass {number}: {", ".join(moved)} in another order; the same order comes from')
        for line in causes(created, lambda c: -c.savings, [w for c, w in zip(old, wanted) if c is not w], label, lambda v: -v)[:12]:
            print('    ' + line)
    if any(e[0] in ('temps', 'order') for e in edits):
        label = lambda t: f'{t.name or "temp " + str(t.id)} ({t.size})'
        ids = {t.id: t for t in f.unsorted}
        wanted = [ids[t.id] for t in g.before if t.id in ids]
        wanted = [w for t, w in zip(f.before, wanted) if t.id != w.id]
        print('  stack: ' + ', '.join(map(label, wanted)) + ' in this order')
        print('    the same order comes from')
        for line in causes(list(f.unsorted), lambda t: t.size, wanted, label)[:12]:
            print('    ' + line)
        needed = creation_order(g.unsorted, g.before)  # g's own list: register edits can change the temps
        if needed:
            named = lambda order: ' '.join(t.name for t in reversed(order) if t.name and t.name != 'const')
            print('    or this creation order (oldest first, named locals; compiler temps move too):')
            print('      now:    ' + named(g.unsorted))
            print('      needed: ' + named(needed))
        else:
            print('    no creation order gives it: the temps differ')


def main():
    target = Target(sys.argv[1], int(sys.argv[2], 16))
    made = target.compile([()])
    if not made or made[0][3] is None:
        sys.exit('does not compile')
    difference, code, relocated, f = made[0]
    print(f'{difference} of {len(target.original)} instructions differ')
    if '--ir' in sys.argv:
        _, (before, after) = target.trace(ir=True)
        print('\nbefore register allocation:', *before, '\nafter the stack slots:', *after, sep='\n')
        return
    if '--solve' not in sys.argv or not difference:
        report(target, code, relocated, target.trace())
        return
    more = sys.argv[sys.argv.index('--solve') + 1:]
    best = solve(target, int(more[0]) if more else 3)
    for score, edits in [b for b in best if b[0] == best[0][0]][:3]:
        print(f'\n{score} instructions differ with:')
        explain(target, edits)


if __name__ == '__main__':
    main()
