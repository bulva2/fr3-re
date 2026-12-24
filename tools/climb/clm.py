"""clm.py: climb over declaration order, scope, split initialisers and spellings together.
from clm import *; run(addr, choices=[(old, [new, ...])], extra={'name': 'float '}, secs=40, workers=5, src=body)
choices: every old text must occur in the body; extra: locals the new texts use (declared only when used).
Score: 200 * (differing instructions, slots masked) + 3 * (slots out of order) + wrong slots + a little per instruction."""
import sys, re, random, time, os, bisect, pathlib, capstone, difflib, collections
from sh import *
DECL = re.compile(r'^(\t+)((?:unsigned |signed |struct |const |volatile )*[A-Za-z_]\w*(?: \*+| ))(\w+)((?:\[[^\]]*\])*)( = .*)?;$')
HERE = match.ROOT / 'ref' / 'climb'; HERE.mkdir(parents=True, exist_ok=True)  # results, not in git
def small(a):
    i = text.index('// FUNCTION:'); return text[:i] + '// FUNCTION: 0x%06x\n' % a + body(a)
def parse(b, ch):
    """-> template lines with \x01c\x02 (choice) and \x03k\x04 (block k) markers, blocks' parents, declarations [name, type, dims, init, home]"""
    alts = []
    for o, c in ch:
        assert b.count(o) >= 1, 'not found: ' + o[:100]
        nl = o.endswith('\n'); b = b.replace(o, '\x01%d\x02' % len(alts) + ('\n' if nl else '')); alts.append([x[:-1] if nl and x.endswith('\n') else x for x in [o] + c])
    L = b.split('\n'); out = []; st = []; par = []; D = []; i = 0
    while i < len(L):
        s = L[i].strip(); out.append(L[i]); i += 1
        if s == '{':
            k = len(par); par.append(st[-1] if st else None); st.append(k); ind = len(L[i - 1]) - len(L[i - 1].lstrip('\t')) + 1
            while i < len(L):
                m = DECL.match(L[i])
                if m and not L[i].strip().startswith(('return', 'goto', 'typedef')): D.append([m[3], m[2], m[4], m[5], k]); i += 1
                elif not L[i].strip() and D and D[-1][4] == k: i += 1; break
                else: break
            out.append('\x03%d,%d\x04' % (k, ind))
        elif s == '}' or s == '};': st.pop()
    return out, par, D, alts
class Search:
    def __init__(s, a, b, ch, extra):
        s.a = a; s.T, s.par, s.D, s.alts = parse(b, ch)
        for n, t in extra.items():
            dm = ''
            if '[' in t: t, dm = t[:t.index('[')], t[t.index('['):]
            s.D.append([n, t, dm, None, 0])
        s.anc = []
        for d in s.D:
            k = d[4]; A = [k]
            while s.par[k] is not None: k = s.par[k]; A.append(k)
            s.anc.append(A)
        s.extra = set(range(len(s.D) - len(extra), len(s.D))); names = [d[0] for d in s.D if d[3]]
        s.dep = [bool(d[3]) and any(re.search(r'\b%s\b' % n, d[3]) for n in names if n != d[0]) for d in s.D]
    def base(s): return dict(pick=[0] * len(s.alts), order=list(range(len(s.D))), scope=[d[4] for d in s.D], split=[False] * len(s.D))
    def render(s, x):
        t = '\n'.join(s.T)
        for c in range(len(s.alts) - 1, -1, -1): t = t.replace('\x01%d\x02' % c, s.alts[c][x['pick'][c]])
        bl = {}; asg = {}; have = set()
        for i in x['order']:
            n, ty, dm, ini, home = s.D[i]; k = x['scope'][i]
            sp = ini and (x['split'][i] or k != home or s.dep[i])
            if i in s.extra and not re.search(r'(?<![.>\w])%s\b' % n, t): continue
            if not ini and i not in s.extra and not re.search(r'\b%s\b' % n, t): continue
            if (k, n) not in have:
                have.add((k, n)); bl.setdefault(k, []).append('%s%s%s%s;' % (ty, n, dm, '' if sp or not ini else ini))
            elif ini and not sp: sp = True
            if sp: asg.setdefault(home, []).append((i, '%s%s;' % (n, ini)))
        def f(m):
            k = int(m[1]); q = '\t' * int(m[2]); A = [q + y for y in bl.get(k, [])]; B = [q + y for _, y in sorted(asg.get(k, []))]
            r = A + ([''] if A else []) + B
            return '\n'.join(r) if r else '\x05'
        z = re.sub('\x05\n', '', re.sub('\x03(\\d+),(\\d+)\x04', f, t)).replace('\x05', '')
        for c in range(len(s.alts) - 1, -1, -1): z = z.replace('\x01%d\x02' % c, s.alts[c][x['pick'][c]])
        return z
    def step(s, x, rnd, scopes=True):
        x = dict(pick=x['pick'][:], order=x['order'][:], scope=x['scope'][:], split=x['split'][:]); n = len(s.D)
        for _ in range(rnd.choice((1, 1, 1, 2, 2, 3, 5))):
            r = rnd.random()
            if s.alts and r < .35: c = rnd.randrange(len(s.alts)); x['pick'][c] = rnd.randrange(len(s.alts[c]))
            elif r < .75 and n > 1:
                i, j = rnd.sample(range(n), 2); o = x['order']
                if rnd.random() < .5: o[i], o[j] = o[j], o[i]
                else: o.insert(j, o.pop(i))
            elif scopes and r < .93: i = rnd.randrange(n); x['scope'][i] = rnd.choice(s.anc[i])
            else:
                I = [i for i in range(n) if s.D[i][3]]
                if I: i = rnd.choice(I); x['split'][i] = not x['split'][i]
        return x
    def shuffle(s, rnd):
        x = s.base(); rnd.shuffle(x['order'])
        for c in range(len(s.alts)): x['pick'][c] = rnd.randrange(len(s.alts[c]))
        p = rnd.choice((0, .1, .3, .6))
        for i in range(len(s.D)):
            if rnd.random() < p: x['scope'][i] = rnd.choice(s.anc[i])
            if s.D[i][3] and rnd.random() < .3: x['split'][i] = True
        return x
def lis(q):
    t = []
    for v in q:
        i = bisect.bisect_left(t, v)
        if i == len(t): t.append(v)
        else: t[i] = v
    return len(t)
_L = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); _O = {}; _C = {}
def ftx(d, a, rel):
    """tx() of sh.py without capstone's details; decoded instructions without relocations are cached by their bytes"""
    d = bytes(d); o = []; p = 0; n = len(d)
    for ad, sz, mn, op in _L.disasm_lite(d, a):
        p = ad - a; r = False
        if mn[0] == 'j' or mn in ('call', 'ret') or mn.startswith('loop'): o.append((mn, None)); continue
        if sz >= 5:
            r = any(rel(ad + k) for k in range(1, sz))
        t = mn + ' ' + op; m = SL.search(t)
        if r: t = mn + ' ' + bytes(0 if rel(ad + k) else d[p + k] for k in range(sz)).hex()
        o.append((SL.sub('S', t), int(m[1], 0) if m else None))
    return o
def score(a, m):
    if not m: return 999999
    if a not in _O: _O[a] = ftx(img[a - base:a - base + size[a]], a, based.__contains__)
    O = _O[a]; N = ftx(m[0], 0, m[1].__contains__)[:len(O)]; n = min(len(O), len(N)); x = [o[0] for o in O]; y = [o[0] for o in N]; mp = collections.defaultdict(collections.Counter); w = d = 0
    h = 0
    while h < n and x[h] == y[h]: h += 1
    t = 0
    while t < n - h and x[-1 - t] == y[-1 - t]: t += 1
    P = [(0, 0, h), (len(x) - t, len(y) - t, t)]
    if h + t < max(len(x), len(y)):
        q = difflib.SequenceMatcher(None, x[h:len(x) - t], y[h:len(y) - t], autojunk=False)
        for op, i1, i2, k1, k2 in q.get_opcodes():
            if op == 'equal': P.append((h + i1, h + k1, i2 - i1))
            else: d += max(i2 - i1, k2 - k1)
    for i, k, c in P:
        for z in range(c):
            u, v = O[i + z][1], N[k + z][1]
            if u is not None:
                mp[u][v] += 1; w += u != v
    M = {o: c.most_common(1)[0][0] for o, c in mp.items()}; q = [M[o] or 0 for o in sorted(M)]
    return 200 * d + 3 * (len(q) - lis(q)) + sum(o != v for o, v in M.items()) + min(w, 900) / 1000
def work(j):
    a, b, ch, extra, secs, seed, flag, masked = j; S = Search(a, b, ch, extra); TX = small(a); rnd = random.Random(seed); end = time.time() + secs
    seen = {}; n = bad = 0; best = (999999, b); pool = []; stale = 0; fresh = True
    while time.time() < end and not os.path.exists(flag):
        V = {}
        for _ in range(2500):
            if len(V) >= (130 if fresh else 220): break
            if fresh: x = S.base() if not V and not seen and seed == 0 else S.shuffle(rnd)
            else: x = S.step(rnd.choice(pool)[1], rnd)
            t = S.render(x)
            if t not in seen and t not in V: V[t] = x
        if not V: fresh = True; stale = 0; pool = []; continue
        K = list(V)
        try: M = match.compile_variants(SRC, TX, a, K)
        except Exception: M = [None] * len(K)
        old = pool[0][0] if pool else 9e9
        for t, m in zip(K, M):
            v = score(a, m); bad += v > 999990; n += 1; seen[t] = v; pool.append((v, V[t]))
            if v < best[0]: best = (v, t)
        pool.sort(key=lambda y: y[0]); pool = pool[:14]; fresh = False
        stale = 0 if pool[0][0] < old else stale + 1
        if best[0] == 0 or (masked and best[0] < 200): open(flag, 'w').close(); break
        if stale > 12: fresh = True; stale = 0; pool = []
    return best[0], n, bad, best[1]
def usable(a, b, ch, extra):
    S = Search(a, b, ch, extra); out = []; jobs = []
    for c, (o, A) in enumerate(ch):
        for k in range(len(A)):
            x = S.base(); x['pick'][c] = k + 1; jobs.append((c, k, S.render(x)))
    def one(j):
        try: return bool(match.compile_variants(SRC, small(a), a, [j[2]])[0])
        except Exception: return False
    with concurrent.futures.ThreadPoolExecutor(8) as ex: ok = list(ex.map(one, jobs))
    bad = {(c, k) for (c, k, _), v in zip(jobs, ok) if not v}
    for c, k in sorted(bad): print('does not compile:', ch[c][1][k][:110].strip().replace(chr(10), ' '))
    return [(o, [x for k, x in enumerate(A) if (c, k) not in bad]) for c, (o, A) in enumerate(ch)]
def run(a, choices=(), extra=None, secs=40, workers=5, src=None, top=2, masked=False, save=True):
    workers = int(os.environ.get('W', workers)); main = sys.modules['__main__']
    if hasattr(main, '__file__'): del main.__file__
    b = src or body(a); flag = str(HERE / ('_stop_%x_%d' % (a, os.getpid()))); extra = extra or {}
    if os.path.exists(flag): os.remove(flag)
    choices = usable(a, b, list(choices), extra)
    J = [(a, b, list(choices), extra, secs, s, flag, masked) for s in range(workers)]
    with concurrent.futures.ProcessPoolExecutor(workers) as ex: R = sorted(ex.map(work, J), key=lambda r: r[0])
    if os.path.exists(flag): os.remove(flag)
    print('%x: %d variants, %d not compiled; seeds: %s' % (a, sum(r[1] for r in R), sum(r[2] for r in R), ' '.join('%.3f' % r[0] for r in R[:8])), flush=True)
    if save: (HERE / ('best_%x.c' % a)).write_text('// %x\n%s\n' % (a, R[0][3].strip('\n')))
    return R

