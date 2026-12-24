"""var.py: score variants of a function of FR3SRC: differing instructions, relocated addends included (as consistent offsets)."""
import sys, re, csv, difflib, collections, itertools, concurrent.futures, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / 'tools'))
import match, capstone, pefile
SRC = match.ROOT / __import__('os').environ.get('FR3SRC', 'src/fr3/source/model/model.c')
pe = pefile.PE(str(match.ROOT / 'ghidra' / 'fr3.exe'), fast_load=True); pe.parse_data_directories([pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_BASERELOC']])
img, base = pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
based = {base + e.rva + k for b in pe.DIRECTORY_ENTRY_BASERELOC for e in b.entries if e.type == 3 for k in range(4)}
size = {int(r['address'], 16): int(r['size']) for r in csv.DictReader(open(match.ROOT / 'docs' / 'functions.csv', encoding='utf-8'))}
text = SRC.read_bytes().decode('latin-1').replace('\r\n', '\n')
# STRUCT=1: the globals at 0x8f2570-0x8f2610 as one struct
STRUCT_MEMBERS = [('int ', 'driver_player_index', ''), ('int ', 'car_player_index', ''), ('ENTITY *', 'car_en', ''), ('DATABASE_BODY *', 'body_data', ''), ('DATABASE_SETUP *', 'setup_data', ''), ('void *', 'sound_data', ''), ('DATABASE_BRAKE *', 'brake_data', ''), ('DATABASE_CONTROL *', 'control_data', ''),
    ('DATABASE_ENGINE *', 'engine_data', ''), ('DATABASE_GEARBOX *', 'gearbox_data', ''), ('int ', 'unknown_28', ''), ('DATABASE_TYRE *', 'tyre_data', '[3]'), ('int ', 'unknown_38', ''), ('float ', 'car_speed', ''), ('VECTOR ', 'car_position', ''), ('VECTOR ', 'car_velocity', ''), ('VIEWPOINT ', 'car_attitude', '')]
def to_struct(t):
    a = t.index('int driver_player_index;'); b = t.index('float super_start_camera_time[2];'); t = t[:a] + 'struct\n{\n' + ''.join('\t%s%s%s;\n' % m for m in STRUCT_MEMBERS) + '} current_model;\n' + t[b:]
    k = t.index('// FUNCTION:'); out = [t[:k]]
    for f in re.split(r'(?m)(?=^// FUNCTION:)', t[k:]):
        for _, n, _ in STRUCT_MEMBERS:
            if not re.search(r'(?m)^\t+(?:\w+ )+\**%s(?: = [^;]*)?;$' % n, f) and not re.search(r'[(,] ?(?:\w+ )+\**%s[,)]' % n, f.split('{')[0]): f = re.sub(r'(?<![.>\w])%s\b' % n, 'current_model.' + n, f)
        out.append(f)
    return ''.join(out)
if __import__('os').environ.get('STRUCT') == '1': text = to_struct(text)
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.detail = True
def body(a):
    i = text.index('// FUNCTION: 0x%06x\n' % a); i = text.index('\n', i) + 1; j = text.find('\n// FUNCTION:', i); return text[i:j if j > 0 else len(text)].strip('\n') + '\n'
def ins(d, a, rel):
    o = []
    for i in md.disasm(bytes(d), a):
        if i.group(1) or i.group(2): o.append((i.mnemonic, None)); continue
        r = [k for k in range(i.size) if rel(i.address + k)]
        o.append((tuple(None if k in r else i.bytes[k] for k in range(i.size)), int.from_bytes(i.bytes[r[0]:r[0] + 4], 'little') if r else None))
    return o
def score(a, m, full=False):
    if not m: return (9999, 0)
    O = ins(img[a - base:a - base + size[a]], a, based.__contains__); N = ins(m[0], 0, m[1].__contains__)
    while len(N) > len(O) and N[-1][0][0] in (0x8b, 0x8d, 0x90): N.pop()
    s = difflib.SequenceMatcher(None, [x[0] for x in O], [x[0] for x in N], autojunk=False); d = 0; off = collections.Counter()
    for op, i, j, k, l in s.get_opcodes():
        if op != 'equal': d += max(j - i, l - k)
        else:
            for n in range(j - i):
                if O[i + n][1] is not None: off[(O[i + n][1] - N[k + n][1]) & 0xffffffff] += 1
    return d, sum(c for v, c in off.items() if c < 3 and len(off) > 1)
def run(a):
    addr, vs = a; return [(score(addr, m), v[0]) for v, m in zip(vs, match.compile_variants(SRC, text, addr, [v[1] for v in vs]))]
def best(addr, V, n=6, w=8):
    seen = {}; [seen.setdefault(t, k) for k, t in V]; V = [(k, t) for t, k in seen.items()]; B = [V[i:i + 60] for i in range(0, len(V), 60)]
    with concurrent.futures.ProcessPoolExecutor(w) as ex: R = sorted((x for r in ex.map(run, [(addr, b) for b in B]) for x in r), key=lambda x: x[0])
    print(hex(addr), len(V), 'variants'); [print('  ', s, str(k)[:300]) for s, k in R[:n]]; return R, dict((str(k), t) for k, t in V)

