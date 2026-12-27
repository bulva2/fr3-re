"""slotclimb.py: for a function with the right instructions and wrong stack slots (or frame size). Every variant goes through the real compiler (some 600 a second).
  python tools/climb/slotclimb.py <src> <addr> probe <choices.py>            each alternative alone; the useful ones keep every instruction and change the slots
  python tools/climb/slotclimb.py <src> <addr> <secs> <choices.py|-> [start] climbs choices, declaration order and scopes together; start: a file this tool wrote
choices.py sets `ch = [(old, [alternative, ...]), ...]` (`b` is the function's text; '' as old: the alternatives are whole functions). An alternative may declare new locals
in the middle of its block (`float x;` on a line of its own): declarations are taken out and put at the top of a block. Initialised declarations stay where they are.
Prints (score, wrong instructions, displaced slots, frame difference); 0 still has to pass match.py. Writes ref/climb/slot_<addr>.txt (state) and .c (text).
Env: W=<processes> (10), SEED=<n>, NOSCOPE=1 (order only). Solved wheeleff.c emit_wheel_smoke, Dec 27 2026: probe, climb with what it finds, probe again on the result."""
import sys, os, re, random, time, bisect, csv, difflib, collections, pathlib, multiprocessing as mp
ROOT = pathlib.Path(__file__).resolve().parents[2]; os.chdir(ROOT); sys.path.insert(0, str(ROOT / 'tools')); os.environ['NO_CSV'] = '1'
import match, pefile, capstone
SRC, A = (ROOT / sys.argv[1]).resolve(), int(sys.argv[2], 16)
SIZE = next(int(r['size']) for r in csv.DictReader(open('docs/functions.csv', encoding='utf-8')) if int(r['address'], 16) == A)
TEXT = SRC.read_bytes().decode('latin-1').replace('\r\n', '\n'); OLD = match.split_function(TEXT, A)[1]
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
def ins(b):
    sh, so = [], []
    for _, _, m, o in md.disasm_lite(bytes(b), A):
        x = re.search(r'\[ebp - (\w+)\]', o); s = re.sub(r'\[ebp - \w+\]', '[S]', o)
        if m == 'sub' and o.startswith('esp'): sh.append('sub esp'); so.append(('F', int(o.split(',')[1], 0))); continue
        s = re.sub(r' \+ 0x[0-9a-f]{5,}\]', ']', s)  # a table's address: 0 in our unlinked object
        s = '' if m[0] == 'j' or m == 'call' else re.sub(r'0x[0-9a-f]{5,}|(?<=\[)(0x\w+|\d)(?=\])', 'A', s)
        sh.append(m + ' ' + s); so.append(int(x[1], 0) if x else 0)
    return sh, so
OS, OO = ins(pefile.PE('ghidra/fr3.exe').get_memory_mapped_image()[A - 0x400000:A - 0x400000 + SIZE])
def lis(v):
    t = []
    for x in v: i = bisect.bisect_right(t, x); t[i:i + 1] = [x]
    return len(t)
def score(made):
    if not made: return 9999, 999, 99, 0, {}
    NS, NO = ins(made[0])
    while len(NS) > len(OS) and NS[-1].split()[0] in ('lea', 'mov', 'nop'): NS.pop(); NO.pop()
    pairs = collections.defaultdict(collections.Counter); bad = fr = 0; it = list(zip(OO, NO))
    if NS != OS:
        sm = difflib.SequenceMatcher(None, OS, NS, autojunk=False).get_matching_blocks(); bad = max(len(OS), len(NS)) - sum(b.size for b in sm); it = [(OO[b.a + k], NO[b.b + k]) for b in sm for k in range(b.size)]
    for o, n in it:
        if isinstance(o, tuple): fr = n[1] - o[1] if isinstance(n, tuple) else 0
        elif o and n and not isinstance(n, tuple): pairs[o][n] += 1
    M = {o: c.most_common(1)[0][0] for o, c in pairs.items()}; v = [M[o] for o in sorted(M)]; disp = len(v) - lis(v)
    return 20 * bad + 3 * disp + abs(fr) + 2 * sum(len(c) - 1 for c in pairs.values()) + any(M[o] != o for o in M), bad, disp, fr, {hex(o): hex(n) for o, n in sorted(M.items()) if o != n}
DECL = re.compile(r'^(\t+)((?:unsigned |struct |const |volatile )*\w+ \**)(\w+)((?:\[[^\]]*\])*);(\s*/\*.*\*/)?$')
def render(state):
    """the function's text: choices applied, then the plain declarations put back in the state's order and scopes"""
    pick, order, scope = state; t = OLD
    for (old, alts), k in zip(CH, pick):
        if k: t = alts[k - 1] if old == '' else t.replace(old, alts[k - 1])
    L = t.rstrip('\n').split('\n'); st, up, at, out, D = [], {}, {}, [], []
    for l in L:
        m = DECL.match(l); s = l.strip()
        if m and m[2].split()[0] not in ('return', 'goto', 'else') and st: D.append((m[3], m[2] + m[3] + m[4] + ';' + (m[5] or ''), st[-1])); continue
        if s == '{': k = len(up); up[k] = st[-1] if st else None; st.append(k); at[k] = len(out)
        elif s in ('}', '};') or s.startswith('} while'): st.pop()
        out.append(l)
    for k, i in at.items():  # behind the initialised declarations, no blank line left doubled
        while i + 1 < len(out) and re.match(r'\t+(?:\w+ )+\**\w+(\[\w*\])* = [^;]*;$', out[i + 1]): i += 1
        at[k] = i
    names = [d[0] for d in D]; rank = {n: i for i, n in enumerate(order)}; put = collections.defaultdict(list)
    for q, (n, d, home) in enumerate(D):
        if names.count(n) == 1:
            for _ in range(scope.get(n, 0)): home = up[home] if up[home] is not None else home
        put[home].append((rank.get(n, 1000 + q), q, d))
    for k in sorted(put, key=lambda k: -at[k]):
        i = at[k] + 1
        tb = re.match(r'\t*', out[at[k]])[0] + ('\t' if out[at[k]].strip() == '{' else '')
        new = [tb + d for _, _, d in sorted(put[k])]; out[i:i] = new + ([''] if i < len(out) and out[i].strip() else [])
    return re.sub(r'\n\n\n+', '\n\n', '\n'.join(out)) + '\n\n'
def names():
    t = '\n'.join([OLD] + [a for _, alts in CH for a in alts]); return list(dict.fromkeys(m[3] for l in t.split('\n') for m in [DECL.match(l)] if m and m[2].split()[0] not in ('return', 'goto', 'else')))
def run(P): return [score(m) for m in match.compile_variants(SRC, TEXT, A, [render(p) for p in P])]
def mutate(p, r):
    c, o, s = list(p[0]), list(p[1]), dict(p[2])
    for _ in range(r.choice((1, 1, 2, 2, 3, 4))):
        q = r.random()
        if q < .25 and c: k = r.randrange(len(c)); c[k] = r.randint(0, len(CH[k][1]))
        elif q < .45 and not os.environ.get('NOSCOPE'): s[r.choice(o)] = r.choice((0, 0, 1, 2, 3))
        elif q < .75: i, j = r.randrange(len(o)), r.randrange(len(o)); o[i], o[j] = o[j], o[i]
        else: o.insert(r.randrange(len(o)), o.pop(r.randrange(len(o))))
    return c, o, s
def climb(a):
    seed, secs, start = a; r = random.Random(seed); end = time.time() + secs; pool = {}; n = 0; P = [start] + [mutate(mutate(start, r), r) for _ in range(47)]
    while time.time() < end:
        for p, z in zip(P, run(P)): pool.setdefault(z[0], []).append((z, p)); n += 1
        ks = sorted(pool)[:4]; pool = {k: r.sample(pool[k], min(30, len(pool[k]))) for k in ks}
        if ks[0] == 0: break
        P = [mutate(r.choice(pool[r.choice(ks[:1] * 3 + ks)])[1], r) for _ in range(48)]
    return *pool[min(pool)][0], n
def load(f):
    g = {'b': OLD, 're': re}
    if f != '-': exec(open(f, encoding='utf-8').read(), g)
    ch = [(o, a) for o, a in g.get('ch', []) if o in OLD]
    for o, a in g.get('ch', []):
        if o not in OLD: print('not in the function:', repr(o[:70]))
    return ch
CH = load(sys.argv[4]) if len(sys.argv) > 4 else []
START = (tuple([0] * len(CH)), names(), {})
if len(sys.argv) > 5: START = eval(open(sys.argv[5]).read()); START = (tuple(START[0]) + (0,) * (len(CH) - len(START[0])), START[1] + [n for n in names() if n not in START[1]], START[2])
if __name__ == '__main__':
    out = ROOT / 'ref' / 'climb'; out.mkdir(parents=True, exist_ok=True); W = int(os.environ.get('W', 10))
    if sys.argv[3] == 'probe':
        P = [START] + [(START[0][:i] + (k + 1,) + START[0][i + 1:], *START[1:]) for i, (_, a) in enumerate(CH) for k in range(len(a))]
        lab = ['as is'] + [x.strip().replace('\t', '').replace('\n', ' ')[:100] for _, a in CH for x in a]; J = [P[i:i + 24] for i in range(0, len(P), 24)]
        with mp.Pool(W) as pool: R = [z for x in pool.map(run, J) for z in x]
        same = R[0][1:]
        for z, l in zip(R, lab): print('   ' if z[1] else ' = ' if z[1:] == same else '***', z[:4], l, z[4] if not z[1] and z[1:] != same else '')
    else:
        with mp.Pool(W) as pool: R = pool.map(climb, [(int(os.environ.get('SEED', 1)) * 100 + i, float(sys.argv[3]), START) for i in range(W)])
        R.sort(key=lambda x: x[0][0]); print(sum(x[2] for x in R), 'variants')
        for z, p, n in R: print(z[:4], [CH[i][1][k - 1].strip().replace('\t', '')[:40] for i, k in enumerate(p[0]) if k], z[4])
        (out / ('slot_%x.txt' % A)).write_text(repr(R[0][1])); (out / ('slot_%x.c' % A)).write_text(render(R[0][1]))
