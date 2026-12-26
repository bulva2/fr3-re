"""perm.py <addr>...: climbs over the order of the named locals with the compiler's own sort passes (sim.py), no compiling.
prints the declaration order (oldest first) for the best result and the wrong slots left"""
from sim import *
import time, bisect, functools
def lis(q):
    t = []
    for v in q:
        i = bisect.bisect_left(t, v)
        if i == len(t): t.append(v)
        else: t[i] = v
    return len(t)
def ssort(keys):
    A = list(range(len(keys))); n = len(A); gap, adj = n, 1; V = keys[:]
    while gap != 1 or adj:
        adj = 1 - adj; gap = gap // 2 + adj; sw = True
        while sw:
            sw = False
            for i in range(n - gap):
                if V[i + gap] < V[i]: V[i], V[i + gap] = V[i + gap], V[i]; A[i], A[i + gap] = A[i + gap], A[i]; sw = True
        if gap == 1: break
    return A
@functools.lru_cache(None)
def target(a): return cgtrace.Target(SRC, a)
class Model:
    def __init__(s, a, t, L=None):
        s.code, s.rel, P, f = L or logs(a, [t])[0]; T = target(a); w = T.slots(s.code, s.rel); top = cgtrace.frame(f, w, s.code); s.diff = T.difference(s.code, s.rel)
        s.names = {}; s.start = [e[0] for e in P[0][0]]; s.K = []; s.add = []; prev = None; rank = {}
        for L, O in P:
            ks = {e[0]: K(e) for e in L}; r = {k: n for n, k in enumerate(sorted(set(ks.values())))}; s.K.append({x: r[k] for x, k in ks.items()})
            s.add.append(([] if prev is None else [e[0] for e in L if e[0] not in prev], set() if prev is None else prev - set(ks))); prev = set(O)
        s.tail = ([t.address for t in f.unsorted if t.address not in prev], None); s.size = {t.address: t.size for t in f.unsorted}
        for e in P[0][0]:
            if e[4] and e[4] != 'const': s.names.setdefault(e[4], []).append(e[0])
        s.G = {}
        for t in f.after:
            if t.address in s.size and t.location != cgtrace.NO_LOCATION and t.location < 0:
                at = t.location + top; th = [w[m] - (m - at) for m in w if at <= m < at + max(4, t.size)]; s.G.setdefault(at, [None, []]); s.G[at][1].append(t.address)
                if th: s.G[at][0] = max(th)
        s.all = sorted(s.G, reverse=True); big = {at: max(s.size[x] for x in v[1]) for at, v in s.G.items()}; s.cls = {}
        for at in s.all: s.cls.setdefault(big[at], []).append(at)
        s.big = big; s.of = {t.address: t.name or 't%d' % t.id for t in f.after}
        # a double (or struct) is also listed as its parts: which entries decide the slot? the rule that predicts the compiler's own order is right
        s.rule = 'all'; s.good = s.consistent()
        if s.good:
            keep = {g: list(v[1]) for g, v in s.G.items()}
            for g, v in s.G.items(): v[1] = [x for x in v[1] if s.size[x] == big[g]]
            z = s.consistent()
            if z < s.good: s.rule, s.good = 'whole', z
            else:
                for g, v in s.G.items(): v[1] = keep[g]
    def consistent(s):
        """slots the model puts elsewhere than the compiler did (0: the model is right)"""
        n = {}; bad = 0
        for g in s.order(s.start): k = s.big[g]; i = n.get(k, 0); n[k] = i + 1; bad += s.cls[k][i] != g
        return bad
    def run(s, start):
        O = start
        for ks, (add, gone) in zip(s.K, s.add):
            I = add + [x for x in O if x not in gone]; A = ssort([ks[x] for x in I]); O = [I[n] for n in A]
        I = s.tail[0] + [x for x in O if x in s.size]; A = ssort([s.size[x] for x in I]); return {I[n]: k for k, n in enumerate(A)}
    def order(s, start):
        at = s.run(start); return sorted(s.G, key=lambda g: min(at[x] for x in s.G[g][1]))
    def wrong(s, start):
        n = {}; bad = 0; q = []
        for g in s.order(start):
            k = s.big[g]; i = n.get(k, 0); n[k] = i + 1; w = s.G[g][0]
            if w is not None: bad += w != s.cls[k][i]; q.append(-w)
        return (len(q) - lis(q)) * 3 + bad
def climb(s, free, secs, seed, start=None):
    import random
    rnd = random.Random(seed); pos = [n for n, x in enumerate(s.start) if x in free]; end = time.time() + secs; best = None; n = 0
    def put(p):
        l = s.start[:]
        for q, x in zip(pos, p): l[q] = x
        return l
    base = [s.start[q] for q in pos]
    while time.time() < end:
        p = base[:]
        if n: rnd.shuffle(p)
        v = s.wrong(put(p)); n += 1; stale = 0
        while stale < 250 and time.time() < end:
            q = p[:]
            for _ in range(rnd.choice((1, 1, 2, 3))):
                i, j = rnd.randrange(len(q)), rnd.randrange(len(q))
                if rnd.random() < .5: q[i], q[j] = q[j], q[i]
                else: q.insert(j, q.pop(i))
            z = s.wrong(put(q)); n += 1
            if z <= v: stale = 0 if z < v else stale + 1; p, v = q, z
            else: stale += 1
            if v == 0: break
        if best is None or v < best[0]: best = (v, p[:])
        if v == 0: break
    return best[0], n, [s.of.get(x) or next(k for k, X in s.names.items() if x in X) for x in reversed(best[1])], best[1]
PARAM = lambda a: set(re.findall(r'(\w+)(?:,|$)', re.search(r'\((.*)\)', body(a).split('{')[0], re.S)[1]))
def free(s, a, t):
    pr = PARAM(a); L = [x for k, X in s.names.items() if k not in pr for x in X[-1:]]; return set(L)
def job(j):
    a, secs, seed = j; t = body(a); s = Model(a, t); F = free(s, a, t); return a, s.diff, s.wrong(s.start), len(F), climb(s, F, secs, seed)
if __name__ == '__main__':
    import concurrent.futures
    A = [int(x, 16) for x in sys.argv[2:]]; secs = float(sys.argv[1])
    with concurrent.futures.ProcessPoolExecutor(12) as ex: R = list(ex.map(job, [(a, secs, k) for k in range(max(1, 12 // len(A))) for a in A]))
    for a in A:
        r = sorted([x for x in R if x[0] == a], key=lambda x: x[4][0]); print('%x: diff %d, model score now %d, %d locals; best %s after %d orders each\n   %s' % (a, r[0][1], r[0][2], r[0][3], [x[4][0] for x in r], r[0][4][1], ' '.join(r[0][4][2])))



