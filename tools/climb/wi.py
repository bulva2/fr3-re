"""wi.py: what single change in uses or temps lets some order and scopes give the original's slots (fit.Fit); temps are shown with their source lines"""
from af import *
def lines(a, t):
    d = SRC.parent; p = d / ('_wi%d.c' % os.getpid()); i = text.index('// FUNCTION:'); full = text[:i] + '// FUNCTION: 0x%x\n' % a + t
    p.write_bytes(full.replace('\n', '\r\n').encode('latin-1'))
    try: T = cgtrace.Target(p, a); f = T.trace()
    finally: p.unlink()
    L = full.split('\n'); by = {}
    for ps in f.passes:
        for c in ps: by.setdefault(c.temp, (c.first, c.last))
    return [(u.name or 't', tuple(L[n - 1].strip()[:70] if 0 < n <= len(L) else '' for n in by.get(u.id, (0, 0)))) for u in f.unsorted]
def ideas(s):
    out = [('as is', None)]; vals = sorted(set(s.K[0].values())); loc = {x for g in s.G.values() for x in g[1]}
    for x in s.start:
        if x in s.size and x in loc:
            for d in (-2, -1, -.5, .5, 1, 2): out.append(((x, '%+g' % d), ('k', x, d)))
        elif x in s.size: out.append(((x, 'removed'), ('r', x)))
    n = len(s.fix)
    for v in vals:
        for p in (0, n // 4, n // 2, 3 * n // 4, s.at[0]): out.append((('new', 'rank %g of %g at %d/%d' % (v, vals[-1], p, n)), ('a', v, p)))
    return out
def apply(s, m):
    s = copy.copy(s); s.K = [dict(k) for k in s.K]; s.size = dict(s.size); s.fix = s.fix[:]; s.at = dict(s.at)
    if m is None: return s
    if m[0] == 'k':
        for k in s.K:
            if m[1] in k: k[m[1]] += m[2]
    if m[0] == 'a':
        s.fix.insert(m[2], -1); s.size[-1] = 4; s.at = {b: c + (c > m[2] or b == 0 and c == m[2]) for b, c in s.at.items()}
        for k in s.K: k[-1] = m[1]
    if m[0] == 'r' and m[1] in s.fix:
        i = s.fix.index(m[1]); s.fix.remove(m[1]); s.at = {b: c - (c > i) for b, c in s.at.items()}
        for k in s.K: k.pop(m[1], None)
        s.add = [([x for x in A if x != m[1]], G) for A, G in s.add]
    return s
def wj(j):
    a, t, k, n, secs = j; s = Fit(a, t); s.load(a, logs(a, [s.text])[0]); R = []; pos = {}
    for i, ((x, w), m) in enumerate(ideas(s) if 1 else []) if False else enumerate([(q if isinstance(q[0], tuple) else (('', q[0]), q[1])) for q in ideas(s)]):
        if i % n != k: continue
        v, c, st = apply(s, m).climb(secs, i); R.append((v, x, w))
    return R, {x: n for n, x in enumerate([t.address for t in []])}, s.text
def wi(a, secs=.4, w=12, top=14):
    t = base_text(a); s = Fit(a, t); m = logs(a, [s.text])[0]; s.load(a, m); names = lines(a, s.text); at = {u.address: n for n, u in enumerate(m[3].unsorted)}
    with concurrent.futures.ProcessPoolExecutor(w) as ex: R = [r for x in ex.map(wj, [(a, t, k, w, secs) for k in range(w)]) for r in x[0]]
    R.sort(key=lambda r: r[0]); print('%x: %d ideas, as is %s' % (a, len(R), [r[0] for r in R if r[2] == 'as is']))
    for v, x, wh in R[:top]:
        n = names[at[x]] if x in at else ('', ('', '')); print('  %d  %s %s  [%s | %s]' % (v, n[0], wh, n[1][0], n[1][1] if n[1][1] != n[1][0] else '"'))
