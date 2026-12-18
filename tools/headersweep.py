"""Which `#include` lines make a file's unmatched functions match? The included declarations change the compiler's memory
use and symbol handles, and with them `imul` against shifts, register choices and BSS order (se_updt.c, ss_dt.c). For
every source file with a nonmatching function: compile the file with each header of src/include and a few standard ones
added after its last #include (and with each of its own includes removed), count every function's differing
instructions (objdis.py's count) and print the changes. Unattended; run it under tools/dispatch.py.
Usage: python tools/headersweep.py [src/file.c ...]   (default: every file with a nonmatching function)"""
import csv, difflib, pathlib, re, sys
import capstone, pefile
import match

ROOT = match.ROOT
img = pefile.PE(str(ROOT / 'ghidra' / 'fr3.exe'), fast_load=True).get_memory_mapped_image()
rows = list(csv.DictReader(open(ROOT / 'docs' / 'functions.csv')))
sizes = {int(r['address'], 16): int(r['size']) for r in rows}
open_ = {int(r['address'], 16) for r in rows if r['status'] == 'nonmatching'}
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
STD = ['stddef.h', 'stdlib.h', 'stdio.h', 'limits.h', 'math.h', 'string.h', 'stdarg.h', 'ctype.h', 'float.h']


def key(i, relocated):
    if i.group(capstone.CS_GRP_JUMP) or i.group(capstone.CS_GRP_CALL) and i.bytes[0] == 0xe8:
        return i.mnemonic
    return tuple(None if k in relocated else b for k, b in enumerate(i.bytes))


def counts(src, obj):
    """{address: differing instructions} for the open functions of src in obj (objdis.py's count)."""
    md.detail = True
    code, relocs, publics = match.parse_obj(obj)
    fix = {o + k for o, n, *_ in relocs for k in range(n)}
    starts = sorted(o for s, o in publics.values() if s == '_TEXT') + [len(code)]
    out = {}
    for found in match.MARK.finditer(src.read_bytes().decode('latin-1').replace('\r\n', '\n')):
        addr, name = int(found.group(1), 16), found.group(2)
        if addr not in open_:
            continue
        start = next((o for p, (_, o) in publics.items() if p == name + '_' or p.startswith(f'_{name}@')), None)
        if start is None:
            continue
        end = match.before_table(start, next(o for o in starts if o > start), fix)
        theirs = list(md.disasm(img[addr - 0x400000:addr - 0x400000 + sizes[addr]], addr))
        ours = list(md.disasm(code[start:end], addr))
        last = next((k for k in range(len(ours) - 1, -1, -1) if ours[k].mnemonic in ('ret', 'jmp')), len(ours))
        ours = ours[:last + 1]
        b = [key(i, {k for k in range(i.size) if i.address - addr + start + k in fix}) for i in ours]
        masks = {(len(k), m) for k in b if type(k) is tuple and (m := tuple(n for n, x in enumerate(k) if x is None))}
        known, a = set(b), []
        for i in theirs:
            k = key(i, ())
            if type(k) is tuple and k not in known:
                for length, mask in masks:
                    masked = tuple(None if n in mask else x for n, x in enumerate(k))
                    if length == len(k) and masked in known:
                        k = masked
            a.append(k)
        ops = difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes()
        out[addr] = sum(max(i2 - i1, j2 - j1) for op, i1, i2, j1, j2 in ops if op != 'equal')
    return out


def variants(text):
    lines = text.split('\n')
    inc = [n for n, l in enumerate(lines) if l.startswith('#include')]
    if not inc:
        return {}
    have = {re.sub(r'#include\s*[<"](.*)[>"].*', r'\1', lines[n]) for n in inc}
    out = {}
    for h in sorted({p.name for p in (ROOT / 'src' / 'include').glob('*.h')} | set(STD)):
        if h not in have:
            out[f'+{h}'] = '\n'.join(lines[:inc[-1] + 1] + [f'#include <{h}>'] + lines[inc[-1] + 1:])
            out[f'+{h} first'] = '\n'.join(lines[:inc[0]] + [f'#include <{h}>'] + lines[inc[0]:])
    for n in inc:
        out[f'-{lines[n]}'] = '\n'.join(lines[:n] + lines[n + 1:])
    return out


def main():
    marks = {}
    for f in (ROOT / 'src').rglob('*.c'):
        if f.parent.name.startswith('_tmp'):
            continue
        for a, _ in match.MARK.findall(f.read_bytes().decode('latin-1')):
            marks.setdefault(f, set()).add(int(a, 16))
    files = [pathlib.Path(a).resolve() for a in sys.argv[1:]] or sorted(f for f, a in marks.items() if a & open_)
    for src in files:
        text = src.read_bytes().decode('latin-1').replace('\r\n', '\n')
        base = counts(src, match.compile_c(src))
        vs = variants(text)
        names = list(vs)
        objs = match.parallel(lambda n: match.compile_text(src, vs[n]), names)
        print(f'{src.relative_to(ROOT)}: {dict((hex(a), c) for a, c in base.items())}, {len(names)} variants', flush=True)
        for n, obj in zip(names, objs):
            if obj is None:
                continue
            got = counts(src, obj)
            better = {hex(a): f'{base[a]}->{c}' for a, c in got.items() if c < base.get(a, 9999)}
            worse = sum(1 for a, c in got.items() if c > base.get(a, 0))
            if better:
                zero = [a for a, c in got.items() if c == 0 and base.get(a)]
                print(f'  {n}: {better}{" (" + str(worse) + " worse)" if worse else ""}{"  *** ZERO ***" if zero else ""}', flush=True)


if __name__ == '__main__':
    main()
