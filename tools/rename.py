"""Rename identifiers everywhere (src, link and the name columns of docs/functions.csv and symbols.csv), whole words only.
The input has one `old new` pair a line, `#` starts a comment. Nothing is written if a new name is taken or given twice.
`old new path ...` (a struct member) renames only in files whose path ends in one of these, without that check: C keeps members apart.
Afterwards run match.py and build.py: the name of an uninitialised global decides its address (tools/bssnames.py).
Usage: python tools/rename.py <file>"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
WORD = re.compile(rb'[A-Za-z_]\w*')


def main():
    pairs = [line.split('#')[0].split() for line in open(sys.argv[1], encoding='utf-8')]
    members = [p for p in pairs if len(p) > 2]
    pairs = [p for p in pairs if len(p) == 2]
    names = {a.encode(): b.encode() for a, b in pairs}
    if len(names) != len(pairs) or len(set(names.values())) != len(pairs):
        sys.exit('a name is listed twice: ' + ' '.join(sorted({x for p in zip(*pairs) for x in p if p.count(x) > 1})))
    files = [p for d in ('src', 'link') for p in (ROOT / d).rglob('*.[ch]') if '_tmp' not in str(p)]
    files += [ROOT / 'docs' / 'functions.csv', ROOT / 'docs' / 'symbols.csv']
    texts = {p: p.read_bytes() for p in files}
    # symbols.csv writes the linker's names: func_ for functions, _data for variables
    for a, b in list(names.items()):
        names[a + b'_'], names[b'_' + a] = b + b'_', b'_' + b
    used = {w for t in texts.values() for w in WORD.findall(t)}
    if clash := sorted(b.decode() for a, b in names.items() if b in used and b not in names):
        sys.exit('already used: ' + ' '.join(clash))
    if missing := [a for a, _ in pairs if a.encode() not in used]:
        sys.exit('not found: ' + ' '.join(missing))
    changed = 0
    seen = set()
    for p, t in texts.items():
        local = {m[0].encode(): m[1].encode() for m in members if p.as_posix().endswith(tuple(m[2:]))}
        seen |= local.keys() & set(WORD.findall(t))
        local = {**names, **local}
        new = WORD.sub(lambda m: local.get(m[0], m[0]), t)
        if new != t:
            p.write_bytes(new)
            changed += 1
    print(len(pairs), 'names,', len(members), 'members,', changed, 'files')
    if missing := {m[0] for m in members} - {s.decode() for s in seen}:
        print('members not found:', *sorted(missing))


if __name__ == '__main__':
    main()
