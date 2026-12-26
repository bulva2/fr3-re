"""mylog.run(text): every SortList call of the last function in text."""
import sys, struct, os, shutil
sys.path.insert(0, str(__import__('pathlib').Path(__file__).resolve().parents[1]))
import match, cgtrace, cgtemps
u = lambda b, o=0: struct.unpack_from('<I', b, o)[0]
def run(src, text):
    st = {'fn': 0, 'cur': None, 'all': []}
    def ent(read, at):
        b = read(at, 0x2c); c = u(b, 0xc); sv = u(read(c + 0x14, 4)) if c > 0x10000 else None
        return struct.unpack_from('<i', b, 0x24)[0], sv, struct.unpack_from('<H', b, 0x2a)[0], at
    def entry(read, ctx, slide):
        off, at, L = ctx.edx, ctx.eax, []
        if ctx.ebx - slide != 0x6947390c: st['cur'] = None; return
        while at and len(L) < 3000:
            L.append(ent(read, at)); at = u(read(at + off, 4))
        st['cur'] = [st['fn'], off, L, None]
    def leave(read, ctx, slide):
        if not st['cur']: return
        at, off, O = ctx.edx, st['cur'][1], []
        while at and len(O) < 3000: O.append(struct.unpack('<i', read(at + 0x24, 4))[0]); at = u(read(at + off, 4))
        st['cur'][3] = O; st['all'].append(st['cur'])
    def done(read, ctx, slide): st['fn'] += 1
    folder = src.parent / f'_tmpm{os.getpid()}'; folder.mkdir(exist_ok=True)
    try:
        tmp = folder / src.name; tmp.write_bytes(text.replace('\n', '\r\n').encode('latin-1'))
        cgtemps.trace([match.win(match.W / 'binnt' / 'wcc386.exe'), f'-i={match.win(src.parent)}', *match.flags_for(tmp), '-e=1000', f'-fo={match.win(folder / "o.obj")}', match.win(tmp)], match.win(folder), match.ENV, {0x69483a64: entry, 0x69483a99: leave, cgtrace.TEMPS_DONE: done})
    finally: shutil.rmtree(folder, ignore_errors=True)
    m = max(x[0] for x in st['all']); return [x[2:] for x in st['all'] if x[0] == m]
key = lambda e: (e[2] >> 8 & 1, 1 if e[1] is None else 0, -(e[1] or 0) if e[1] is not None else -e[0])
if __name__ == '__main__':
    import json
    os.environ['JA'] = json.dumps(['x', sys.argv[1], '1', '1', 'x']); FN = open(sys.argv[2]).read()
    import joint as J
    t = J.base_t; head = t.body.split('\n', 1)[0] + '\n'; tx = t.text; i = tx.index(t.body); tx = tx[:i] + head + FN + '\n'
    P = run(J.g['src'], tx); print('passes', len(P), [len(p[0]) for p in P]); prev = None
    for L, O in P:
        o = [L[k][0] for k in cgtemps.shell_sort([key(e) for e in L])]; print('sort agrees', o == O, 'input == last output', prev is None or [e[0] for e in L] == prev)
        if prev and [e[0] for e in L] != prev: a, b = [e[0] for e in L], prev; print('   added', [x for x in L if x[0] not in b], 'gone', [x for x in b if x not in a])
        prev = O
    print([(e[0], e[1], hex(e[2])) for e in P[0][0]])


