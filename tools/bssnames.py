"""Find names for a file's uninitialised globals so that the compiler's hash order puts them on the original's addresses (docs/matching-lessons.md, "BSS
hash, exact"). The input is a Python file that sets
    want = [('what it is', ['best name', 'next best', ...]), ...]     in address order, one size class and one symbol block
Lists can be built with combos(['', 'current_'], ['goal', 'reward']), best first. Prints the chains with the best names whose hashes ascend.
Usage: python tools/bssnames.py <file.py> [number of results]"""
import itertools, sys


def name_hash(name):
    h = 0
    for c in name.encode():
        h = (h << 4) + c
        h = (h ^ (h >> 12)) & 0xfff
    return h % 241


def combos(*groups):
    return sorted((''.join(x) for x in itertools.product(*groups)), key=lambda n: 0)


def chains(want):
    """dynamic programming over (last hash): the lowest sum of places in the lists"""
    best = {-1: (0.0, [])}
    for what, names in want:
        new = {}
        for place, name in enumerate(dict.fromkeys(names)):
            h, cost = name_hash(name), place / len(names)
            for last, (total, chain) in best.items():
                if last < h and (h not in new or total + cost < new[h][0]):
                    new[h] = (total + cost, chain + [(name, h)])
        if not new:
            sys.exit('no ascending name for: ' + what)
        best = new
    return sorted(best.values(), key=lambda x: x[0])


if __name__ == '__main__':
    env = {'combos': combos}
    exec(open(sys.argv[1]).read(), env)
    for total, chain in chains(env['want'])[:int(sys.argv[2]) if len(sys.argv) > 2 else 5]:
        print('%.2f  %s' % (total, '  '.join('%s (%d)' % x for x in chain)))
