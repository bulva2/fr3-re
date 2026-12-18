"""Search source spellings of a function whose only problem is the order of the compiler's lists (a register savings tie,
or stack temps): cgtrace.py --solve first finds the order that gives the original's code; each spelling is then scored by
(differing instructions, inversions against that order), so a climb can make progress before the code changes.
Spellings come from a toggles file (searchsrc.py's format, `auto` included) or from the tool itself: `auto` alone.
Runs where cgtrace.py runs (Windows Python, under Wine on Linux). Stops at the first spelling with no difference; confirm
with match.py.
Usage: python tools/tiesearch.py <src/file.c> <hex address> <toggles.py|auto> [compiles, default 20000]"""
import collections, os, random, runpy, sys, time
sys.path.insert(0, os.path.dirname(__file__))
import autotoggles, cgtrace, match  # noqa: E402

src, addr = sys.argv[1], int(sys.argv[2], 16)
budget = int(sys.argv[4]) if len(sys.argv) > 4 else 20000
target = cgtrace.Target(src, addr)
marker, OLD = target.body.split('\n', 1)
listed = {'toggles': autotoggles.toggles(OLD)} if sys.argv[3] == 'auto' else \
    runpy.run_path(sys.argv[3], {'OLD': OLD, 'auto': autotoggles.toggles})
toggles = [t for t in listed.get('toggles', []) if t[0] in OLD]
single = [(old, alt, *k) for old, alts, *k in toggles for alt in alts]


def keys(items, attr):
    """Entries named so that most survive a change of spelling: (name or kind, savings/size, source lines relative to
    the function's first, occurrence). The lines tell apart the equal temps a tie is made of."""
    seen, out = collections.Counter(), []
    lines = [x.first for x in items if getattr(x, 'first', 0)]
    top = min(lines) if lines else 0
    for x in items:
        span = (x.first - top, x.last - top) if getattr(x, 'first', 0) else (getattr(x, 'temp', getattr(x, 'id', 0)),)  # no lines: the temp's number
        k = (x.name or 'temp', getattr(x, attr), *span)
        out.append((*k, seen[k]))
        seen[k] += 1
    return out


def inversions(ours, wanted):
    """Pairs of entries both lists have, in the other order (wanted gives the original's)."""
    rank = {k: n for n, k in enumerate(wanted)}
    seq = [rank[k] for k in ours if k in rank]
    missing = len(wanted) - len(seq)  # renumbered or gone: not closer, whatever the order of the rest
    return missing + sum(1 for i in range(len(seq)) for j in range(i + 1, len(seq)) if seq[i] > seq[j])


def lists(f):
    return [keys(p, 'savings') for p in f.passes] + [keys(f.before, 'size')]


def fitness(made):
    difference, code, relocated, f = made
    if f is None:
        return (9999, 9999)
    return (difference, sum(inversions(o, w) for o, w in zip(lists(f), goal)))


def apply(changes):
    out = target.body
    for old, new, *k in changes:
        if old not in out:
            return None
        if k:
            parts = out.split(old)
            if len(parts) <= k[0] + 1:
                return None
            out = old.join(parts[:k[0] + 1]) + new + old.join(parts[k[0] + 1:])
        else:
            out = out.replace(old, new)
    return out


def compile_bodies(bodies):
    """[(difference, code, relocated, Function)] per body; a batch with an error is redone one by one."""
    def batch(part):
        tracer = cgtrace.Tracer([()] * len(part), True)
        made = match.compile_variants(target.src, target.text, target.addr, part, tracer)
        if any(m is None for m in made) or len(tracer.functions) != len(made):
            if len(part) == 1:
                return [(9999, b'', frozenset(), None)]
            return [x for b in part for x in batch([b])]
        return [(target.difference(*m), *m, f) for m, f in zip(made, tracer.functions)]
    parts = [bodies[n:n + 20] for n in range(0, len(bodies), 20)]
    return [x for made in match.parallel(batch, parts) for x in made]


base = compile_bodies([target.body])[0]
print(f'{base[0]} of {len(target.original)} instructions differ; {len(single)} spellings', flush=True)
if not base[0]:
    sys.exit(0)
best = cgtrace.solve(target, 3)
if best[0][0]:
    sys.exit(f'no order of the lists gives the original ({best[0][0]} instructions differ): not a tie')
tracer = cgtrace.Tracer([best[0][1]], True)
match.compile_variants(target.src, target.text, target.addr, [target.body], tracer)
goal = lists(tracer.functions[0])
state, now = (), fitness(base)
print(f'order found; start {now}', flush=True)
done, tried, last = 0, {()}, time.time()
while done < budget and single:
    moves = []
    for _ in range(80):  # neighbours: add, drop or swap one spelling
        s = list(state)
        r = random.random()
        if s and r < 0.25:
            s.pop(random.randrange(len(s)))
        elif s and r < 0.5:
            s[random.randrange(len(s))] = random.choice(single)
        else:
            s.append(random.choice(single))
        s = tuple(sorted(set(s)))
        if s not in tried:
            tried.add(s)
            moves.append(s)
    bodies = [(m, apply(m)) for m in moves]
    bodies = [(m, b) for m, b in bodies if b and b != target.body]
    if not bodies:
        if len(tried) > 50 * len(single) ** 2:
            break
        continue
    made = compile_bodies([b for _, b in bodies])
    done += len(made)
    for (m, b), x in zip(bodies, made):
        score = fitness(x)
        if score[0] == 0:
            print(f'\nNO DIFFERENCE after {done} compiles with:')
            for old, new, *k in m:
                print(f'  {old!r}{" #" + str(k[0]) if k else ""}\n    -> {new!r}')
            sys.exit(0)
        if score <= now:  # equal scores move too (plateaus)
            if score < now:
                print(f'{done:6} compiles: {score} with {len(m)} spellings', flush=True)
            state, now = m, score
    if time.time() - last > 600:
        last = time.time()
        print(f'{done:6} compiles, best {now}', flush=True)
print(f'\nbest {now} after {done} compiles with:')
for old, new, *k in state:
    print(f'  {old!r}{" #" + str(k[0]) if k else ""}\n    -> {new!r}')
