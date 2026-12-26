"""Only needed for the macOS setup, which uses Binary Ninja; with Ghidra, ghidra_types.py and ghidra_names.py do this.
What our sources know about fr3.exe, written down for Binary Ninja: every struct, enum and typedef, the prototype of every
function and the type of every global. tools/binja_import.py, run inside Binary Ninja, applies it.
Binary Ninja doesn't know Watcom's calling convention, so every function type says where its parameters are (`int size @ ebx`):
EAX, EDX, EBX, ECX in turn, floats and whatever follows them on the stack. The database keeps that, it needs no plugin.
--check compares the stack parameters with the original: a function that pops N bytes ends in `ret N`.
Usage: python tools/binja_export.py [--check]      (writes scratch/binja/fr3.h, the types, and fr3.json, all the rest)"""
import bisect, collections, concurrent.futures, copy, csv, json, os, pathlib, re, sys, tempfile, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pycparser import c_ast as A, c_generator, c_parser
import match
from ghidra_types import split_top  # needs no Ghidra

ROOT, OUT = match.ROOT, match.ROOT / 'scratch' / 'binja'
LIBRARY = 0x532c00  # Watcom's runtime starts here
REGISTERS = ['eax', 'edx', 'ebx', 'ecx']
# pycparser knows no __stdcall: `restrict` after the `*` and `_Noreturn` stand for it until the text is written.
# Inside a `#pragma pack` in the headers, which split_top drops. All other structs come out right without (sizes and offsets
# compared with Watcom's).
PACKED = {'NETWORK_PLAYER', 'TIMER_BASE', 'WAVEFORMATEX', '__iobuf'}
CPLUSPLUS = r'\b(class|new|delete|this|using|private|public|protected|template|virtual|operator|friend|namespace|try|catch|throw|bool|true|false|' \
            r'typename|mutable|explicit|export|typeid|and|or|not|xor)\b'
CLEAN = [(r'\(\s*__stdcall\s*\*', '(* restrict '), (r'\b__stdcall\b', ' _Noreturn '), (r'\b__int64\b', 'long long'),
         (r'\b(__watcall|__cdecl|__near|__far|__export|__loadds|_Packed|__inline|inline|volatile|register|__based\([^)]*\))\b', ' '),
         (r'\b__declspec\s*\([^)]*\)', ' ')]


def preprocess(src):
    with tempfile.TemporaryDirectory() as d:
        out = pathlib.Path(d) / 'x.i'
        r = match.run_compiler(['-zq', '-p', *match.flags_for(src)[1:], f'-i={match.win(src.parent)}', f'-fo={match.win(out)}', match.win(src)],
                               src.parent)
        if not out.exists():
            sys.exit(f'{src}: {r.stdout}')
        return out.read_text(encoding='latin-1')


def declarations(text):
    """The file's syntax tree without function bodies; a declaration pycparser can't read costs only itself."""
    lines = [re.sub(CPLUSPLUS, r'\1_', line) for line in split_top(text)]  # Binary Ninja reads the header as C++
    lines = [re.sub(r'^((?:extern |static )*)(.*?)\b__stdcall\b(?!\s*\*)', r'\1__stdcall \2', line) for line in lines]
    for a, b in CLEAN:
        lines = [re.sub(a, b, line) for line in lines]
    dropped = []
    while True:
        try:
            return c_parser.CParser().parse('\n'.join(lines)), dropped
        except Exception as e:
            m = re.match(r'[^:]*:(\d+)', str(e))
            n = int(m[1]) - 1 if m else len(lines) - 1
            if not lines[n]:
                n = max(k for k in range(n) if lines[k])
            dropped.append(lines[n])
            lines[n] = ''


class Writer(c_generator.CGenerator):
    """C text of a declaration, with the place of every parameter."""

    def __init__(self, unit):
        super().__init__()
        self.unit = unit

    def visit_FuncDecl(self, n):
        return self._generate_type(n)

    def visit_ParamList(self, n):
        out = []
        for param, place in zip(n.params, self.unit.places(n)):
            out.append(self.visit(param) + (f' @ {place}' if place else ''))
        return ', '.join(out)

    def text(self, node):
        s = re.sub(r'\*\s*restrict\s*', '__stdcall *', ' '.join(self.visit(node).split()))
        s = re.sub(r'\*\s*WATCALL\s*', '__convention("watcall") *', s)
        s = re.sub(r'^((?:static |extern )*)_Noreturn (.*?)(\w+\()', r'\1\2__stdcall \3', s)
        return re.sub(r'^((?:static |extern )*)WATCALL (.*?)(\w+\()', r'\1\2__convention("watcall") \3', s)


class Unit:
    """The declarations of one source file."""

    def __init__(self, tree):
        self.tree, self.stack_only, self.stack = tree, set(), {}  # the last two by id() of a parameter list
        self.mark_stdcall(tree, False)
        self.typedefs, self.structs, self.functions, self.variables = {}, {}, {}, {}
        self.types = collections.OrderedDict()  # (kind, name): node
        for d in tree.ext:
            if isinstance(d, (A.Typedef, A.Decl)):
                self.collect(d)
            if isinstance(d, A.Typedef):
                self.typedefs[d.name] = d
                self.types['typedef', d.name] = d
            elif isinstance(d, A.Decl) and d.name:
                (self.functions if isinstance(d.type, A.FuncDecl) else self.variables)[d.name] = d

    def mark_stdcall(self, n, stdcall):
        """Remember the parameter lists of __stdcall functions and function pointers, and mark Watcom's own with WATCALL, which
        Writer.text turns into the convention's name (tools/binja_watcall.py)."""
        if isinstance(getattr(n, 'type', None), A.FuncDecl) and isinstance(n, (A.PtrDecl, A.Decl)):
            args, marks = n.type.args, n.quals if isinstance(n, A.PtrDecl) else n.funcspec
            if not {'restrict', '_Noreturn'} & set(marks or []) and not (args and isinstance(args.params[-1], A.EllipsisParam)):
                if isinstance(n, A.PtrDecl):
                    n.quals = [*(marks or []), 'WATCALL']
                else:
                    n.funcspec = [*(marks or []), 'WATCALL']
        if isinstance(n, A.FuncDecl):
            if n.args and stdcall:
                self.stack_only.add(id(n.args))
            stdcall = False
        elif isinstance(n, A.PtrDecl):
            stdcall = 'restrict' in (n.quals or [])
        elif isinstance(n, A.Decl):
            stdcall = '_Noreturn' in (n.funcspec or [])
        for _, child in n.children():
            self.mark_stdcall(child, stdcall)

    def collect(self, d):
        """Move the body of every struct, union and enum in d into self.types and leave its name behind."""
        def walk(node, owner):
            if isinstance(node, (A.Struct, A.Union, A.Enum)):
                body = node.decls if not isinstance(node, A.Enum) else node.values
                if not node.name:
                    node.name = owner or f'{node.values.enumerators[0].name}_ENUM'
                if body is not None:
                    full = copy.copy(node)
                    if not isinstance(node, A.Enum):
                        for m in node.decls:
                            walk(m, f'{node.name}_{getattr(m, "name", None) or "part"}')
                    kind = type(node).__name__.lower()
                    self.types[kind, node.name] = full
                    self.structs[kind, node.name] = full
                    if isinstance(node, A.Enum):
                        node.values = None
                    else:
                        node.decls = None
                return
            for _, child in node.children():
                walk(child, owner)
        walk(d, d.name)

    def resolve(self, t):
        """The type under typedefs and declarations."""
        while True:
            if isinstance(t, (A.Decl, A.Typename, A.TypeDecl)):
                t = t.type
            elif isinstance(t, A.IdentifierType) and len(t.names) == 1 and t.names[0] in self.typedefs:
                t = self.typedefs[t.names[0]]
            elif isinstance(t, A.Typedef):
                t = t.type
            else:
                return t

    def size(self, t):
        t = self.resolve(t)
        if isinstance(t, (A.PtrDecl, A.ArrayDecl, A.FuncDecl, A.Enum)):
            return 4
        if isinstance(t, A.IdentifierType):
            names = set(t.names)
            return 8 if 'double' in names or t.names.count('long') > 1 else 1 if 'char' in names else 2 if 'short' in names else \
                0 if 'void' in names else 4
        full = self.structs.get((type(t).__name__.lower(), t.name))
        if not full:
            return None
        sizes, bits = [], 0
        for m in full.decls:
            if m.bitsize is not None:
                bits += int(eval(Writer(self).visit(m.bitsize)))
                continue
            sizes.append((bits + 31) // 32 * 4)
            bits = 0
            inner, count = m.type, 1
            while isinstance(self.resolve(inner), A.ArrayDecl):
                inner = self.resolve(inner)
                count, inner = 99, inner.type  # an array: only "too big for a register" matters
            sizes.append((self.size(inner) or 99) * count)
        sizes.append((bits + 31) // 32 * 4)
        return max(sizes) if isinstance(t, A.Union) else sum(sizes)

    def popped(self, d):
        """Bytes a call through d (a function pointer, or a table of them) takes off the stack; None: d is something else, or its
        declaration says it already (__stdcall)."""
        t = self.resolve(d)
        while isinstance(t, A.ArrayDecl):
            t = self.resolve(t.type)
        t = self.resolve(t.type) if isinstance(t, A.PtrDecl) else None
        if not isinstance(t, A.FuncDecl) or t.args and id(t.args) in self.stack_only:
            return None
        if t.args:
            self.places(t.args)
        return self.stack.get(id(t.args), 0)

    def places(self, params):
        """Where Watcom puts each parameter: a register, a stack offset (4: the first, after the return address) or None where
        the declaration says enough (stack only: __stdcall, variadic, `void`)."""
        items = params.params
        if id(params) in self.stack_only or any(isinstance(p, A.EllipsisParam) for p in items):
            return [None] * len(items)
        free, offset, out = list(REGISTERS), 4, []
        for p in items:
            t, size = self.resolve(p), self.size(p)
            if size == 0:
                out.append(None)
                continue
            is_float = isinstance(t, A.IdentifierType) and set(t.names) & {'float', 'double'}
            if size == 8 and not is_float and isinstance(t, A.IdentifierType):
                pair = next((x for x in (('edx', 'eax'), ('ecx', 'ebx')) if x[0] in free and x[1] in free), None)
                if pair:
                    free = [r for r in free if r not in pair]
                    out.append('"%s:%s"' % pair)
                    continue
            elif not is_float and size in (1, 2, 4) and free:
                out.append(free.pop(0))
                continue
            free = []  # once one is on the stack, so are all after it
            out.append(hex(offset))
            offset += ((size or 4) + 3) & ~3
        self.stack[id(params)] = offset - 4
        return out


def references(node):
    """What a type's definition needs in front of it: {(kind, name, whether its size matters)}."""
    out = set()

    def walk(n, sized):
        if isinstance(n, (A.Struct, A.Union, A.Enum)) and n.name:
            out.add((type(n).__name__.lower(), n.name, sized))
        elif isinstance(n, A.IdentifierType) and len(n.names) == 1:
            out.add(('typedef', n.names[0], sized))
        elif isinstance(n, A.ID):  # the size of an array
            out.add(('constant', n.name, True))
        for _, child in n.children():
            walk(child, sized and not isinstance(n, (A.PtrDecl, A.FuncDecl)))
    for _, child in node.children():
        walk(child, True)
    return out


def prepare_parameters(tree):
    """Give every parameter a form that takes a place: `f(int, char *)` gets names, arrays become the pointers they are, and
    pointers to functions or arrays a typedef of their own."""
    def innermost(t):
        while not isinstance(t, A.TypeDecl):
            t = t.type
        return t

    class V(A.NodeVisitor):
        def visit_ParamList(self, n):
            self.generic_visit(n)
            for k, p in enumerate(n.params):
                if isinstance(p, A.EllipsisParam):
                    continue
                if isinstance(p, A.Typename):
                    base = innermost(p.type).type
                    if isinstance(p.type, A.TypeDecl) and isinstance(base, A.IdentifierType) and base.names == ['void']:
                        continue
                    innermost(p.type).declname = f'arg{k + 1}'
                    p = n.params[k] = A.Decl(f'arg{k + 1}', [], [], [], [], p.type, None, None)
                if isinstance(p.type, A.ArrayDecl):
                    p.type = A.PtrDecl([], p.type.type)
                t = p.type
                while isinstance(t, A.PtrDecl):
                    t = t.type
                if isinstance(t, A.FuncDecl) and isinstance(p.type, A.FuncDecl):
                    p.type = A.PtrDecl([], p.type)
                if isinstance(t, (A.FuncDecl, A.ArrayDecl)):
                    innermost(p.type).declname = ''
                    text = c_generator.CGenerator().visit(p.type)
                    name = f'{p.name}_{zlib.crc32(text.encode()) & 0xffff:04x}'  # the same name for the same type in every file
                    innermost(p.type).declname = name
                    if name not in self.names:
                        self.names.add(name)
                        self.new.append(A.Typedef(name, [], ['typedef'], p.type))
                    p.type = A.TypeDecl(p.name, [], None, A.IdentifierType([name]))

    v, out = V(), []
    v.names = set()
    for d in tree.ext:
        v.new = []
        v.visit(d)
        out += [*v.new, d]
    tree.ext = out


def read(path):
    """One source file: its path, {(kind, name): (text, references, plain members)}, {function: (text, references, stack bytes,
    variadic)}, {variable: (text, references, bytes a call through it pops)}, {function defined here: address}, what couldn't be read."""
    text = preprocess(path)
    tree, dropped = declarations(text)
    prepare_parameters(tree)
    unit, functions = Unit(tree), {}
    writer = Writer(unit)
    for name, d in unit.functions.items():
        d.storage = []
        s = writer.text(d)
        args = d.type.args
        stack = unit.stack.get(id(args), 0)
        if id(args) in unit.stack_only:
            stack = sum(((unit.size(p) or 0) + 3) & ~3 for p in args.params)
        functions[name] = s, references(d), stack, bool(args and any(isinstance(p, A.EllipsisParam) for p in args.params))
    variables = {}
    for name, d in unit.variables.items():
        d.storage, d.init = [], None
        variables[name] = writer.text(d), references(d), unit.popped(d)
    marks = {name: int(a, 16) for a, name in match.MARK.findall(path.read_text(encoding='latin-1').replace('\r\n', '\n'))}
    members = lambda d: [m.name for m in getattr(d, 'decls', None) or [] if m.name and m.bitsize is None]
    types = {k: (writer.text(d), references(d), members(d)) for k, d in unit.types.items()}
    return str(path.relative_to(ROOT)), types, functions, variables, marks, dropped


def richest(variants):
    """Files declare only the members they use: take the definition with the most real names, then the most common one."""
    real = lambda text: len({w for w in re.findall(r'\b[A-Za-z_]\w*', text) if not re.match(r'(unknown|data|field|pad|methods|dummy)', w)})
    return max(variants, key=lambda v: (real(v[0]), variants[v], v[0]))


class Header:
    """All types that are needed, each after the ones it needs."""

    def __init__(self, units):
        found = collections.defaultdict(collections.Counter)
        for _, types, *_ in units:
            for key, (text, needs, members) in types.items():
                found[key][text, frozenset(needs), tuple(members)] += 1
        self.types = {key: richest(v) for key, v in found.items()}
        self.lines, self.done, self.constants, self.tags = [], set(), set(), []
        self.owner = {c: name for (kind, name), v in self.types.items() if kind == 'enum' for c in re.findall(r'(?<=[{,] )\w+', v[0])}

    def need(self, needs):
        for kind, name, sized in sorted(needs):
            self.add(kind, name, sized)

    def add(self, kind, name, sized):
        if kind == 'constant' and name in self.owner:
            return self.add('enum', self.owner[name], True)
        if (kind, name, sized) in self.done or (kind, name) not in self.types or name == 'wchar_t':  # C++ has that one
            return
        self.done.add((kind, name, sized))
        text, needs, _ = self.types[kind, name]
        if kind == 'typedef':
            array = '[' in text and '(' not in text
            self.need({(k, n, v and (sized or array)) for k, n, v in needs})
            if not (kind, name, not sized) in self.done:
                self.lines.append(text + ';')
        elif kind == 'enum':
            if not (kind, name, not sized) in self.done:
                self.lines.append(re.sub(r'(?<=[{,] )(\w+)', self.constant(name), text) + ';')
        else:
            if (kind, name) not in self.tags:
                self.tags.append((kind, name))
            if sized:
                self.need(needs)
                self.lines.append((text.replace('struct', 'struct __attribute__((packed))', 1) if name in PACKED else text) + ';')
            else:  # only its name for now; its body when everything else is there
                self.later.append((kind, name))

    later = []

    def constant(self, owner):
        def f(m):  # two enums with the same constant: C doesn't allow that
            name = m[1] if m[1] not in self.constants else f'{owner}_{m[1]}'
            self.constants.add(name)
            return name
        return f

    def finish(self):
        while self.later:
            self.add(*self.later.pop(), True)
        return [f'{kind} {name};' for kind, name in self.tags] + self.lines


def rows(name):
    return list(csv.DictReader(open(ROOT / 'docs' / name)))


def main():
    files = sorted(f for f in (ROOT / 'src').rglob('*.c') if not f.parent.name.startswith('_tmp'))
    with concurrent.futures.ProcessPoolExecutor() as pool:
        units = list(pool.map(read, files, chunksize=4))
    if '--check' in sys.argv:
        check(units)
    header = Header(units)
    # Prototypes: from the file that defines the function, else the most common declaration.
    declared, defined = collections.defaultdict(collections.Counter), {}
    for _, _, functions, _, marks, _ in units:
        for name, (text, needs, *_) in functions.items():
            declared[name][text, frozenset(needs)] += 1
            if name in marks:
                defined[name] = text, needs
    prototype = lambda name: defined.get(name) or (declared[name].most_common(1)[0][0] if name in declared else None)
    code = {int(r['address'], 16): r['name'].rstrip('_') for f in ('library.csv', 'library_extra.csv') for r in rows(f)}
    code.update({int(r['address'], 16): r['name'] for r in rows('functions.csv') if r['status'] != 'library'})
    data = {int(r['address'], 16): r['name'][1:] for r in rows('symbols.csv') if r['kind'] == 'data' and r['name'].startswith('_')}
    variables = collections.defaultdict(collections.Counter)
    for _, _, _, some, _, _ in units:
        for name, (text, needs, popped) in some.items():
            variables[name][text, frozenset(needs), popped] += 1
    out = {'functions': [], 'data': [], 'calls': [], 'constants': [], 'own': []}
    pops = {}
    declarations, seen = [], set()
    for address, name in sorted(code.items()):
        found = prototype(name) if name != '__CHP' else ('void __convention("watcall") __CHP(void)', ())  # rounds ST(0), touches nothing else
        if found and name not in seen:
            header.need(found[1])
            declarations.append(f'extern {found[0]};')
        seen.add(name)
        out['functions'].append([address, name])
        if not found and address < LIBRARY:
            out['own'].append(name)
    addresses = sorted(data)
    for address, name in sorted(data.items()):
        room = 0  # for `x[]`, which Binary Ninja would read as a pointer: the bytes up to the next global
        if name in variables and name not in seen:
            sized = [v for v in variables[name] if '[]' not in v[0]] or list(variables[name])
            text, needs, pops[address] = max(sized, key=lambda v: (variables[name][v], v[0]))
            header.need(needs)
            if '[]' in text:
                room = min(addresses[bisect.bisect_right(addresses, address):] or [address]) - address
                text = text.replace('[]', '[1]', 1)
            declarations.append(f'extern {text};')
        seen.add(name)
        out['data'].append([address, name, room])
    scan(out, pops)
    OUT.mkdir(parents=True, exist_ok=True)
    lines = header.finish()
    (OUT / 'fr3.h').write_text('\n'.join(['/* Written by tools/binja_export.py */', *lines, *declarations]) + '\n')
    (OUT / 'fr3.json').write_text(json.dumps(out))
    print(f'{len(lines)} type lines, {len(declarations)} prototypes and globals, {len(out["functions"])} function and '
          f'{len(out["data"])} data names, {len(out["calls"])} calls through tables, {len(out["constants"])} constants -> {OUT}')
    return units, header


def scan(out, pops):
    """What Binary Ninja doesn't see by itself, from the original code. calls: [function, address of the call, address of the global it
    goes through, offset in that, bytes popped]: it doesn't know the type of `call [eax*4 + table]`. constants: [address, 'float'
    or 'double']: Watcom keeps them in a writable section, so it doesn't trust their values."""
    import capstone, pefile
    from capstone import x86
    pe = pefile.PE(str(ROOT / 'ghidra' / 'fr3.exe'), fast_load=True)
    img, starts = pe.get_memory_mapped_image(), sorted(pops)
    end = next(0x400000 + x.VirtualAddress + x.SizeOfRawData for x in pe.sections if x.Name.startswith(b'DGROUP'))  # .bss follows
    named, written, constants = {a for a, *_ in out['data']}, set(), {}
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True

    def table(operand):
        """(global, offset in it) for a memory operand at or in a typed global."""
        k = bisect.bisect_right(starts, operand.mem.disp) - 1
        return (starts[k], operand.mem.disp - starts[k]) if operand.type == x86.X86_OP_MEM and operand.mem.disp >= starts[0] else None

    for r in rows('functions.csv'):
        if r['status'] == 'library':
            continue
        function, size, loaded = int(r['address'], 16), int(r['size']), {}
        for i in md.disasm(img[function - 0x400000:function - 0x400000 + size], function):
            o = i.operands
            if i.mnemonic == 'call' and o[0].type != x86.X86_OP_IMM:
                found = table(o[0]) if o[0].type == x86.X86_OP_MEM else loaded.get(o[0].reg)
                if found:
                    out['calls'].append([function, i.address, *found, pops[found[0]]])
            if i.mnemonic == 'mov' and o[0].type == x86.X86_OP_REG:
                loaded[o[0].reg] = table(o[1])
            elif o and o[0].type == x86.X86_OP_REG and i.mnemonic not in ('test', 'cmp', 'push', 'call'):
                loaded.pop(o[0].reg, None)
            for k, x in enumerate(o):
                if x.type == x86.X86_OP_MEM and not x.mem.base and not x.mem.index and 0x541000 <= x.mem.disp < end:
                    if x.access & capstone.CS_AC_WRITE or i.mnemonic in ('fst', 'fstp', 'fist', 'fistp'):
                        written.add(x.mem.disp)
                    elif re.match(r'f(ld|add|subr?|mul|divr?|comp?)$', i.mnemonic) and x.size in (4, 8):
                        constants[x.mem.disp] = 'float' if x.size == 4 else 'double'
    out['constants'] = [[a, t] for a, t in sorted(constants.items()) if a not in named and a not in written]


def check(units):
    import capstone, pefile
    img = pefile.PE(str(ROOT / 'ghidra' / 'fr3.exe'), fast_load=True).get_memory_mapped_image()
    sizes = {int(r['address'], 16): int(r['size']) for r in rows('functions.csv')}
    md, good, wrong = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32), 0, 0
    for path, _, functions, _, marks, _ in units:
        for name, address in marks.items():
            if name not in functions or address not in sizes:
                print(f'  {path}: no prototype for {name}')
                continue
            text, _, stack, variadic = functions[name]
            code = img[address - 0x400000:address - 0x400000 + sizes[address]]
            pops = {int(i.op_str or '0', 16) for i in md.disasm(code, address) if i.mnemonic == 'ret'}
            good += pops == {0 if variadic else stack}
            if pops - {0 if variadic else stack}:
                wrong += 1
                print(f'  {path}: {name} pops {pops}, its prototype says {stack}: {text}')
    print(f'stack parameters: {good} functions agree with their `ret`, {wrong} do not')


if __name__ == '__main__':
    main()
