"""Recover the file names FR2's symbols lost: distcc compiled most of FR2 from /tmp/distcc_*/server_N.i. Total Immersion
Racing (same engine, one generation older) was built without distcc, so a file sharing its functions names it.
Writes ref/fr2/NAMES.txt: FR2 dump number, matching functions / functions in the FR2 file, TIR path.
Run tools/mdebug.py <elf> dump for ref/fr2 and ref/tir first.
Usage: python tools/fr2names.py"""
import collections, re

def load(game):
    for line in open(f'ref/{game}/INDEX.txt', encoding='latin1'):
        m = re.match(r'(\d+) (\S+): ?(.*)', line)
        yield m[1], m[2], {f for f in m[3].strip().split(', ') if f}

owners = collections.defaultdict(list)
for _, path, functions in load('tir'):
    for f in functions:
        owners[f].append(path)

def guess(functions):  # names used by several TIR files (static helpers) say nothing
    top = collections.Counter(owners[f][0] for f in functions if len(owners.get(f, ())) == 1).most_common(2)
    if top and top[0][1] >= 2 and (len(top) == 1 or top[0][1] > top[1][1]):
        return top[0]

right = wrong = lost = 0
with open('ref/fr2/NAMES.txt', 'w') as out:
    for number, path, functions in load('fr2'):
        g = guess(functions)
        if 'distcc' in path:
            lost += bool(functions)
            if g:
                out.write(f'{number} {g[1]}/{len(functions)} {g[0]}\n')
        elif g:  # name known: checks the method
            same = g[0].split('/')[-1] == path.split('/')[-1]
            right, wrong = right + same, wrong + (not same)
named = sum(1 for _ in open('ref/fr2/NAMES.txt'))
print(f'{named} of {lost} nameless FR2 files named; on files with a known name: {right} right, {wrong} wrong')
assert right > 20 * wrong
