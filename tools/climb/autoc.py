"""autoc.py <addr> [secs] [-b]: clm.py with choices generated from the statements themselves (clamps, MIN/MAX, SIGN, fabs, split and joined sums). -b starts from best_<addr>.c"""
from clm import *
def args(s):
    d = 0; o = ['']
    for c in s:
        if c == ',' and not d: o.append(''); continue
        d += c in '([' ; d -= c in ')]'; o[-1] += c
    return [x.strip() for x in o]
def auto(b):
    ch = []; ex = {}; n = 0
    for l in dict.fromkeys(b.split('\n')):
        m = re.match(r'^(\t+)([^=;]+?) (=|\+=|\*=|-=|/=) (.*);$', l)
        if not m or b.count(l + '\n') != 1 or DECL.match(l) or l.strip().startswith(('for', 'if', 'while')): continue
        q, d, op, e = m.groups(); A = []; n += 1; r, k = 'result_%d' % n, 'limited_%d' % n
        c = re.match(r'^(CLAMP|MIN|MAX)\((.*)\)$', e)
        if c and len(args(c[2])) == (3 if c[1] == 'CLAMP' else 2):
            a = args(c[2])
            A.append('%s%s = %s;\n%s%s %s %s;' % (q, r, e, q, d, op, r))
            if c[1] == 'CLAMP':
                x, lo, hi = a; one = '%s > %s ? %s : %s' % (x, hi, hi, x)
                for t in ([r] if op != '=' else [r, d]):
                    post = '' if t == d else '\n%s%s %s %s;' % (q, d, op, t)
                    A.append('%sif (%s < %s)\n%s\t%s = %s;\n%selse\n%s\t%s = %s;%s' % (q, x, lo, q, t, lo, q, q, t, one, post))
                    A.append('%sif (%s < %s)\n%s\t%s = %s;\n%selse\n%s{\n%s\t%s = %s;\n%s\t%s = %s;\n%s}%s' % (q, x, lo, q, t, lo, q, q, q, k, one, q, t, k, q, post))
                ex[k] = 'float '
            if not re.match(r'^[\w.*>-]+$', a[0]): A.append('%s%s = %s;\n%s%s %s %s(%s);' % (q, k, a[0], q, d, op, c[1], ', '.join([k] + a[1:]))); ex[k] = 'float '
            ex[r] = 'float '
        else:
            for c in list(re.finditer(r'\b(CLAMP|MIN|MAX|SIGN)\(', e))[:2]:
                i = c.end(); dep = 1
                while dep: dep += {'(': 1, ')': -1}.get(e[i], 0); i += 1
                f = e[c.start():i]; A.append('%s%s = %s;\n%s%s %s %s;' % (q, r, f, q, d, op, e.replace(f, r, 1))); ex[r] = 'float '
            c = re.match(r'^\(float\)fabs\((.*)\)$', e)
            if c and op == '=' and not re.match(r'^\w+$', c[1]) and re.match(r'^\w+$', d): A.append('%s%s = %s;\n%s%s = (float)fabs(%s);' % (q, d, c[1], q, d, d))
            if re.match(r'^\w+$', d) and op == '=':
                dep = 0; cut = []
                for i, x in enumerate(e):
                    dep += x in '(['; dep -= x in ')]'
                    if not dep and x in '*/+-' and e[i - 1:i] == ' ' and e[i + 1:i + 2] == ' ': cut.append(i)
                if cut:
                    i = cut[-1]; ops = {e[j] for j in cut}
                    if not re.search(r'\b%s\b' % d, e[i:]) and (ops <= {'*', '/'} or (ops <= {'+', '-'}) or e[i] in '+-'): A.append('%s%s = %s;\n%s%s %s= %s;' % (q, d, e[:i].strip(), q, d, e[i], e[i + 1:].strip()))
            if op != '=' and op in ('*=', '+=') and re.match(r'^\w+$', d): A.append('%s%s = %s %s %s;' % (q, d, d, op[0], e if re.match(r'^[\w.>()-]+$', e) else '(%s)' % e))
        if A: ch.append((l + '\n', [x + '\n' for x in A]))
    return ch, ex
if __name__ == '__main__':
    a = int(sys.argv[1], 16); secs = float(sys.argv[2]) if len(sys.argv) > 2 else 40; p = HERE / ('best_%x.c' % a)
    b = p.read_text().split('\n', 1)[1].strip('\n') + '\n' if '-b' in sys.argv and p.exists() else body(a)
    ch, ex = auto(b); print('%x: %d statements with choices' % (a, len(ch))); run(a, ch, ex, secs, src=b)
