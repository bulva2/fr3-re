"""noop.py: adds statements without effect (x *= 1.0f; x of no further use) one after the other: more references for x, no code. Beam search, each fitted offline, the best compiled"""
from ins import *
def adds(t):
    L, S = spots(t); F = list(dict.fromkeys(m[1] for l in L for m in [re.match(r'\t+float (\w+)(?: = [^;]*)?;', l)] if m)); I = list(dict.fromkeys(m[1] for l in L for m in [re.match(r'\t+int (\w+)(?: = [^;]*)?;', l)] if m)); T = {}
    S = S + [k + 1 for k in S if k + 1 not in S and L[k].endswith(';') and k + 1 < len(L) and L[k + 1].strip() == '}']
    for k in S:
        q = re.match(r'\t*', L[k - 1 if L[k].strip() == '}' else k])[0]
        for v in F + I:
            if not any(re.match(r'\t+(?:float |int )?%s [-+*/]?= ' % v, l) for l in L[:k]) or not any(re.search(r'\b%s\b' % v, l) for l in L[max(0, k - 14):k]): continue
            T['%s @ %s' % (v, L[k - 1].strip()[:44])] = '\n'.join(L[:k] + [q + ('%s *= 1.0f;' if v in F else '%s += 0;') % v] + L[k:])
    return T
def nj(j): 
    a, P, secs = j; M = match.compile_variants(SRC, small(a), a, [t for _, t in P]); Z = [(k, t) for (k, t), m in zip(P, M) if m and score(a, m) < 200]; return [r for r in fj((a, Z, secs, 0))] if Z else []
def noop(a, secs=60, w=11, keep=6, depth=5):
    t = read(HERE / ('top_%x.c' % a)) if (HERE / ('top_%x.c' % a)).exists() else body(a); end = time.time() + secs; beam = [(None, t, '')]; seen = set(); main = sys.modules['__main__']
    if hasattr(main, '__file__'): del main.__file__
    allr = []
    with concurrent.futures.ProcessPoolExecutor(w) as ex:
        for d in range(depth):
            P = []
            for v, b, n in beam:
                for k, u in adds(b).items():
                    if u not in seen: seen.add(u); P.append((n + ' + ' + k, u))
            random.Random(d).shuffle(P); P = P[:1500]; R = []
            if not P: break
            for r in ex.map(nj, [(a, P[i:i + 12], .1) for i in range(0, len(P), 12)]): R += r
            R = sorted([r for r in R if r[1] < 900], key=lambda r: r[1]); allr += R; allr.sort(key=lambda r: r[1])
            if not R: break
            print('%x depth %d: %d tried, best %s  %s' % (a, d + 1, len(P), [r[1] for r in R[:5]], R[0][2][-130:]), flush=True); beam = [(r[1], r[3], r[2]) for r in R[:keep]]
            if R[0][1] == 0 or time.time() > end: break
    return [r[3] for r in allr[:8]] or [t]
def read(p): return p.read_text().split('\n', 1)[1].strip('\n') + '\n'
