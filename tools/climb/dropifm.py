import time
from autotoolm import *
def variants(a, b):
    L = b.split('\n'); D = locals_(L); P = []; head = L[0].split('(', 1)[1].rsplit(')', 1)[0]
    for x in head.split(','):
        m = re.fullmatch(r'\s*((?:struct |unsigned |const )*\w+ \**)(\w+)', x)
        if m: P.append((m[2], m[1].strip()))
    last = max([k for k, *_ in D if len(re.match(r'\t*', L[k])[0]) == 1] or [1]); T = {}
    word = lambda v, l: re.search(r'(?<![.>\w])%s\b' % v, l)
    top = {v: ty.strip() for k, q, ty, v in D if len(q) == 1}; scal = lambda ty: ty.strip() in ('float', 'int', 'double')
    first = {}
    for v in top:
        first[v] = next((n for n, l in enumerate(L) if re.match(r'\t+%s [-+*/]?= ' % v, l) or re.match(r'\t[\w ]+\**%s = ' % v, l) or '&' + v in l), 10 ** 6)
    for n in range(last + 1, len(L)):
        l = L[n]; p = L[n - 1].strip(); q = re.match(r'\t*', l)[0]
        if not q or not l.strip() or l.strip() in ('{', '}', 'else') or l.strip().startswith(('else', 'case', 'default', '&&', '||')) or re.fullmatch(DECL, l): continue
        if p.startswith(('if', 'else', 'for', 'while', '&&', '||')) and not p.endswith((';', '}')): continue
        S = [(v, ty) for v, ty in top.items() if first[v] < n] + P; C = [v for v, ty in S]; B = []
        for v, ty in list(top.items()) + P:
            if scal(ty): B += ['%s = 0%s;' % (v, '.0f' if ty == 'float' else '')] + ['%s = %s;' % (v, w) for w, t2 in S if w != v and t2 == ty]
            elif ty.endswith('*'): B += ['%s = 0;' % v]
        for c in C:
            for s in B: T['%d if (%s) %s' % (n, c, s)] = (n, '%sif (%s)\n%s\t%s' % (q, c, q, s))
    return L, T
def run(a, secs, W):
    p = os.environ.get('FILE'); b = pathlib.Path(p).read_text().split('\n', 1)[1].strip('\n') + '\n' if p else body(a); t0 = time.time(); best = [score(a, match.compile_variants(SRC, small(a), a, [b])[0]), b]; out = HERE / ('dropif_%x.c' % a)
    L, V = variants(a, b); K_ = list(V); random.Random(int(os.environ.get('SEED', 1))).shuffle(K_); print('%x: %.3f, %d possible tests' % (a, best[0], len(K_)), flush=True); K_ = K_[:int(os.environ.get('MAXN', 6000))]
    text = lambda k: '\n'.join(L[:V[k][0]] + [V[k][1]] + L[V[k][0]:])
    with concurrent.futures.ProcessPoolExecutor(W) as ex:
        chunks = lambda I, n: [I[i:i + n] for i in range(0, len(I), n)]
        r = [list(ex.map(look, [(a, [('base', b)], 2, k, ())]))[0][0] for k in (True, False)]; keep = r[0][2] <= r[1][2]; print('  model of the start: scopes as written %s, innermost %s' % (r[0][2], r[1][2]), flush=True)
        E = {}; other = done = 0; stop = t0 + secs * .5; F = []
        for part in chunks(chunks([(k, text(k)) for k in K_], 24), W * 4):
            if time.time() > stop: break
            for q in ex.map(look, [(a, c, 0, keep, ()) for c in part]):
                for k, v, w, e, t in q:
                    done += 1
                    if v >= 200 or e is None: other += 1
                    elif e not in E: E[e] = k
        print('  %3.0f s  %d compiled, %d with other code, %d different effects' % (time.time() - t0, done, other, len(E)), flush=True)
        ct = float(os.environ.get('CT', 1)); I = [(k, text(k)) for k in E.values()]; R = []
        for part in chunks(chunks(I, 3), W * 2):
            if time.time() - t0 > secs: break
            Q = [r for q in ex.map(look, [(a, c, ct, keep, ()) for c in part]) for r in q]; R += Q; X = [r for r in sorted(Q, key=lambda r: r[2]) if r[4] and r[2] < 996][:8]
            for x, m in zip(X, match.compile_variants(SRC, small(a), a, [x[4] for x in X]) if X else []):
                v = score(a, m) if m else 9999
                if v < best[0]: best = [v, x[4]]; out.write_text('// %x\n%s\n' % (a, x[4].strip('\n'))); print('  %3.0f s  compiled %.3f  %s' % (time.time() - t0, v, x[0]), flush=True)
            if best[0] < 1: break
        R.sort(key=lambda r: r[2]); print('  %3.0f s  %d of %d effects climbed; model values %s' % (time.time() - t0, len(R), len(I), sorted(collections.Counter(r[2] for r in R).items())[:6]))
        for r in R[:6]: print('     %s  %s' % (r[2], r[0]))
    print('%x: -> %.3f%s' % (a, best[0], '  SOLVED' if best[0] < 1 else ''), flush=True)
