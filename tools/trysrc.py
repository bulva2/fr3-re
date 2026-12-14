"""Try source alternatives for one function: replace a snippet of a file with each candidate, compile, and print how
many bytes of the function differ at its original address, and how many instructions differ (difflib over the two
instruction lists: relocated bytes masked on both sides, branch targets ignored, our function's extent taken from the
object's symbols). Rank by instructions when a variant changes the function's length: every later byte then differs.
Snippets may contain \\n, or be `@file` to read them from a file; the file is left untouched.
Usage: python tools/trysrc.py <src/file.c> <hex function address> "<snippet>" "<alternative>" ["<alternative>" ...]"""
import csv, difflib, os, pathlib, sys
sys.path.insert(0, os.path.dirname(__file__))
import capstone, pefile
import match

ROOT = pathlib.Path(__file__).resolve().parent.parent
src, addr = pathlib.Path(sys.argv[1]).resolve(), int(sys.argv[2], 16)
def arg(a):  # `@path` reads the snippet from a file (long snippets don't fit a command line)
    return pathlib.Path(a[1:]).read_text() if a.startswith('@') else a.replace('\\n', '\n')


old, alts = arg(sys.argv[3]), [arg(a) for a in sys.argv[4:]]
text = src.read_bytes().decode('latin-1').replace('\r\n', '\n')
if old not in text:
    sys.exit('snippet not found')
pe = pefile.PE(str(ROOT / 'ghidra' / 'fr3.exe'), fast_load=True)
pe.parse_data_directories([pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_BASERELOC']])
img, base = pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
row = next(r for r in csv.DictReader(open(ROOT / 'docs' / 'functions.csv')) if int(r['address'], 16) == addr)
size, name = int(row['size']), row['name']
based = {base + e.rva + k for b in pe.DIRECTORY_ENTRY_BASERELOC for e in b.entries if e.type == 3 for k in range(4)}
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True
def padding(b):
    """The compiler's no-op fillers between functions: nop, mov r,r (8b c0, 8b d2, ...), lea r,[r+0] (8d 40 00, 8d 80 0...)."""
    same = len(b) > 1 and (b[1] >> 3 & 7) == (b[1] & 7) != 4
    return b == b'\x90' or (len(b) == 2 and b[0] == 0x8b and b[1] >> 6 == 3 and same) or \
        (len(b) in (3, 6) and b[0] == 0x8d and b[1] >> 6 == len(b) // 3 and same and not any(b[2:]))


def instructions(data, start, relocated):
    """Comparable keys: branches by mnemonic only, everything else by its bytes with relocated ones masked."""
    ins = list(md.disasm(data, start))
    while ins and padding(bytes(ins[-1].bytes)):
        ins.pop()
    return [i.mnemonic if i.group(capstone.CS_GRP_JUMP) or i.group(capstone.CS_GRP_CALL) else
            tuple(None if relocated(i.address + k) else i.bytes[k] for k in range(i.size)) for i in ins]


orig = instructions(img[addr - base:addr - base + size], addr, based.__contains__)
tmp = src.with_name('_try_' + src.name)
try:
    for alt in [old] + alts:
        t = text.replace(old, alt)
        match.write_temp(tmp, t.replace('\n', '\r\n').encode('latin-1'))
        first = int(match.MARK.search(t).group(1), 16)
        code, relocs, publics = match.parse_obj(match.compile_c(tmp))
        fix = {o + k for o, n, *_ in relocs for k in range(n)}
        off = addr - first
        bad = sum(1 for k in range(size) if off + k not in fix and (off + k >= len(code) or code[off + k] != img[addr - base + k]))
        start = publics.get(name + '_', ('_TEXT', off))[1]
        end = min((o for s, o in publics.values() if s == '_TEXT' and o > start), default=len(code))
        mine = instructions(code[start:end], start, fix.__contains__)
        ops = difflib.SequenceMatcher(None, orig, mine, autojunk=False).get_opcodes()
        instr = sum(max(i2 - i1, j2 - j1) for op, i1, i2, j1, j2 in ops if op != 'equal')
        print(f'{bad:4} differ {instr:4} instr | {alt[:100]!r}')
finally:
    match.remove_temp(tmp, tmp.with_suffix('.err'))
