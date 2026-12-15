"""Stack-slot view of source variants for one function: instructions are paired by shape (stack offsets and addresses
masked), then each original EBP offset is mapped to ours. Prints, per variant, how many instructions differ in shape
and how many stack slots land elsewhere; MAP=1 also prints the offset map. Use it for "only stack slots differ"
cases, where byte scores are useless (a wrong slot can change displacement sizes and shift everything after it).
Usage: python tools/slotscore.py <src/file.c> <hex address> "<snippet>" "<alternative>" ...   (`@file` reads a snippet)"""
import sys, pathlib, re, os, csv, difflib, collections
sys.path.insert(0, 'tools')
import match, pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
src = pathlib.Path(sys.argv[1]).resolve(); addr = int(sys.argv[2], 16)
arg = lambda a: pathlib.Path(a[1:]).read_text() if a.startswith('@') else a.replace('\\n', '\n')
old, alts = arg(sys.argv[3]), [arg(a) for a in sys.argv[4:]]
text = src.read_bytes().decode('latin-1').replace('\r\n', '\n'); assert old in text
img = pefile.PE('ghidra/fr3.exe').get_memory_mapped_image()
size = next(int(r['size']) for r in csv.DictReader(open('docs/functions.csv')) if int(r['address'], 16) == addr)
md = Cs(CS_ARCH_X86, CS_MODE_32)
EBP = re.compile(r'ebp (?:\+ \w+\*\d )?([-+]) (0x[0-9a-f]+)')
def ins(b):
    out = []
    for i in md.disasm(b, addr):
        s = i.mnemonic + ' ' + i.op_str
        offs = [int(m[1], 16) * (1 if m[0] == '+' else -1) for m in EBP.findall(s)]
        shape = re.sub(r'0x[0-9a-f]{4,}', 'A', EBP.sub('ebp+X', s))
        if i.mnemonic in ('jmp',) or i.mnemonic.startswith('j') or i.mnemonic == 'call': shape = i.mnemonic
        out.append((shape, offs))
    return out
O = ins(img[addr - 0x400000:addr - 0x400000 + size])
variants = [(alt, text.replace(old, alt)) for alt in [old] + alts]
for (alt, t), obj in zip(variants, match.parallel(lambda v: match.compile_text(src, v[1]), variants)):
    if obj is None:
        print(f'does not compile         | {alt[:70]!r}')
        continue
    first = int(match.MARK.search(t).group(1), 16)
    code, _ = match.text_segment(obj)
    # our function may be a different length: take until the next marker or + size*1.2
    N = ins(code[addr - first:addr - first + size + 64])[:len(O) + 40]
    sm = difflib.SequenceMatcher(None, [x[0] for x in O], [x[0] for x in N], autojunk=False)
    shape_bad = len(O) - sum(b.size for b in sm.get_matching_blocks())
    M = collections.defaultdict(collections.Counter)
    for b in sm.get_matching_blocks():
        for k in range(b.size):
            for o, n in zip(O[b.a + k][1], N[b.b + k][1]): M[o][n] += 1
    wrong = sum(1 for o in M if M[o].most_common(1)[0][0] != o)
    print(f'shape {shape_bad:4} wrongslots {wrong:3}/{len(M):3} | {alt[:70]!r}', flush=True)
    if os.environ.get('MAP'):
        for o in sorted(M): print(f'   {o:5} -> {M[o].most_common(1)[0][0]:5}')
