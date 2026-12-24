from wi import *
"""cat.py: greedy search over rank classes: which variables must rank elsewhere (more/fewer references, one block or several) for the original's slots"""
def load(a, t):
    s = Fit(a, t); m = logs(a, [s.text])[0]; s.load(a, m); return s, m
def forced(s, ch):
    s = copy.copy(s); s.K = [dict(k) for k in s.K]; s.fixed = set(ch)
    for x, v in ch.items():
        for k in s.K:
            if x in k: k[x] = v
    return s
def cj(j):
    a, t, chs, secs = j; s, m = load(a, t); U = {u.address: n for n, u in enumerate(m[3].unsorted)}; A = {n: x for x, n in U.items()}; R = []
    for ch in chs: R.append((forced(s, {A[n]: v for n, v in ch}).climb(secs, 1)[0], ch))
    return R
def cat(a, secs, w, rounds=2, keep=6):
    t = base_text(a); s, m = load(a, t); N = lines(a, s.text); U = {u.address: n for n, u in enumerate(m[3].unsorted)}; us = {u.address: u.usage for u in m[3].unsorted}
    loc = [U[x] for g in s.G.values() for x in g[1] if x in U]; back = {n: x for x, n in U.items()}; ks = s.K[-1]; top = max(ks.values()); one = min([ks[x] for x in ks if us.get(x) == 149 and ks[x] > 12] or [top * .5])
    vals = [3.5, 5.5, 8.5, 11.5, one + 1.5, (one + top) / 2, top + 1]; base = s.climb(secs * 4, 1)[0]; front = [()]; out = ['%x: base %s' % (a, base)]
    for r in range(rounds):
        J = sorted({tuple(sorted(f + ((n, v),))) for f in front for n in loc for v in vals if n not in dict(f)}); random.Random(1).shuffle(J); k = max(1, len(J) // (w * 4) + 1)
        with concurrent.futures.ProcessPoolExecutor(w) as ex: R = [x for y in ex.map(cj, [(a, t, J[i:i + k], secs) for i in range(0, len(J), k)]) for x in y]
        R.sort(key=lambda x: x[0]); front = [x[1] for x in R[:keep]]
        for v, ch in R[:8]: out.append('  %d  %s' % (v, '; '.join('%s (%s, now %s use %s) -> %.4g' % (N[n][0], N[n][1][0][:38], '%g' % ks.get(back[n], -1), us[back[n]], z) for n, z in ch)))
        if R[0][0] == 0: break
    print('\n'.join(out), flush=True)
