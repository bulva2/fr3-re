import time, itertools, collections, re
from many import *
def args(s):
    """splits macro arguments at the top level; None if the brackets don't close at the end"""
    R = []; d = 0; c = ''
    for ch in s:
        if ch in '([': d += 1
        if ch in ')]': d -= 1
        if d < 0: return None
        if ch == ',' and d == 0: R.append(c.strip()); c = ''
        else: c += ch
    return R + [c.strip()] if d == 0 else None
def simple(q, d, eq, op, x, y, c, e, v):
    neg = {'<': '>=', '>': '<=', '>=': '<', '<=': '>'}[op]; t = q + '\t'; c1, c2 = '%s %s %s' % (x, op, y), '%s %s %s' % (x, neg, y)
    A = lambda k, s1, s2: '%sif (%s)\n%s%s\n%selse\n%s%s' % (q, k, t, s1, q, t, s2); s = lambda z: '%s = %s;' % (v, z)
    B = lambda k, z1, z2: '%sif (%s)\n%s{\n%s%s\n%s%s %s %s;\n%s}\n%selse\n%s{\n%s%s\n%s%s %s %s;\n%s}' % (q, k, q, t, s(z1), t, d, eq, v, q, q, q, t, s(z2), t, d, eq, v, q); end = '\n%s%s %s %s;' % (q, d, eq, v)
    R = {'if': A(c1, s(c), s(e)) + end, 'if not': A(c2, s(e), s(c)) + end, 'both': B(c1, c, e), 'both not': B(c2, e, c), 'tern': '%s%s = %s ? %s : %s;' % (q, v, c1, c, e) + end}
    if eq == '=': R.update({'plain': A(c1, '%s = %s;' % (d, c), '%s = %s;' % (d, e)), 'plain not': A(c2, '%s = %s;' % (d, e), '%s = %s;' % (d, c))})
    return R
def clamp(q, d, eq, x, lo, hi, v, w):
    end = '\n%s%s %s %s;' % (q, d, eq, v); R = {}; t = q + '\t'; H = lambda s2, one, r, l='0': '%sif (%s < %s)\n%s%s\n%selse\n%s' % (q, x, lo, t, one, q, s2)
    R['outer if'] = H('%s%s = %s > %s ? %s : %s;' % (t, v, x, hi, hi, x), '%s = %s;' % (v, lo), v) + end
    R['whole'] = '%s%s = CLAMP(%s, %s, %s);' % (q, v, x, lo, hi) + end
    for k, r in simple(t, v, '=', '>', x, hi, hi, x, w).items(): R['outer if, ' + k] = H('%s{\n%s\n%s}' % (q, r, q), '%s = %s;' % (v, lo), v) + end
    if eq == '=':
        R['direct'] = H('%s%s = %s > %s ? %s : %s;' % (t, d, x, hi, hi, x), '%s = %s;' % (d, lo), d)
        for k, r in simple(t, d, '=', '>', x, hi, hi, x, w).items(): R['direct, ' + k] = H('%s{\n%s\n%s}' % (q, r, q), '%s = %s;' % (d, lo), d)
    return R
def top(e):
    """splits an expression at its last operator of the lowest precedence"""
    d = 0; f = {}
    for i, c in enumerate(e):
        d += (c in '([') - (c in ')]')
        if d == 0 and c in '+-*/' and e[i - 1:i] == ' ' and e[i + 1:i + 2] == ' ': f['+' if c in '+-' else '*'] = i
    i = f.get('+', f.get('*'))
    return (e[:i - 1], e[i], e[i + 2:]) if i else None
def sites(b):
    S = []
    for l in b.split('\n'):
        m = re.fullmatch(r'(\t+)(\S+) ([-+*/]?=) (MIN|MAX|CLAMP)\((.+)\);', l); n = 2 * len(S)
        if m:
            A = args(m[5])
            if A and m[4] == 'CLAMP' and len(A) == 3: S.append((l, clamp(m[1], m[2], m[3], *A, 'named%d' % n, 'named%d' % (n + 1))))
            elif A and m[4] != 'CLAMP' and len(A) == 2: S.append((l, simple(m[1], m[2], m[3], '<' if m[4] == 'MIN' else '>', A[0], A[1], A[0], A[1], 'named%d' % n)))
            continue
        m = re.fullmatch(r'(\t+)(\S+) ([-+*/]?=) ([^?;]+?) (<=|>=|<|>) ([^?;]+?) \? ([^?:;]+) : ([^?:;]+);', l)
        if m: q, d, eq, x, op, y, c, e = m.groups(); S.append((l, simple(q, d, eq, op, x, y, c, e, 'named%d' % n)))
    have = {x[0] for x in S}
    for l in b.split('\n'):  # limits inside larger expressions, and the value inside a limit
        m = re.fullmatch(r'(\t+)(?:return |\S+ [-+*/]?= )(.+);', l)
        if not m or not re.search(r'\b(MIN|MAX|CLAMP)\(', l): continue
        q = m[1]; R = dict(next((x[1] for x in S if x[0] == l), {})); n = 100 + 2 * len(S) + len(have)
        for z in re.finditer(r'\b(MIN|MAX|CLAMP)\(', l):
            d = 0
            for e in range(z.end() - 1, len(l)):
                d += (l[e] == '(') - (l[e] == ')')
                if d == 0: break
            M = l[z.start():e + 1]; A = args(l[z.end():e]); v = 'named%d' % (n + z.start())
            if not A or l.count(M) != 1: continue
            tag = '@%d ' % z.start(); whole = l.strip().endswith('= ' + M + ';')
            if not whole:
                rest = '\n' + l.replace(M, v); R[tag + 'hoist'] = '%s%s = %s;' % (q, v, M) + rest
                F = clamp(q, v, '=', *A, v + '1', v + '2') if z[1] == 'CLAMP' and len(A) == 3 else simple(q, v, '=', '<' if z[1] == 'MIN' else '>', *A, *A, v + '1') if len(A) == 2 else {}
                R.update({tag + 'hoist, ' + k: r + rest for k, r in F.items()})
            for j, x in enumerate(A):
                if re.fullmatch(r'-?[\w.]+', x): continue
                R[tag + 'arg%d' % j] = '%s%s = %s;\n' % (q, v, x) + l.replace(M, '%s(%s)' % (z[1], ', '.join(v if k == j else y for k, y in enumerate(A))))
        if not R: continue
        if l in have: S[[x[0] for x in S].index(l)] = (l, R)
        else: S.append((l, R)); have.add(l)
    if os.environ.get('NAMES'):
        flo = set(re.findall(r'\bfloat (\w+)[;,)]', b)) | set(re.findall(r'\bfloat \*(\w+)[;,)]', b)); other = set(re.findall(r'\b(?:int|\w+ \*)\s*\**(\w+)[;,)]', b)) - flo
        for l in b.split('\n'):
            m = re.fullmatch(r'(\t+)(\S+) ([-+*/]?=) (.+);', l); n = 1000 + 20 * (len(S) + len(have)); R = {}; v = 'named%d' % n
            if m and not re.search(r'"|\?|\b(MIN|MAX|CLAMP)\(|&|\[LIST_', m[4]) and m[2] not in other:
                q, d, eq, e = m.groups(); z = top(e); own = re.search(r'(?<![.>\w])%s\b' % re.escape(d), e)
                if z: 
                    x, op, y = z; R['left'] = '%s%s = %s;\n%s%s %s %s %s %s;' % (q, v, x, q, d, eq, v, op, y); R['right'] = '%s%s = %s;\n%s%s %s %s %s %s;' % (q, v, y, q, d, eq, x, op, v)
                    R['both sides'] = '%s%s = %s;\n%s%sr = %s;\n%s%s %s %s %s %sr;' % (q, v, x, q, v, y, q, d, eq, v, op, v)
                    if eq == '=' and not own: R['steps'] = '%s%s = %s;\n%s%s %s= %s;' % (q, d, x, q, d, op, y)
                    R['value'] = '%s%s = %s;\n%s%s %s %s;' % (q, v, e, q, d, eq, v)
                    R['value steps'] = '%s%s = %s;\n%s%s %s= %s;\n%s%s %s %s;' % (q, v, x, q, v, op, y, q, d, eq, v)
                    if op in '+*': R['turned'] = '%s%s %s %s %s %s;' % (q, d, eq, y, op, x) if op == '+' or not top(x) else '%s%s %s %s * (%s);' % (q, d, eq, y, x) if top(x)[1] in '+-' else '%s%s %s %s * %s;' % (q, d, eq, y, x)
                elif not re.fullmatch(r'-?[\d.f]+', e): R['value'] = '%s%s = %s;\n%s%s %s %s;' % (q, v, e, q, d, eq, v)
                if eq in ('+=', '-=', '*=', '/=') and '(' not in d: R['written out'] = '%s%s = %s %s %s;' % (q, d, d, eq[0], '(%s)' % e if z else e); R['old value'] = '%s%s = %s;\n%s%s = %s %s %s;' % (q, v, d, q, d, v, eq[0], '(%s)' % e if z else e)
            m = re.fullmatch(r'(\t+)if \((\S+) (<|>|<=|>=|==|!=) (\S+)\)', l)
            if m:
                q, x, op, y = m.groups()
                if not re.fullmatch(r'-?[\d.f]+|\w+', x) and x.count('(') == x.count(')'): R['test'] = '%s%s = %s;\n%sif (%s %s %s)' % (q, v, x, q, v, op, y)
            if R and l in have: S[[x[0] for x in S].index(l)][1].update(R)
            elif R: S.append((l, R)); have.add(l)
    P = b.split('\n'); out = []
    for l, R in S:
        if b.count(l + '\n') != 1: continue
        k = P.index(l) - 1; pr = P[k].strip(); q = re.match(r'\t*', l)[0]
        if (pr.startswith(('if', 'for', 'while', '&&', '||', 'else if')) and pr.endswith(')')) or pr.startswith('else') and pr != '{' and not pr.endswith(';'):
            R = {w: '%s{\n%s\n%s}' % (q[:-1], r, q[:-1]) for w, r in R.items()}
        out.append((l, R))
    return out
def run(a, secs, W):
    p = os.environ.get('FILE'); b = pathlib.Path(p).read_text().split('\n', 1)[1].strip('\n') + '\n' if p else body(a); i = b.index('{\n') + 2; t0 = time.time(); S = sites(b); out = pathlib.Path(os.environ.get('OUT') or HERE / ('limits_%x.c' % a))
    def build(X):
        t = b
        for k, w in X.items(): t = t.replace(S[k][0] + '\n', S[k][1][w] + '\n')
        return t[:i] + ''.join('\tfloat %s;\n' % v for v in sorted(set(re.findall(r'\bnamed\d+r?\b', t)))) + t[i:]
    def comp(T):
        with concurrent.futures.ThreadPoolExecutor(W) as ex: return [m for r in ex.map(lambda x: match.compile_variants(SRC, small(a), a, T[x:x + 24]), range(0, len(T), 24)) for m in r]
    base = score(a, comp([b])[0]); print('%x: %.3f, %d places' % (a, base, len(S)), flush=True); best = base
    if not S: return
    J = [(k, w) for k in range(len(S)) for w in S[k][1]]; ok = collections.defaultdict(list); near = int(os.environ.get('NEAR', 25))
    for (k, w), m in zip(J, comp([build({k: w}) for k, w in J])):
        d = shape(a, m)[0] if m else 999
        if d <= near: ok[k].append((w, d))
    for k in range(len(S)) if len(S) < 30 else []: print('  %s | %s' % (S[k][0].strip()[:64], ' '.join('%s%s' % (w.replace(' ', '_'), '' if d == 0 else ':%d' % d) for w, d in ok[k])))
    rnd = random.Random(int(os.environ.get('SEED', 2))); K_ = [k for k in ok if ok[k]]
    if not K_: return
    seen = set(); tried = right = fitted = 0
    while time.time() - t0 < secs and best >= 1:
        P = []
        for _ in range(4000):
            if len(P) >= 24 * W: break
            X = {}
            for k in K_:
                if rnd.random() < min(.65, float(os.environ.get('PICK', 7)) / len(K_)): z = [w for w, d in ok[k] if d == 0]; X[k] = rnd.choice(z) if z and rnd.random() < .75 else rnd.choice(ok[k])[0]
            key = tuple(sorted(X.items()))
            if key not in seen: seen.add(key); P.append(X)
        if not P: break
        T = [build(X) for X in P]; M = comp(T); G = {' '.join('%d:%s' % z for z in X.items()) or '-': t for X, t, m in zip(P, T, M) if m and shape(a, m)[0] == 0}; tried += len(P); right += len(G); G = dict(list(G.items())[:12 * W]); fitted += len(G)
        if not G: continue
        import io, contextlib
        with contextlib.redirect_stdout(io.StringIO()): R, B_ = fit(a, G, float(os.environ.get('FT', 1.2)), top=0, w=W)
        r = [x for x in R if x[1] < 900]; C = comp([x[3] for x in r[:24]]) if r else []
        for x, m in zip(r, C):
            v = score(a, m) if m else 9999
            if v < best: best = v; out.write_text('// %x\n%s\n' % (a, x[3].strip('\n'))); print('  %3.0f s  compiled %.3f  %s' % (time.time() - t0, v, [q for q in x if isinstance(q, str) and '\n' not in q][:1]), flush=True)
    print('%x: %.3f -> %.3f, %d combinations, %d right, %d fitted%s' % (a, base, best, tried, right, fitted, '  SOLVED' if best < 1 else ''), flush=True)
