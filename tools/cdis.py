"""Compact disassembly for writing a file from: no bytes, addresses only at branch targets, names for calls and globals,
strings and float constants written out, jump tables listed.
Usage: python tools/cdis.py <hex address> [number of functions]     (names of globals from ref/allsyms.csv, see allsyms.py)"""
import csv, pathlib, re, struct, sys
import capstone, pefile

ROOT = pathlib.Path(__file__).resolve().parent.parent
pe = pefile.PE(str(ROOT / 'ghidra' / 'fr3.exe'))
img, base = pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
rows = list(csv.DictReader(open(ROOT / 'docs' / 'functions.csv')))
names = {}
syms = ROOT / 'ref' / 'allsyms.csv'
if syms.exists():
    for line in open(syms):
        a, n, _ = line.split(',', 2)
        names[int(a, 16)] = n.strip('_') if not n.startswith('L$') else n
for r in rows:
    names[int(r['address'], 16)] = r['name'].replace('FUN_00', 'func_')
data = sorted(a for a in names if a >= 0x541000)
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
start, n = int(sys.argv[1], 16), int(sys.argv[2]) if len(sys.argv) > 2 else 1


def text(a):
    o = a - base
    if not 0x541000 <= a < base + len(img) - 4:
        return ''
    s = bytes(img[o:o + 300]).split(b'\0')[0]
    if len(s) >= 3 and all(32 <= c < 127 or c in (9, 10, 13) for c in s):
        return ' "%s"' % s.decode().replace('\n', '\\n').replace('\r', '\\r')
    w = bytes(img[o:o + 400]).decode('utf-16le', 'replace').split('\0')[0]
    if len(w) >= 2 and all(32 <= ord(c) < 127 or c == '\n' for c in w):
        return ' L"%s"' % w.replace('\n', '\\n')
    return ''


def name(a):
    import bisect
    if a in names:
        return names[a]
    i = bisect.bisect(data, a) - 1
    if i >= 0 and a - data[i] < 0x40 and names[data[i]][0] != 'L':
        return '%s+%x' % (names[data[i]], a - data[i])
    return '%x' % a


def operand(i):
    op = i.op_str.replace('dword ptr ', '').replace('byte ptr', 'b').replace('word ptr', 'w').replace('0x', '')
    if i.mnemonic[0] == 'j' or i.mnemonic == 'call':
        if i.op_str.startswith('0x'):
            a = int(i.op_str, 16)
            return names.get(a, '%x' % a) if a in names or i.mnemonic == 'call' else 'L%x' % a
    note = ''
    for m in re.finditer(r'0x[0-9a-f]{6,8}', i.op_str):
        a = int(m[0], 16)
        if base <= a < base + len(img):
            s = text(a) if '[' not in i.op_str else ''
            inside = '[' in i.op_str
            op = op.replace(m[0][2:], name(a) if a in names or a >= 0x541000 and not s else m[0][2:])
            note += s
            if inside and 0x541000 <= a < 0x57d000 and i.mnemonic[0] == 'f':
                o = a - base
                note += ' {%.9g}' % (struct.unpack('<d', img[o:o + 8])[0] if 'qword' in i.op_str else struct.unpack('<f', img[o:o + 4])[0])
        elif 0x3a000000 <= a <= 0x4b000000 or 0xba000000 <= a <= 0xcb000000:
            note += ' {%.9g}' % struct.unpack('<f', struct.pack('<I', a))[0]
    return op + note


for r in [r for r in rows if int(r['address'], 16) >= start][:n]:
    a, size = int(r['address'], 16), int(r['size'])
    ins = list(md.disasm(img[a - base:a - base + size], a))
    targets = {int(i.op_str, 16) for i in ins if i.mnemonic[0] == 'j' and i.op_str.startswith('0x')}
    tables = []
    for i in ins:
        m = re.match(r'dword ptr \[\w+\*4 \+ 0x(\w+)\]', i.op_str)
        if i.mnemonic == 'jmp' and m:
            t, o = int(m[1], 16), int(m[1], 16) - base
            entries = []
            while a <= struct.unpack('<I', img[o:o + 4])[0] < a + size and o + base != a:
                entries.append(struct.unpack('<I', img[o:o + 4])[0])
                o += 4
            targets.update(entries)
            tables.append('  table %x: %s' % (t, ' '.join('%d:%x' % e for e in enumerate(entries))))
    print('\n== %s %x (%d)' % (names[a], a, size), *tables, sep='\n' if tables else '')
    line = ''
    for i in ins:
        if i.address in targets:
            print('%x:' % i.address)
        if i.mnemonic in ('push', 'pop') and re.fullmatch(r'e\w\w', i.op_str):
            print(' %s %s' % (i.mnemonic, i.op_str), end='')
            line = 'p'
            continue
        print(('\n' if line else '') + ' %s %s' % (i.mnemonic, operand(i)))
        line = ''
    if line:
        print()
