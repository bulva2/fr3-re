import sys, os, struct, shutil, pathlib
sys.path.insert(0, str(__import__('pathlib').Path(__file__).resolve().parents[1]))
import cgtrace, cgtemps, match
from mylog import key
from sh import *
u = lambda b, o=0: struct.unpack_from('<I', b, o)[0]
class Log(cgtrace.Tracer):
    """one compile: every RoughSortTemps list with names, then the size sort and the slots"""
    def __init__(s): super().__init__([()], False, False); s.P = []; s.cur = None
    def entry(s, read, ctx, slide):
        off, at, L = ctx.edx, ctx.eax, []; s.cur = None
        if ctx.ebx - slide != 0x6947390c: return
        while at and len(L) < 3000:
            b = read(at, 0x2c); c = u(b, 0xc); sv = u(read(c + 0x14, 4)) if c > 0x10000 else None
            L.append((at, struct.unpack_from('<i', b, 0x24)[0], sv, struct.unpack_from('<H', b, 0x2a)[0], s.name(read, slide, u(b, 0x14)), struct.unpack_from('<i', b, 8)[0])); at = u(read(at + off, 4))
        s.cur = [off, L, None]
    def leave(s, read, ctx, slide):
        if not s.cur: return
        at, off, O = ctx.edx, s.cur[0], []
        while at and len(O) < 3000: O.append(at); at = u(read(at + off, 4))
        s.cur[2] = O; s.P.append((s.cur[1], O))
    def __call__(s, src, text):
        folder = src.parent / f'_tmp{os.getpid()}_{next(match._folders)}'; shutil.rmtree(folder, ignore_errors=True); folder.mkdir()  # left by a killed run
        try:
            tmp, obj = folder / src.name, folder / 'o.obj'; match.write_temp(tmp, text.replace('\n', '\r\n').encode('latin-1'))
            command = [match.win(match.W / 'binnt' / 'wcc386.exe'), f'-i={match.win(src.parent)}', *match.flags_for(tmp), '-e=1000', f'-fo={match.win(obj)}', match.win(tmp)]
            cgtemps.trace(command, match.win(folder), match.ENV, {0x69483a64: s.entry, 0x69483a99: s.leave, cgtrace.TEMPS: s.at_unsorted, cgtrace.TEMPS_SORTED: s.at_temps, cgtrace.TEMPS_DONE: s.end})
            return obj.read_bytes() if obj.exists() else None
        finally: shutil.rmtree(folder, ignore_errors=True)
    def end(s, read, ctx, slide):
        s.at_temps_done(read, ctx, slide); s.per = getattr(s, 'per', []); s.per.append(s.P); s.P = []
def logs(a, texts):
    """[(code, relocated, passes, Function)] ; passes: [(entries [(address, id, savings, flags, name, size)], order after)]"""
    L = Log(); M = match.compile_variants(SRC, small(a), a, texts, L); n = len(L.functions) - len(texts); return [(*m, p, f) for m, p, f in zip(M, L.per[n:], L.functions[n:])]
def small(a):
    i = text.index('// FUNCTION:'); return text[:i] + '// FUNCTION: 0x%06x\n' % a + body(a)
def K(e): return key((e[1], e[2], e[3]))
if __name__ == '__main__':
    for x in sys.argv[1:]:
        a = int(x, 16); (code, rel, P, f), = logs(a, [body(a)]); print('%x: %d passes, sizes %s' % (a, len(P), [len(p[0]) for p in P])); prev = None
        for L, O in P:
            ok = [L[k][0] for k in cgtemps.shell_sort([K(e) for e in L])] == O; I = [e[0] for e in L]
            print('  sort agrees', ok, 'input==last output', prev == I, '' if prev is None else 'gone %d added %d' % (len(set(prev) - set(I)), len(set(I) - set(prev))))
            if prev:
                r = [y for y in I if y in set(prev)]; r0 = [y for y in prev if y in set(I)]; print('    rest in order', r == r0, 'added at', [n for n, y in enumerate(I) if y not in set(prev)][:40])
            prev = O
        U = [t.address for t in f.unsorted]; print('  unsorted: gone %d added %d; rest in order %s; added at %s' % (len(set(prev) - set(U)), len(set(U) - set(prev)), [y for y in U if y in set(prev)] == [y for y in prev if y in set(U)], [n for n, y in enumerate(U) if y not in set(prev)][:40]))
        print('  first list names:', ' '.join('%s@%d' % (e[4], n) for n, e in enumerate(P[0][0]) if e[4] and e[4] != 'const'))
