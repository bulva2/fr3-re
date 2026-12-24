"""newl.py: alternatives that give a subexpression its own local (the missing temp ord.py counts); choices(body) -> (ch, ex)"""
import re
def parens(s):
    st = []; out = []
    for i, c in enumerate(s):
        if c == '(': st.append(i)
        elif c == ')' and st: out.append((st.pop(), i))
    return out
def subs(e):
    """subexpressions of a float expression: brackets, call results, products' and sums' parts"""
    out = []
    for i, j in parens(e):
        w = re.search(r'([A-Za-z_]\w*)$', e[:i]); x = e[i + 1:j]
        if e[:i].endswith(')') or re.match(r'^(float|int|char|void|unsigned|[A-Z_]+ \*).*$', x) and len(x) < 25: 
            continue
        if w:
            k = i - len(w[1]); c = re.search(r'\((?:float|int)\)$', e[:k]); k -= len(c[0]) if c else 0; out.append((k, j + 1))
            if ',' not in x and len(x) > 3: out.append((i + 1, j))
        elif re.search(r'[-+*/]', x): out.append((i, j + 1))
    d = 0; cut = [0]
    for i, c in enumerate(e):
        d += c in '(['; d -= c in ')]'
        if d == 0 and e[i:i + 3] in (' * ', ' / ', ' + ', ' - '): cut += [i, i + 3]
    cut.append(len(e))
    for a, b in zip(cut[::2], cut[1::2]): out.append((a, b))
    for b in cut[3::2]:
        if b < len(e): out.append((0, b))
    return [(a, b) for a, b in dict.fromkeys(out) if not re.fullmatch(r'-?[\d.]+f?|\w+', e[a:b].strip('() '))]
def choices(body, limit=7):
    ch, ex, n = [], {}, 0; L = body.split('\n')
    for k, l in enumerate(L):
        m = re.match(r'(\t+)([^=;]+? [-+*/]?= )(.+);$', l)
        if not m or body.count(l + '\n') != 1 or '?' in l or re.search(r'\b(CLAMP|MIN|MAX|SIGN)\b', l) and False: continue
        if re.match(r'(if|for|while|return)\b', m[2]) or re.match(r'[A-Za-z_]\w*(\s+\*+|\s+)[A-Za-z_]\w*\s*=', m[2]) : continue
        p = L[k - 1].strip(); nest = re.match(r'(if|else|for|while)\b', p) and not p.endswith(';'); alts = []
        for a, b in subs(m[3])[:limit]:
            nm = 'part_%d' % n; n += 1; ex[nm] = 'float '; q = m[1]; new = '%s%s = %s;\n%s%s%s%s%s;\n' % (q, nm, m[3][a:b].strip() if not (m[3][a] == '(' and m[3][b - 1] == ')' and (a, b - 1) in parens(m[3])) else m[3][a + 1:b - 1], q, m[2], m[3][:a], nm, m[3][b:])
            if nest: o = q[1:]; new = o + '{\n' + new + o + '}\n'
            alts.append(new)
        if alts: ch.append((l + '\n', alts))
    return ch, ex
