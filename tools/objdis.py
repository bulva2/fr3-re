"""Disassemble our compiled code for a source file at the original addresses, next to the original.
`!` marks instructions whose bytes differ (relocated bytes ignored).
Usage: python tools/objdis.py <src/file.c> <hex address of a function in it>"""
import csv, os, pathlib, sys
sys.path.insert(0, os.path.dirname(__file__))
import capstone, pefile
import match

ROOT = pathlib.Path(__file__).resolve().parent.parent
src, addr = pathlib.Path(sys.argv[1]).resolve(), int(sys.argv[2], 16)
obj = match.compile_c(src)
code, fix = match.text_segment(obj)
first = match.text_start(src.read_text(errors='replace'), match.parse_obj(obj)[2])
img = pefile.PE(str(ROOT / 'ghidra' / 'fr3.exe')).get_memory_mapped_image()
size = next(int(r['size']) for r in csv.DictReader(open(ROOT / 'docs' / 'functions.csv')) if int(r['address'], 16) == addr)
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
off = addr - first
oi = list(md.disasm(img[addr - 0x400000:addr - 0x400000 + size], addr))
ui = list(md.disasm(code[off:off + size], addr))


def same(o, u):
    """Same encoding, bytes the linker relocates (our fixups) ignored."""
    if o is None or u is None or o.size != u.size or o.address != u.address:
        return False
    k0 = u.address - addr + off
    return all(k0 + k in fix or o.bytes[k] == u.bytes[k] for k in range(o.size))


for k in range(max(len(oi), len(ui))):
    o, u = (oi[k] if k < len(oi) else None), (ui[k] if k < len(ui) else None)
    fo = f'{o.address:06x} {o.mnemonic} {o.op_str}' if o else ''
    fu = f'{u.address:06x} {u.mnemonic} {u.op_str}' if u else ''
    print(f'{"  " if same(o, u) else "! "}{fo:44} {fu}')
