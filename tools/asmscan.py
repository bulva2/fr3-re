"""Find inline assembly in the unfinished functions of fr3.exe (results: docs/inline-asm.md).

Classes of instruction forms (mnemonic + operand form):
  A  the code generator emits it for plain C: proven by a probe in tools/asmscan_tests.c (compiled here with the
     project's flags) or by a `matching` function whose source has no pragma aux
  B  only an intrinsic emits it (INTRINSIC below names it; each is compiled by the probes too)
  C  neither: needs #pragma aux or _asm (ASM_ONLY gives the reason)
  ?  unproven: occurs in the exe, but nothing above covers it
A form alone isn't enough, so sequences are checked too (see `sequences`): a fistp whose value never went through
__CHP, sahf without fnstsw, string instructions and x87 transcendentals outside their intrinsic's shape, and the
long [ebp+disp32] encodings that an _asm block's references to C locals get.
Code is followed from each entry point (jump tables through base relocations), so data inside functions isn't decoded.
Usage: python tools/asmscan.py            validate, then scan the unfinished functions and the gaps between functions
       python tools/asmscan.py --table    print every form with its class and evidence
       python tools/asmscan.py 0x40a070   disassemble one function's flow with the class of each instruction"""
import bisect, collections, concurrent.futures, csv, re, sys

import capstone, pefile
from capstone import x86

import match

ROOT = match.ROOT
LIBRARY_START = 0x532c00
CHP = 0x53395a
PROBES = ROOT / 'tools' / 'asmscan_tests.c'
ASM_SOURCES = {'fpu.c'}  # sources with a pragma aux: their matching functions prove nothing about the compiler

# Entries Ghidra makes that are not functions. They were removed from functions.csv; the list stays because
# ghidra_fixup.py would bring them back, and so the scan skips them if they are there. Their code is covered by the
# function they sit in. 'data' = a constant or jump table, 'mid' = starts inside an instruction of the function
# before it, 'tail' = a later block of the code before it (an instruction boundary, but not a function). Where
# functions.csv lacks that code's real start, it shows up in the scan of the gaps.
BAD_ENTRIES = {
    0x4131d0: 'mid', 0x413ec0: 'tail', 0x413ec2: 'mid', 0x4291c0: 'tail', 0x429200: 'tail', 0x429210: 'tail',
    0x429260: 'tail', 0x429280: 'tail', 0x4292a0: 'tail', 0x4292c0: 'tail', 0x429300: 'tail', 0x43cc10: 'data',
    0x4703f0: 'mid', 0x470500: 'tail', 0x472180: 'data', 0x47a060: 'tail', 0x47a070: 'tail', 0x485ab0: 'tail',
    0x485ae0: 'mid', 0x490060: 'mid', 0x490070: 'tail', 0x4900f0: 'tail', 0x490100: 'tail', 0x490120: 'mid',
    0x490130: 'tail', 0x491aa0: 'data', 0x49d460: 'data', 0x4a0020: 'tail', 0x4abf70: 'data', 0x4aea40: 'data',
    0x4aeff0: 'data', 0x4af010: 'data', 0x4af020: 'data', 0x4af030: 'data', 0x4af040: 'data', 0x4af050: 'data',
    0x4af060: 'data', 0x4b1160: 'tail', 0x4b2290: 'tail', 0x4b2300: 'mid', 0x4b3be0: 'tail', 0x4b4700: 'tail',
    0x4b4710: 'tail', 0x4b4740: 'tail', 0x4ba0b0: 'tail', 0x4ba0c0: 'mid', 0x4ba160: 'tail', 0x4bbd40: 'tail', 0x4bbd60: 'tail',
    0x4bbd80: 'tail', 0x4bbdb0: 'tail', 0x4bbe00: 'tail', 0x4bbe10: 'tail', 0x4bbff0: 'mid', 0x4be2b0: 'data',
    0x4c0050: 'mid', 0x4c0060: 'tail', 0x4c04f0: 'data', 0x4c0520: 'data', 0x4c0540: 'data', 0x4c3e20: 'tail',
    0x4c5bd0: 'data', 0x4c5c00: 'data', 0x4c8440: 'tail', 0x4cd1e0: 'tail', 0x4cd300: 'tail', 0x4cd320: 'tail',
    0x4cdf80: 'mid', 0x512580: 'tail', 0x512590: 'mid', 0x5125b0: 'tail', 0x5125d0: 'tail', 0x512620: 'tail',
    0x512640: 'tail', 0x525d10: 'mid', 0x52ea50: 'data', 0x530130: 'tail',
}

# Class B. Every one is also compiled by a b_* probe.
INTRINSIC = {
    'fsin': 'sin', 'fcos': 'cos', 'fptan': 'tan', 'fpatan': 'atan', 'fsqrt': 'sqrt', 'fabs': 'fabs',
    'fldln2': 'log', 'fldlg2': 'log10', 'fyl2x': 'log, log10', 'fldl2e': 'exp', 'fprem': 'exp', 'f2xm1': 'exp',
    'fscale': 'exp', 'cli': '_disable', 'sti': '_enable', 'cld': '_enable (its "sti; cld")', 'in': 'inp/inpw/inpd',
    'out': 'outp/outpw/outpd', 'rol': '_rotl/_lrotl', 'ror': '_rotr/_lrotr', 'repne scasb': 'strlen, strcat, memchr',
    'repe cmpsb': 'memcmp', 'repne movsb': 'memcpy', 'repne movsd': 'memcpy', 'jecxz': 'memchr',
}

# Class C. "No path" = absent from Open Watcom's i86 encoder and opcode tables (3rdparty/ow-src/bld/cg/intel).
ASM_ONLY = {
    'fldcw': 'only inline rounding (a later Open Watcom switch) emits it', 'fnstcw': 'as fldcw', 'fstcw': 'as fldcw',
    'frndint': 'G_FRNDINT exists in the tables, but nothing generates it', 'fnclex': 'no path', 'fninit': 'no path',
    'rdtsc': 'only -et profiling', 'cpuid': 'no path', 'bswap': 'no path', 'xlatb': 'no path', 'wait': 'no path at -fp5',
    'pushfd': 'only __interrupt/far call thunks', 'popfd': 'only __interrupt/far call thunks',
    'pushal': 'only __interrupt/__saveregs', 'popal': 'only __interrupt/__saveregs', 'int': 'no path', 'int3': 'no path',
    'lahf': 'no path', 'xchg': 'no path', 'loop': 'no path at -5r', 'loope': 'no path', 'loopne': 'no path',
    'shld': 'no path', 'shrd': 'no path', 'bt': 'no path', 'bts': 'no path', 'btr': 'no path', 'btc': 'no path',
    'bsf': 'no path', 'bsr': 'no path', 'lodsb': 'no path', 'lodsd': 'no path', 'stosb': 'memset is a call',
    'stosd': 'memset is a call', 'rcl': 'only pre-386 shifts', 'rcr': 'only pre-386 shifts', 'emms': 'MMX: no path',
    'prefetch': '3DNow!: no path', 'femms': '3DNow!: no path',
}
# Not class C although never triggered: the generator has a path.
UNPROVEN = {'fsincos': 'i87opt.c FSinCos pairs sin(x) and cos(x), but 11.0c never did it in the probes'}
# MMX, SSE and cmov come in too many forms to list: by capstone group instead.
ASM_GROUPS = {x86.X86_GRP_MMX, x86.X86_GRP_SSE1, x86.X86_GRP_SSE2, x86.X86_GRP_3DNOW, x86.X86_GRP_CMOV}

pe = pefile.PE(str(ROOT / 'ghidra' / 'fr3.exe'))
img, base = pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
relocs = {base + e.rva for b in pe.DIRECTORY_ENTRY_BASERELOC for e in b.entries if e.type == 3}
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True
funcs = {int(r['address'], 16): r for r in csv.DictReader(open(ROOT / 'docs' / 'functions.csv'))}
starts = sorted(a for a in funcs if a not in BAD_ENTRIES)
# Constants between functions that happen to decode as instructions (checked by hand).
CONSTANTS = {0x4276a0: 'two ints', 0x429ea0: 'three ints', 0x42df50: 'byte table, characters', 0x491a94: 'ints 1-5',
             0x4c04a0: 'floats'}
PADDING = [bytes.fromhex(h) for h in ('8d8000000000', '8d9200000000', '8d442000', '8d542200', '8d4000', '8d5200', '8bc0',
                                      '8bd2', '8bdb', '8bc9', '90', '00')]


def dword(a):
    return int.from_bytes(img[a - base:a - base + 4], 'little')


def mnemonic(i):
    """capstone drops an F2 prefix from movsd (it would mean SSE); memcpy's inline code has it."""
    return f'repne {i.mnemonic}' if i.bytes[0] == 0xf2 and not i.mnemonic.startswith('rep') else i.mnemonic


def form(i):
    """Mnemonic + operand form: registers by size (shift counts in cl and the x87 top spelled out), memory by size."""
    ops = []
    for k, o in enumerate(i.operands):
        if o.type == x86.X86_OP_REG:
            n = i.reg_name(o.reg)
            shift = k and n == 'cl' and i.mnemonic[:2] in ('sh', 'sa', 'ro', 'rc')
            ops.append(n if n == 'st(0)' or shift or n[-1] == 's' else 'st(i)' if n.startswith('st(')
                       else f'r{o.size * 8}')
        else:
            ops.append('imm' if o.type == x86.X86_OP_IMM else f'm{o.size * 8}')
    m = re.sub(r'^set\w+', 'setcc', re.sub(r'^j(?!mp|ecxz)\w+', 'jcc', mnemonic(i)))
    return m + (' ' + ','.join(ops) if ops else '')


def flow(entry, end, code=img, at=base, fix=relocs):
    """Instructions reachable from entry inside [entry, end): {address: instruction}, jump table bytes, problems."""
    seen, tables, problems, todo, cover = {}, set(), [], [entry], {}
    word = lambda a: int.from_bytes(code[a - at:a - at + 4], 'little')
    while todo:
        a = todo.pop()
        while entry <= a < end and a not in seen:
            i = next(md.disasm(bytes(code[a - at:a - at + 16]), a, 1), None)
            if a in tables or i is None or cover.get(a, a) != a:
                problems.append(f'0x{a:x}: ' + ('runs into a jump table' if a in tables else 'not an instruction'
                                                if i is None else f'overlaps the one at 0x{cover[a]:x}'))
                break
            cover.update((k, a) for k in range(a, a + i.size))
            seen[a] = i
            if a + i.size > end:
                problems.append(f'0x{a:x}: runs past the end')
            if i.group(capstone.CS_GRP_JUMP) or i.mnemonic.startswith('loop'):
                o = i.operands[0]
                if o.type == x86.X86_OP_IMM:
                    todo.append(o.imm)
                elif o.type == x86.X86_OP_MEM and (o.mem.index or o.mem.base):
                    t = o.mem.disp & 0xffffffff  # the first slots are missing when the smallest case isn't 0
                    ok = lambda t: t in fix and entry <= word(t) < end
                    t = next((t + 4 * n for n in range(256) if ok(t + 4 * n)), None) if entry - 4096 < t < end else None
                    if not t:
                        problems.append(f'0x{a:x}: jump without a table')
                    while t and ok(t):
                        todo.append(word(t))
                        tables.update(range(t, t + 4))
                        t += 4
                if i.mnemonic == 'jmp':
                    break
            if i.group(capstone.CS_GRP_RET):
                break
            a += i.size
    return seen, tables, problems


def successors(seen, a):
    i = seen[a]
    if i.group(capstone.CS_GRP_JUMP) and i.operands[0].type == x86.X86_OP_IMM and i.operands[0].imm in seen:
        yield i.operands[0].imm
    if not i.group(capstone.CS_GRP_RET) and i.mnemonic != 'jmp' and a + i.size in seen:
        yield a + i.size


def unchopped(seen, entries, chp=lambda i: i.op_str == hex(CHP)):
    """fistp instructions that can store a value that did not come out of __CHP, by simulating the x87 stack: each slot
    is True when chopped. The scheduler interleaves several conversions, so looking at neighbours is not enough."""
    bad, done, todo = set(), set(), [(e, ()) for e in entries]
    while todo:
        a, st = todo.pop()
        st = st[-8:]
        if (a, st) in done:
            continue
        done.add((a, st))
        i, m = seen[a], seen[a].mnemonic
        s = [False] * 8 + list(st)  # below what we know: unknown, so not chopped
        regs = [i.reg_name(o.reg) for o in i.operands if o.type == x86.X86_OP_REG]
        n = next((int(r[3]) for r in regs if r.startswith('st(') and r != 'st(0)'), 0)
        if m == 'call':
            if chp(i):
                s[-1] = True
            elif not (i.operands[0].type == x86.X86_OP_IMM and i.operands[0].imm >= LIBRARY_START):
                s = [False] * 8  # x87 registers don't survive a call; runtime helpers (IF@..., __CHP) work in place
        elif m in ('fld', 'fild', 'fld1', 'fldz') or m.startswith('fldl'):
            s.append(m == 'fld' and bool(regs) and s[-1 - n])
        elif m in ('fist', 'fistp'):
            if not s[-1]:
                bad.add(a)
            if m == 'fistp':
                s.pop()
        elif m == 'fxch':
            s[-1], s[-1 - n] = s[-1 - n], s[-1]
        elif m in ('fst', 'fstp'):
            if regs:
                s[-1 - n] = s[-1]
            if m == 'fstp':
                s.pop()
        elif m in ('fcomp', 'fucomp'):
            s.pop()
        elif m in ('fcompp', 'fucompp'):
            del s[-2:]
        elif m == 'fptan':
            s[-1:] = [False, False]
        elif m in ('fpatan', 'fyl2x', 'fyl2xp1'):
            s[-2:] = [False]
        elif m[:4] in ('fadd', 'fsub', 'fmul', 'fdiv'):
            to_top = not (m.rstrip('r').endswith('p') or m.endswith('p')) and not (regs and regs[0] != 'st(0)' and len(regs) > 1)
            s[-1 if to_top else -1 - n] = False
            if m.endswith('p'):
                s.pop()
        elif m in ('fsin', 'fcos', 'fsqrt', 'fprem', 'f2xm1', 'fscale', 'fiadd', 'fisub', 'fimul', 'fidiv', 'frndint'):
            s[-1] = False
        while s and len(s) > 8 and False in s[:1]:
            s.pop(0)  # the unknown bottom needs no explicit slots
        while s and not s[0]:
            s.pop(0)
        todo += [(b, tuple(s)) for b in successors(seen, a)]
    return bad


def near(order, k, names, dist):
    return any(mnemonic(i) in names for i in order[max(0, k - dist):k])


def sequences(seen, entries, chp=None):
    """[(address, what)] for ordinary instructions in an arrangement the compiler never produces."""
    out = [(a, 'fistp of a value that did not go through __CHP') for a in (unchopped(seen, entries, chp) if chp
                                                                         else unchopped(seen, entries))]
    order = [seen[a] for a in sorted(seen)]
    for k, i in enumerate(order):
        m, prev, nxt = mnemonic(i), order[k - 1] if k else None, order[k + 1] if k + 1 < len(order) else None
        if m == 'sahf' and not (prev and prev.mnemonic == 'fnstsw'):
            out.append((i.address, 'sahf without fnstsw ax'))
        if m == 'fnstsw' and not (nxt and nxt.mnemonic == 'sahf'):
            out.append((i.address, 'fnstsw without sahf'))
        if m == 'fyl2x' and not near(order, k, ('fldln2', 'fldlg2'), 8):
            out.append((i.address, 'fyl2x without the fldln2/fldlg2 of log()'))
        if m == 'fpatan' and not near(order, k, ('fld1',), 8):
            out.append((i.address, 'fpatan without the fld1 of atan()'))
        if m == 'fptan' and not any(x.mnemonic == 'fstp' for x in order[k + 1:k + 8]):
            out.append((i.address, 'fptan whose 1.0 is not dropped'))
        if m in ('fprem', 'f2xm1', 'fscale') and not near(order, k, ('fldl2e',), 12):
            out.append((i.address, f'{m} without the fldl2e of exp()'))
        if m == 'repne scasb' and not near(order, k, ('dec', 'mov'), 3):
            out.append((i.address, 'repne scasb without its set-up'))
        if m == 'repne movsb' and not near(order, k, ('and',), 1):
            out.append((i.address, 'repne movsb outside memcpy'))
        if m.startswith('rep movs') and not any(x.mnemonic == 'mov' and x.op_str.startswith('ecx') for x in order[:k]):
            out.append((i.address, 'rep movs without a count'))
        e = i.encoding
        if e.disp_size == 4 and i.modrm >> 6 == 2 and i.address + e.disp_offset not in relocs | FIXED:
            d = int.from_bytes(i.bytes[e.disp_offset:e.disp_offset + 4], 'little', signed=True)
            if -128 <= d < 128:
                out.append((i.address, '32-bit displacement where 8 bits do (an _asm reference to a C local)'))
        if i.mnemonic == 'shl' and i.opcode[0] == 0xd1:
            out.append((i.address, 'shl reg, 1 (the compiler adds the register to itself)'))
    out += [(a, f'{r} is saved but never written (a modify list)') for a, r in saved_unwritten(order)]
    return out


def saved_unwritten(order):
    """Registers pushed on entry that nothing in the function writes. Any call or jump out may write them."""
    if any(i.mnemonic == 'call' or i.mnemonic == 'jmp' and (i.operands[0].type != x86.X86_OP_IMM or not
                                                           order[0].address <= i.operands[0].imm <= order[-1].address)
           for i in order):
        return
    for i in order:
        if i.mnemonic != 'push' or i.operands[0].type != x86.X86_OP_REG:
            break
        r = i.op_str
        low = {r, r[1:]} | ({r[1] + 'l', r[1] + 'h'} if r[2] == 'x' else set())
        if r in ('eax', 'ebp'):  # a float function with a stack parameter saves eax for nothing (probe b_sin)
            continue
        if not any(x.reg_name(w) in low for x in order if x.mnemonic not in ('push', 'pop') for w in x.regs_access()[1]):
            yield i.address, r


FIXED = set()  # relocated addresses of the probe object currently looked at


def probe_functions(path=PROBES):
    """[(name, instructions, entries, __CHP test)] for every function of a C file compiled with the project's flags."""
    code, rel, publics = match.parse_obj(match.compile_c(path))
    code = bytearray(code)
    names = {o: t[1] for o, _, _, t, _ in rel}
    fix = set()
    for o, size, self_rel, (kind, name), disp in rel:  # resolve pointers into _TEXT (jump tables) at base 0x100000
        if not self_rel and name == '_TEXT':
            v = int.from_bytes(code[o:o + 4], 'little') + disp + 0x100000
            code[o:o + 4] = v.to_bytes(4, 'little')
        elif self_rel and kind == 'ext' and name not in publics:
            code[o:o + 4] = (0x1000000).to_bytes(4, 'little')  # a tail call out of the file, not to the next byte
        fix.add(0x100000 + o)
    FIXED.clear()
    FIXED.update(fix)
    ent = sorted((o + 0x100000, n.rstrip('_')) for n, (s, o) in publics.items() if s == '_TEXT')
    for k, (a, n) in enumerate(ent):
        end = ent[k + 1][0] if k + 1 < len(ent) else 0x100000 + len(code)
        seen = flow(a, end, code, 0x100000, fix)[0]
        yield n, seen, [a], lambda i: names.get(i.address + 1 - 0x100000) == '__CHP'


class Table:
    def __init__(self):
        self.probe, self.matched = {}, {}
        for n, seen, _, _ in probe_functions():
            if n.startswith('x_'):
                continue
            for i in seen.values():
                self.probe.setdefault(form(i), n)
        for a in starts:
            if funcs[a]['status'] == 'matching' and a not in ASM_FUNCTIONS:
                for i in scan_flow(a)[0].values():
                    self.matched.setdefault(form(i), a)

    def classify(self, i):
        m, f = mnemonic(i), form(i)
        key = m if m in INTRINSIC else i.mnemonic
        if key in INTRINSIC:
            return 'B', INTRINSIC[key] + (f' (probe {self.probe[f]})' if f in self.probe else '')
        bare = i.mnemonic.split()[-1]  # without a rep prefix
        if bare in ASM_ONLY or ASM_GROUPS & set(i.groups) and not i.mnemonic.startswith(('movs', 'f')):
            return 'C', ASM_ONLY.get(bare, 'MMX/SSE/cmov: no path')
        if f in self.matched or f in self.probe:
            return 'A', ', '.join(([f'0x{self.matched[f]:x}'] if f in self.matched else [])
                                  + ([f'probe {self.probe[f]}'] if f in self.probe else []))
        return '?', UNPROVEN.get(i.mnemonic, 'no evidence')


def scan_flow(a):
    """Flow of a function up to the next one (functions.csv sizes are sometimes short)."""
    k = bisect.bisect_right(starts, a)
    return flow(a, min(starts[k] if k < len(starts) else LIBRARY_START, LIBRARY_START))


def asm_functions():
    """Matching functions whose source file has a pragma aux with code; they can't prove the compiler emits a form."""
    return {int(a, 16) for p in (ROOT / 'src').rglob('*.c') if p.name in ASM_SOURCES
            for a, _ in match.MARK.findall(p.read_text(errors='replace'))}


ASM_FUNCTIONS = asm_functions()


def hits(table, seen, entries):
    out = [(i.address, c, f'{form(i)}: {why}') for i in seen.values() for c, why in [table.classify(i)] if c in 'C?']
    return sorted(out + [(a, 'C', what) for a, what in sequences(seen, entries)])


def padding(a, end):
    """Skip the no-ops and zeros between functions."""
    while a < end:
        p = next((p for p in PADDING if img[a - base:a - base + len(p)] == p), None)
        if not p:
            break
        a += len(p)
    return a


def gaps(covered):
    """Byte runs outside every function's flow and tables that aren't padding: [(start, end)]."""
    a, out = starts[0], []
    while a < LIBRARY_START:
        if a in covered:
            a += 1
            continue
        e = next(b for b in range(a, LIBRARY_START + 1) if b == LIBRARY_START or b in covered)
        s = padding(a, e)
        if s < e:
            out.append((s, e))
        a = e
    return out


def excerpt(seen, a, n=3):
    k = sorted(seen)
    j = k.index(a)
    return '\n'.join(f'      {"->" if x == a else "  "} {x:06x}  {seen[x].bytes.hex():18} {seen[x].mnemonic} {seen[x].op_str}'
                     for x in k[max(0, j - n):j + n + 1])


def scan(a):
    """One function, in a worker process: (addresses it covers, flow problems, hits, code around each hit)."""
    seen, tables, problems = scan_flow(a)
    found = hits(scan.table, seen, [a])
    covered = set(tables).union(*(range(x, x + i.size) for x, i in seen.items()))
    return covered, problems, found, [excerpt(seen, x) for x, _, _ in found]


def set_table(table):
    scan.table = table


def main():
    table = Table()
    if '--table' in sys.argv:
        count = collections.defaultdict(lambda: [0, 0, None])
        for a in starts:
            if a < LIBRARY_START:
                for i in scan_flow(a)[0].values():
                    c = count[form(i)]
                    c[funcs[a]['status'] != 'matching'] += 1
                    c[2] = c[2] or i
        for f, (m, u, i) in sorted(count.items(), key=lambda x: (table.classify(x[1][2])[0], x[0])):
            c, why = table.classify(i)
            print(f'{c}  {f:28} matching {m:6}  unfinished {u:6}  {why}')
        return
    if len(sys.argv) > 1:
        seen, _, problems = scan_flow(int(sys.argv[1], 16))
        bad = collections.defaultdict(list)
        for a, _, what in hits(table, seen, [min(seen)]):
            bad[a].append(what)
        for a in sorted(seen):
            i = seen[a]
            print(f'{table.classify(i)[0]}  {a:06x}  {i.bytes.hex():18} {i.mnemonic} {i.op_str}  {"; ".join(bad[a])}')
        print(*problems, sep='\n')
        return

    todo = [a for a in starts if a < LIBRARY_START]
    with concurrent.futures.ProcessPoolExecutor(min(match.WORKERS, 61), initializer=set_table, initargs=(table,)) as pool:
        scans = dict(zip(todo, pool.map(scan, todo, chunksize=20)))  # 61: Windows' limit for a process pool

    # Validation: fpu.c's fistp is found, nothing else in the matching functions or the probes is.
    wrong = []
    asm_found = set()
    for a in starts:
        if funcs[a]['status'] == 'matching' and a < LIBRARY_START:
            found = scans[a][2]
            if a in ASM_FUNCTIONS:
                asm_found |= {a for _ in found}
            else:
                wrong += [(a, h) for h in found]
    probe_hits, missed = [], []
    for n, seen, e, chp in probe_functions():
        found = sequences(seen, e, chp)
        if n.startswith('x_'):
            if not found and not any(table.classify(i)[0] in 'C?' for i in seen.values()):
                missed.append(n)
        else:
            probe_hits += [(n, h) for h in found]
    FIXED.clear()
    print(f'validation: pragma aux found in {", ".join(hex(a) for a in sorted(asm_found))} (expected 0x40a070, 0x40a090); '
          f'false hits: {len(wrong)} in matching functions, {len(probe_hits)} in the probes; asm probes missed: {", ".join(missed) or "none"}')
    for x in wrong + probe_hits:
        print('  ', x)
    if asm_found != {0x40a070, 0x40a090} or wrong or probe_hits or missed:
        sys.exit('validation failed: fix the classification before trusting the scan')

    covered, total, flagged, problems = set(), 0, 0, []
    for a, (addresses, p, found, excerpts) in scans.items():
        covered |= addresses
        if funcs[a]['status'] in ('matching', 'library'):
            continue
        total += 1
        problems += [(a, q) for q in p]
        flagged += bool(found)
        for (x, c, what), lines in zip(found, excerpts):
            print(f'  {c}  0x{a:x} {funcs[a]["name"]} +0x{x - a:x}  {what}')
            print(lines)
    print(f'{total} unfinished functions scanned, {flagged} with hits; {len(BAD_ENTRIES.keys() & funcs.keys())} bad entries left out')
    for a, p in problems:
        print(f'  flow of 0x{a:x}: {p}')

    print('code and data outside every known function (data = not decodable, or pointers):')
    for s, e in gaps(covered):
        while s < e:
            seen, _, p = flow(s, e)
            stop = max((x + i.size for x, i in seen.items()), default=s)
            kind = 'data' if s in relocs or s in CONSTANTS or not seen or any('not an' in q or 'past' in q for q in p) else 'code'
            print(f'  {kind}  0x{s:x}-0x{stop if kind == "code" else e:x}  {img[s - base:min(e, s + 16) - base].hex()}')
            if kind == 'data':
                break
            for x, c, what in hits(table, seen, [s]):
                print(f'    {c}  +0x{x - s:x}  {what}')
            s = padding(stop, e)


if __name__ == '__main__':
    main()
