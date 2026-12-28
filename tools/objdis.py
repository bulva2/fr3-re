"""Original code next to ours for the functions of a source file, aligned instruction by instruction (`!` marks differing
lines; relocated bytes and branch targets are ignored). Ours is located by its symbol, so a function whose length differs
doesn't spoil the ones after it, and the count of differing instructions is what trysrc.py and searchsrc.py report.
Without addresses: the count for every function of the file.
--int: compares with the international exe; the addresses, given and printed, are its own.
Usage: python tools/objdis.py <src/file.c> [<hex address of a function in it> ...] [--int]"""
import csv, difflib, pathlib, sys
import capstone, pefile
import match

src, wanted = pathlib.Path(sys.argv[1]).resolve(), [int(a, 16) for a in sys.argv[2:]]
code, relocs, publics = match.parse_obj(match.compile_c(src))
fix = {o + k for o, n, *_ in relocs for k in range(n)}
img = pefile.PE(str(match.ORIGINAL), fast_load=True).get_memory_mapped_image()
sizes = {int(r['address'], 16): int(r['size']) for r in csv.DictReader(open(match.TABLES / 'functions.csv'))}
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True
starts = sorted(o for s, o in publics.values() if s == '_TEXT') + [len(code)]


def filler(i):
    return i.mnemonic in ('nop', 'lea', 'mov') and len(set(i.op_str.translate({91: None, 93: None}).split(', '))) == 1


def key(i, relocated):
    if i.group(capstone.CS_GRP_JUMP) or i.group(capstone.CS_GRP_CALL) and i.bytes[0] == 0xe8:
        return i.mnemonic
    return tuple(None if k in relocated else b for k, b in enumerate(i.bytes))


text = src.read_bytes().decode('latin-1').replace('\r\n', '\n')
for addr in wanted:
    match.find_function(text, addr)  # stops if it isn't there
for addr, name in match.markers(text):
    addr = int(addr, 16)
    if wanted and addr not in wanted or addr not in sizes:
        continue
    start = next(o for p, (_, o) in publics.items() if p == name + '_' or p.startswith(f'_{name}@'))
    end = match.before_table(start, next(o for o in starts if o > start), fix)
    theirs = list(md.disasm(img[addr - 0x400000:addr - 0x400000 + sizes[addr]], addr))
    ours = list(md.disasm(code[start:end], addr))  # shown at the original's address
    last = next((k for k in range(len(ours) - 1, -1, -1) if ours[k].mnemonic in ('ret', 'jmp')), len(ours))
    ours = [i for k, i in enumerate(ours) if k <= last or not filler(i)]
    relocated = [{k for k in range(i.size) if i.address - addr + start + k in fix} for i in ours]
    a, b = [], [key(i, r) for i, r in zip(ours, relocated)]
    # The original's relocated bytes aren't marked: an instruction equal to one of ours but for our relocated bytes is it.
    masks = {(len(k), m) for k in b if type(k) is tuple and (m := tuple(n for n, x in enumerate(k) if x is None))}
    known = set(b)
    for i in theirs:
        k = key(i, ())
        if type(k) is tuple and k not in known:
            for length, mask in masks:
                masked = tuple(None if n in mask else x for n, x in enumerate(k))
                if length == len(k) and masked in known:
                    k = masked
        a.append(k)
    ops = difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes()
    print(f'{sum(max(i2 - i1, j2 - j1) for op, i1, i2, j1, j2 in ops if op != "equal"):4} of {len(a):4}  0x{addr:x} {name}')
    if not wanted:
        continue
    for op, i1, i2, j1, j2 in ops:
        for k in range(max(i2 - i1, j2 - j1)):
            o, u = (theirs[i1 + k] if i1 + k < i2 else None), (ours[j1 + k] if j1 + k < j2 else None)
            fo, fu = (f'{i.address:06x} {i.mnemonic} {i.op_str}' if i else '' for i in (o, u))
            print(f'{"  " if op == "equal" else "! "}{fo:52} {fu}')
