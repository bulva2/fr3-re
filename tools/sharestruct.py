"""Replaces a file's own partial copies of structs by the shared ones from headers. Members are matched by offset (layouts from the preprocessed
sources), the compiler's "Name 'x' not found" errors tell which uses belong to which struct, and the result is kept only if match.py finds as
much as before; otherwise the file is put back and the attempt saved in scratch/share.
Usage: python tools/sharestruct.py <src/file.c> [-n] <LOCAL>=<SHARED>@<header.h>[+header2.h] ...   (-n: only print the member map)
A header outside src/include is given by its path below src (fr3/source/database/db_car.h)."""
import os, pathlib, re, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match
from pycparser import c_ast, c_parser

BASE = {'char': 1, 'short': 2, 'int': 4, 'long': 4, 'float': 4, 'double': 8, '__int64': 8, 'void': 0}


def preprocess(path, text):
    folder = pathlib.Path(tempfile.mkdtemp(prefix='share'))
    f = folder / path.name
    f.write_bytes(text.replace('\r\n', '\n').replace('\n', '\r\n').encode('latin-1'))
    out = folder / 'o.i'
    r = match.run_compiler([f'-i={match.win(path.resolve().parent)}', *match.FLAGS, '-p', f'-fo={match.win(out)}', match.win(f)], folder)
    t = out.read_text('latin-1') if out.exists() else r.stdout
    t = re.sub(r'(?m)^\s*#.*$', '', t)
    t = re.sub(r'\b(__stdcall|__cdecl|_cdecl|__pascal|__watcall|_WCRTLINK|_WCNEAR|__near|__far|near|far|__export|__interrupt|__loadds)\b', '', t)
    return re.sub(r'\b(__int64)\b', 'long long', t)


class Types:
    def __init__(self, text):
        self.td, self.st, self.en = {}, {}, {}
        for d in c_parser.CParser().parse(text).ext:
            if isinstance(d, c_ast.Typedef):
                self.td[d.name] = d.type
            self.walk(d)

    def walk(self, n):
        for _, c in n.children():
            self.walk(c)
        if isinstance(n, (c_ast.Struct, c_ast.Union)) and n.decls and n.name:
            self.st[n.name] = n
        if isinstance(n, c_ast.Enum) and n.values:
            v = -1
            for e in n.values.enumerators:
                v = self.const(e.value) if e.value else v + 1
                self.en[e.name] = v

    def const(self, n):
        if isinstance(n, c_ast.Constant):
            return int(n.value.rstrip('uUlL'), 0)
        if isinstance(n, c_ast.ID):
            return self.en[n.name]
        if isinstance(n, c_ast.UnaryOp):
            if n.op == 'sizeof':
                return self.size(n.expr.type if isinstance(n.expr, c_ast.Typename) else n.expr)[0]
            return {'-': lambda a: -a, '+': lambda a: a, '~': lambda a: ~a}[n.op](self.const(n.expr))
        if isinstance(n, c_ast.BinaryOp):
            a, b = self.const(n.left), self.const(n.right)
            return {'+': a + b, '-': a - b, '*': a * b, '/': b and a // b, '<<': a << max(b, 0) if b < 64 else 0, '>>': a >> max(b, 0), '|': a | b, '&': a & b}[n.op]
        raise ValueError(type(n))

    def strip(self, t):
        while True:
            if isinstance(t, (c_ast.TypeDecl, c_ast.Typename)):
                t = t.type
            elif isinstance(t, c_ast.IdentifierType) and t.names[-1] in self.td:
                t = self.td[t.names[-1]]
            elif isinstance(t, (c_ast.Struct, c_ast.Union)) and not t.decls and t.name in self.st:
                return self.st[t.name]
            else:
                return t

    def size(self, t):
        """(size, alignment)"""
        t = self.strip(t)
        if isinstance(t, (c_ast.PtrDecl, c_ast.Enum)):
            return 4, 4
        if isinstance(t, c_ast.ArrayDecl):
            s, a = self.size(t.type)
            return s * self.const(t.dim), a
        if isinstance(t, c_ast.IdentifierType):
            n = t.names
            s = 8 if n.count('long') == 2 else next((BASE[x] for x in ('char', 'short', 'double', 'float', 'void') if x in n), 4)
            return s, max(s, 1)
        m, s, a = self.members(t)
        return s, a

    def members(self, t):
        """[(name, bit offset, bits, type)], size, alignment"""
        t = self.strip(t)
        out, off, al = [], 0, 1
        union, top = isinstance(t, c_ast.Union), 0
        for d in t.decls or []:
            if union:
                off = 0
            s, a = self.size(d.type)
            al = max(al, a)
            if d.bitsize is not None:
                b = self.const(d.bitsize)
                if b == 0 or off // (s * 8) != (off + b - 1) // (s * 8):
                    off = (off + s * 8 - 1) // (s * 8) * s * 8
                if d.name:
                    out.append((d.name, off, b, d.type))
                off += b
            else:
                off = (off + a * 8 - 1) // (a * 8) * a * 8
                out.append((d.name, off, s * 8, d.type))
                off += s * 8
            top = max(top, off)
        return out, (top + al * 8 - 1) // (al * 8) * al, al

    def find(self, t, off, bits):
        """the path of the member of t that covers exactly this place"""
        t = self.strip(t)
        if isinstance(t, c_ast.ArrayDecl):
            s = self.size(t.type)[0] * 8
            if off % s + bits > s:
                return None
            r = self.find(t.type, off % s, bits) if (off % s, s) != (0, bits) else ''
            return None if r is None else f'[{off // s}]{r}'
        if not isinstance(t, (c_ast.Struct, c_ast.Union)):
            return None
        for n, o, b, ty in self.members(t)[0]:
            if o <= off and off + bits <= o + b:
                r = '' if n and (o, b) == (off, bits) else self.find(ty, off - o, bits)
                if r is not None:
                    return (f'.{n}' if n else '') + r
        return None


def struct_span(text, name):
    for m in re.finditer(r'(?ms)^(?:typedef )?struct(?: \w+)?\n\{\n.*?^\}[^\n]*;[^\n]*\n', text):
        if re.search(r'^\}\s*' + name + r'\s*;', m[0], re.M):
            a = m.start()
            c = re.search(r'/\*(?:(?!\*/).)*\*/\n\Z', text[:a], re.S)
            return c.start() if c else a, a, m.end(), m[0]
    sys.exit(f'no struct {name}')


def include(path, header):
    """A header of src/include by its name, any other by its path below src."""
    if '/' not in header:
        return f'<{header}>'
    return '"' + os.path.relpath(match.ROOT / 'src' / header, path.resolve().parent).replace('\\', '/') + '"'


def score(path):
    r = subprocess.run([sys.executable, str(match.ROOT / 'tools/match.py'), str(path)], capture_output=True, text=True,
                       env=dict(os.environ, NO_CSV='1')).stdout
    m = re.search(r'(\d+)/(\d+) functions matching; data differs in (\d+)', r)
    if not m:
        try:
            match.compile_c(path.resolve())
        except SystemExit as e:
            r = str(e)
    return ((int(m[1]), -int(m[3])) if m else (-1, 0)), r


def errors(path, text):
    ob = match.compile_text(path, re.sub(r'(?m)^#line.*$', '', text))
    return [] if ob is not None else re.findall(r'\((\d+)\): Error! (E\d+): ([^\r\n]*)', match.compile_text.error)


def badness(es):  # a wrong choice shows as "Name 'zz..' not found"; a right one can uncover the next error of a chain
    return sum("Name 'zz" in m for _, _, m in es), len(es)


def move_externs(path, want):
    """More declarations in the headers move the edges of the _BSS blocks: move the last externs below the globals until it fits."""
    original = path.read_bytes()
    t = original.decode('latin-1').replace('\r\n', '\n')
    f = t.index('// FUNCTION:')
    head = t[:f]
    ex = list(re.finditer(r'(?m)^extern [^;]*;[^\n]*\n', head))
    step = max(1, len(ex) // 14)
    for k in range(step, len(ex) + 1, step):
        h, moved = head, ''
        for m in reversed(ex[-k:]):
            h, moved = h[:m.start()] + h[m.end():], m[0] + moved
        path.write_bytes((h.rstrip() + '\n\n' + moved + '\n' + t[f:]).replace('\n', '\r\n').encode('latin-1'))
        s = score(path)
        if s[0] >= want:
            return s, k
    path.write_bytes(original)
    return None, 0


def main():
    args = sys.argv[1:]
    dry = '-n' in args
    args = [a for a in args if a != '-n']
    path = pathlib.Path(args[0])
    original = path.read_bytes()
    text = original.decode('latin-1').replace('\r\n', '\n')
    pairs, headers = [], []
    for a in args[1:]:
        local, rest = a.split('=')
        shared, _, hs = rest.partition('@')
        pairs.append((local, shared))
        headers += [h for h in hs.split('+') if h and h not in headers]
    local_types = Types(preprocess(path, text))
    shared_types = Types(preprocess(path, ''.join(f'#include "{(match.ROOT / "src" / h).as_posix()}"\n' if '/' in h else f'#include <{h}>\n' for h in headers)))
    number, final, problems = 0, {}, []
    for local, shared in pairs:
        a, s, e, body = struct_span(text, local)
        new = body
        for n, off, bits, ty in local_types.members(local_types.td[local])[0]:
            if n is None:
                continue
            p = shared_types.find(shared_types.td[shared], off, bits)
            if dry:
                print(f'{local}.{n} {off // 8:#x}.{off % 8} -> {p}')
            z = f'zz{number}'
            number += 1
            final[z] = p[1:] if p else None, f'{local}.{n}'
            new = re.sub(r'\b%s\b(?=\s*(?:\[[^\]]*\]\s*)*(?::\s*\w+\s*)?[;,)])' % n, z, new, count=1)
        text = text[:s] + new + text[e:]
    if dry:
        return
    rename = {}
    for z, (p, n) in final.items():
        rename.setdefault(n.split('.')[1], []).append(z)
    for _ in range(12):
        es = errors(path, text)
        if not es:
            break
        lines, todo = text.split('\n'), set()
        for ln, code, msg in es:
            m = re.match(r"Name '(\w+)' not found", msg)
            if m and m[1] in rename:
                todo.add((int(ln) - 1, m[1]))
        if not todo:  # a pointer that has the shared type already: the final name at once
            for ln, code, msg in es:
                m = re.match(r"Name '(zz\d+)' not found", msg)
                if m and final[m[1]][0]:
                    lines[int(ln) - 1] = re.sub(r'\b%s\b' % m[1], final[m[1]][0], lines[int(ln) - 1])
                    todo.add(None)
            if todo:  # (its struct is only known once the header is in)
                text = '\n'.join(lines)
                break
            sys.exit('stuck: ' + str(es[:5]))
        for ln, n in todo:
            zs = rename[n]
            pat = re.compile(r'((?:->|\.)\s*|offsetof\(\w+, )' + n + r'\b')
            where = [j for j in (ln, ln - 1, ln + 1, ln - 2, ln - 3) if 0 <= j < len(lines) and pat.search(lines[j])][:1]
            if not where:
                where = [j for j, l in enumerate(lines) if (m := re.match(r'\s*#define (\w+)', l)) and pat.search(l) and any(re.search(r'\b%s\b' % m[1], lines[k]) for k in (ln, max(ln - 1, 0)))]
            count = sum(1 for l, c, m in es if int(l) - 1 == ln and m.startswith(f"Name '{n}' not found"))
            for j in where:
                found = list(pat.finditer(lines[j]))
                if len(zs) == 1 and (len(found) <= count or lines[j].lstrip().startswith('#define')):
                    lines[j] = pat.sub(lambda m: m[1] + zs[0], lines[j])
                    continue
                for _ in range(count):  # which of the uses, and which struct's member: the one that leaves the fewest errors
                    tries = [lines[j][:m.start()] + m[1] + z + lines[j][m.end():] for m in pat.finditer(lines[j]) for z in zs]
                    if tries:
                        lines[j] = min(tries, key=lambda x: badness(errors(path, '\n'.join(lines[:j] + [x] + lines[j + 1:]))))
        text = '\n'.join(lines)
    else:
        sys.exit(f'{path}: still failing: ' + str(errors(path, text)[:5]))
    for local, shared in pairs:
        a, s, e, body = struct_span(text, local)
        cut = text[a:s]
        text = text[:a] + (cut if cut and not re.search(r'known members|as in|from |of the car|CAR_|see ', cut) else '') + text[e:].lstrip('\n')
    for local, shared in pairs:
        text = re.sub(r'\b%s\b' % local, shared, text)
    used = set(re.findall(r'\bzz\d+\b', text))
    for z in used:
        p, n = final[z]
        if not p:
            problems.append(n)
        text = re.sub(r'\b%s\b' % z, p or 'NO_' + n.split('.')[1], text)
    names = set()
    for h in headers:
        ht = (match.ROOT / ('src' if '/' in h else 'src/include') / h).read_text('latin-1')
        names |= set(re.findall(r'(?m)^extern [^;(]*?\*?(\w+)(?:\[[^\]]*\])*(?:\(|;)', ht)) | set(re.findall(r'(?m)^\w[\w \t]*?\**(\w+)\([^;{]*\);', ht))
        defs = set(re.findall(r'(?m)^#define (\w+)', ht))
        for d in defs:
            text = re.sub(r'(?m)^#define %s(?=[ (\t\n])[^\n]*\n' % d, '', text)
    for n in names:
        text = re.sub(r'(?m)^extern [^;(\n]*?\b%s\b(?:\[[^\]]*\])*(?:\([^;]*\))?;[^\n]*\n' % n, '', text)
    k = [m.end() for m in re.finditer(r'(?m)^#include[^\n]*\n', text)][-1]
    new = [h for h in headers if include(path, h) not in text]
    text = text[:k] + ''.join(f'#include {include(path, h)}\n' for h in new) + text[k:]
    text = re.sub(r'\n{3,}', '\n\n', text)
    before = score(path)
    path.write_bytes(text.replace('\n', '\r\n').encode('latin-1'))
    after = score(path)
    if after[0] < before[0] and not problems and '_BSS of this file' in after[1]:
        fixed, k = move_externs(path, before[0])
        if fixed:
            after = fixed
            print(f'{k} externs moved below the globals')
    if after[0] < before[0] or problems:
        keep = match.ROOT / 'scratch' / 'share' / path.name
        keep.parent.mkdir(parents=True, exist_ok=True)
        keep.write_bytes(path.read_bytes())
        path.write_bytes(original)
        print(f'reverted {path}: {before[0]} -> {after[0]}, no member for {problems}, attempt in {keep}')
        print('\n'.join(l[:220] for l in after[1].splitlines() if ' OK ' not in l)[-1500:])
    else:
        print(f'ok {path}: {before[0]} -> {after[0]}')


try:
    main()
except c_parser.ParseError as e:
    sys.exit(f"{sys.argv[1]}: doesn't parse: {e}")
