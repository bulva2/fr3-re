from cat import *
"""ins.py: puts tests with a dead body (or an empty one) at every statement; the test keeps variables alive across a block edge"""
def spots(t, own=None):
    L = t.split('\n'); out = []
    for k, l in enumerate(L):
        m = re.match(r'(\t+)(.*)', l)
        if not m or k < 2: continue
        x = m[2]; p = L[k - 1].strip()
        if x in ('{', '}', 'else', '};') or x.startswith(('else', 'case', 'default', 'break', '#')) or re.match(r'(static |const |struct |unsigned |volatile )?[A-Za-z_]\w*\s+\**\w+(\[.*\])*( = [^=].*)?(, .*)?;$', x) and not x.startswith('return'): continue
        if re.match(r'(if|else|for|while)\b', p) and not p.endswith(';'): continue
        if not p.endswith((';', '{', '}')) and p: continue
        out.append(k)
    return L, out
def variants(t, extra=(), var='unused'):
    L, S = spots(t); D = [m[1] for l in L for m in [re.match(r'\t+(?:struct )?[A-Z]\w+ \*(\w+)( =.*)?;', l)] if m]; I = [m[1] for l in L for m in [re.match(r'\t+int (\w+)( =.*)?;', l)] if m]; V = []
    for k in S:
        q = re.match(r'\t*', L[k])[0]; seen = set()
        for l in L[:k]:
            for v in dict.fromkeys(D + I):
                if re.search(r'(?<![.>\w])%s = ' % v, l): seen.add(v)
        near = [v for v in dict.fromkeys(D + I) if v in seen]
        for c in ['!%s' % v if v in D else v for v in near] + list(extra): V.append((k, c, [q + 'if (%s)' % c, q + '\t%s = 0.0f;' % var]))
    return L, V
def put(L, vs, var='unused'):
    M = L[:]
    for k, c, x in sorted(vs, key=lambda v: -v[0]): M[k:k] = x
    i = M.index('{'); M[i + 1:i + 1] = ['\tfloat %s;' % var]; return '\n'.join(M)
def ins(a, secs=.25, w=12, limit=60, keep=8, extra=()):
    t = base_text(a); L, V = variants(t, extra); t0 = time.time(); T = {'none': t}
    for v in V: T['%d %s' % (v[0], v[1])] = put(L, [v])
    I = list(T.items()); print('%x: %d single tests' % (a, len(I)), flush=True); R, B = fit(a, dict(I[:1200]), secs, top=3, w=w); by = {'%d %s' % (v[0], v[1]): v for v in V}
    good = [by[r[2]] for r in R if r[1] < 900 and r[2] in by]; g = {}
    for r in R:
        if r[1] < 900: g.setdefault(r[1], []).append(r[2])
    print('  scores', {k: len(v) for k, v in sorted(g.items())}); top = good[:keep]
    for v in top[:4]: print('    before "%s": if (%s)' % (L[v[0]].strip()[:60], v[1]))
    T = {}; rnd = random.Random(2); P = [(x, y) for x in top for y in good if x[0] != y[0]]; rnd.shuffle(P)
    for x, y in P: T['%d %s + %d %s' % (min(x, y)[0], min(x, y)[1], max(x, y)[0], max(x, y)[1])] = put(L, [x, y])
    n = max(24, int((limit - (time.time() - t0)) * w / (secs + .12))); R2, B2 = fit(a, dict(list(T.items())[:n]), secs, top=4, w=w, save=not B or True) if T else ([], None)
    best = min([b for b in (B, B2) if b], key=lambda b: b[0]); (HERE / ('fit_%x.c' % a)).write_text('// %x\n%s\n' % (a, best[1].strip('\n'))); print('  best compiled %.3f' % best[0], round(time.time() - t0), 's', flush=True)
