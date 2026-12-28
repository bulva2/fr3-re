"""Find every function of the Czech exe in the international one (ghidra/fr3_int.exe, Oct 6 2004) and write docs/int/: functions.csv (with the
Czech address of each function, which is what the markers in src/ say), library.csv, library_extra.csv and imports.csv.
A function is found by its code with the relocated bytes left out, then by what calls or points to it, then by its neighbours. Functions only the international exe has come from the `// FUNCTION_INT:` markers in src/. Statuses and scores
already in docs/int/functions.csv are kept.
Usage: python tools/versionmap.py"""
import bisect, collections, concurrent.futures, csv, difflib, itertools, os, pathlib, re, struct
import capstone, pefile
import imports, match

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / 'docs' / 'int'
CALL = ('call', 'jmp')
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.skipdata = True


class Exe:
    def __init__(self, name):
        pe = pefile.PE(str(ROOT / 'ghidra' / name))
        self.pe, self.img, self.base = pe, pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
        self.relocs = {r.rva + self.base for block in pe.DIRECTORY_ENTRY_BASERELOC for r in block.entries if r.type == 3}
        code = pe.sections[0]
        self.start, self.end = self.base + code.VirtualAddress, self.base + code.VirtualAddress + code.SizeOfRawData

    def bytes(self, a, n):
        return self.img[a - self.base:a - self.base + n]

    def dword(self, a):
        return struct.unpack('<I', self.bytes(a, 4))[0]

    def links(self, a, n):
        """[(offset, target)] of the linker's 4-byte values in a function: relocations, and calls and jumps that leave it."""
        out = []
        for at, size, name, _ in md.disasm_lite(self.bytes(a, n), a):
            fixed = [k for k in range(at, at + size - 3) if k in self.relocs]
            out += [(k - a, self.dword(k)) for k in fixed]
            if size >= 5 and not fixed and (name in CALL or name[0] == 'j'):
                target = (at + size + self.dword(at + size - 4)) & 0xffffffff
                if not a <= target < a + n:
                    out.append((at + size - 4 - a, target))
        return out

    def pattern(self, a, n):
        code, out, k = self.bytes(a, n), b'', 0
        for off, _ in self.links(a, n):
            out += re.escape(code[k:off]) + b'.{4}'
            k = off + 4
        return out + re.escape(code[k:])

    def size(self, a, limit):
        """Length of the function at a, from its jumps and switch tables."""
        last = a
        for at, size, name, ops in md.disasm_lite(self.bytes(a, limit - a), a):
            if name[0] == 'j' and re.fullmatch(r'0x[0-9a-f]+', ops):
                if at < int(ops, 16) < limit:
                    last = max(last, int(ops, 16))
            table = name == 'jmp' and re.search(r'\[.* \+ (0x[0-9a-f]+)\]', ops)
            if table:
                t = int(table[1], 16)
                while t in self.relocs and a <= self.dword(t) < limit:
                    last, t = max(last, self.dword(t)), t + 4
            if name in ('ret', 'jmp') and at + size > last:
                return at + size - a
        return limit - a

    def between(self, a, end):
        """[(address, size)] of the functions between a and end, without the padding and jump tables around them."""
        out = []
        while a < end:
            _, n, name, ops = next(md.disasm_lite(self.bytes(a, 16), a))
            if a in self.relocs or self.img[a - self.base] == 0 or name == 'nop' or re.fullmatch(r'(\w+), \[?\1\]?', ops) and name in ('mov', 'lea'):
                a += 4 if a in self.relocs else 1 if self.img[a - self.base] == 0 else n
                continue
            n = self.size(a, end)
            out.append((a, n))
            a += n
        return out

    def shape(self, a, n):
        return [f'{name} {re.sub("0x[0-9a-f]{4,}", "A", ops)}' for _, _, name, ops in md.disasm_lite(self.bytes(a, n), a)]


def align(old, new):
    """Pair the functions of the two exes in one gap, in order, so that the pairs are as alike as possible: {Czech: international}."""
    if len(old) == len(new):
        return {a: b for (a, _), (b, _) in zip(old, new)}
    a, b = [CZ.shape(*f) for f in old], [INT.shape(*f) for f in new]
    best = {(i, j): (0, ()) for i in range(len(a) + 1) for j in range(len(b) + 1) if not i or not j}
    for i, j in itertools.product(range(1, len(a) + 1), range(1, len(b) + 1)):
        alike = difflib.SequenceMatcher(None, a[i - 1], b[j - 1], False).ratio()
        score, pairs = best[i - 1, j - 1]
        best[i, j] = max(best[i - 1, j], best[i, j - 1], (score + alike, pairs + ((i - 1, j - 1),)) if alike > 0.4 else (0, ()), key=lambda x: x[0])
    return {old[i][0]: new[j][0] for i, j in best[len(a), len(b)][1]}


def rows(path):
    return list(csv.DictReader(open(path))) if path.exists() else []


def search(f):
    return f[0], [m.start() + INT.start for m in re.compile(b'(?=' + CZ.pattern(*f) + b')', re.S).finditer(INT_CODE)] if f[1] >= 14 else []


CZ, INT = Exe('fr3.exe'), Exe('fr3_int.exe')
INT_CODE = INT.bytes(INT.start, INT.end - INT.start)


def main():
    functions = sorted((int(r['address'], 16), int(r['size']), r['name'], r['status']) for r in rows(ROOT / 'docs' / 'functions.csv'))
    size = {a: n for a, n, *_ in functions}
    with concurrent.futures.ProcessPoolExecutor(max(1, min(8, (os.cpu_count() or 1) - 2))) as pool:
        found = dict(pool.map(search, [f[:2] for f in functions], chunksize=60))
    where, same = {}, set()
    single = collections.Counter(v[0] for v in found.values() if len(v) == 1)
    for a, v in found.items():
        if len(v) == 1 and single[v[0]] == 1:
            where[a] = v[0]
            same.add(a)

    # everything the found functions refer to: calls give functions, relocations functions and data
    votes, done, taken = collections.defaultdict(collections.Counter), set(), set(where.values())
    while True:
        for a in same - done:
            for (_, x), (_, y) in zip(CZ.links(a, size[a]), INT.links(where[a], size[a])):
                votes[x][y] += 1
        done |= same
        new = {}
        for a, n, *_ in functions:
            if a not in where and votes.get(a):
                new[a] = votes[a].most_common(1)[0][0]
        order = [a for a, *_ in functions]
        for step in (1, -1):  # the same code at the same distance from a found neighbour, give or take the padding
            for before, a in zip(order[::step], order[::step][1:]):
                if a in where or a in new or before not in where:
                    continue
                guess, code = where[before] + a - before, re.compile(CZ.pattern(a, size[a]), re.S)
                spot = next((guess + d for d in (0, -16, 16, -32, 32, -48, 48) if code.match(INT.img, guess + d - INT.base)
                             and guess + d not in taken), None)
                if spot:
                    new[a] = spot
        new = {a: b for a, b in new.items() if INT.start <= b < INT.end and b not in taken}
        if not new:
            break
        for a, b in new.items():
            if b in taken:
                continue
            where[a] = b
            taken.add(b)
            if re.compile(CZ.pattern(a, size[a]), re.S).match(INT.img, b - INT.base):
                same.add(a)

    # what is left: the functions that changed. They keep their order between two found ones
    library_start = min(f[0] for f in functions if f[3] == 'library')
    order, extra, k = [a for a, *_ in functions], [], 0
    while k < len(order):
        n = k
        while n < len(order) and order[n] not in where:
            n += 1
        a, b = where[order[k - 1]], where[order[n]] if n < len(order) else INT.end
        if k and a < b:
            missing = [(x, size[x]) for x in order[k:n]]
            there = [f for f in INT.between(a + (size[order[k - 1]] if order[k - 1] in same else INT.size(a, b)), b) if f[0] not in taken]
            pairs = align(missing, there)
            where.update(pairs)
            if order[k - 1] < library_start:
                known = [CZ.shape(*f) for f in CZ.between(order[k - 1], order[n])]  # code that functions.csv does not list
                extra += [f for f in there if f[0] not in pairs.values() and INT.shape(*f) not in known]
        k = n + 1

    # any other address: as far from the next known one on both sides as in the Czech exe. Where the two disagree, the code decides
    known = sorted({x: v.most_common(1)[0][0] for x, v in votes.items() if v} | where)
    def nearest(a):
        k = bisect.bisect(known, a)
        spots = {a + (where.get(x) or votes[x].most_common(1)[0][0]) - x for x in known[max(0, k - 1):k + 1]}
        if len(spots) > 1 and a < CZ.end:
            spots = {b for b in spots if re.compile(CZ.pattern(a, 24), re.S).match(INT.img, b - INT.base)}
        return spots.pop() if len(spots) == 1 else None

    starts = sorted(where.values()) + [INT.end]
    limit = lambda b: starts[bisect.bisect(starts, b)]
    old = {r['czech']: r for r in rows(OUT / 'functions.csv')}
    OUT.mkdir(exist_ok=True)
    own = [(int(a, 16), name) for p in sorted((ROOT / 'src').rglob('*.c')) if not p.parent.name.startswith('_tmp')
           for a, name in match.MARK_INT.findall(p.read_text(errors='replace'))]
    before = {r['address']: r for r in rows(OUT / 'functions.csv')}
    with open(OUT / 'functions.csv', 'w', newline='') as f:
        w = csv.writer(f)
        w.writerow(['address', 'size', 'name', 'status', 'score', 'czech'])
        for b, a, n, name, status in sorted([(where[f[0]], *f) for f in functions if f[0] in where] + [(b, 0, 0, name, '') for b, name in own]):
            if not a:  # only the international exe has it
                r = before.get(f'0x{b:08x}', {})
                w.writerow([f'0x{b:08x}', INT.size(b, limit(b)), name, r.get('status', 'todo'), r.get('score', ''), ''])
                continue
            r = old.get(f'0x{a:08x}', {})
            w.writerow([f'0x{b:08x}', n if a in same else INT.size(b, limit(b)), name, 'library' if status == 'library' else r.get('status', 'todo'),
                        r.get('score', ''), f'0x{a:08x}'])

    place = lambda a: where.get(a) or (votes[a].most_common(1)[0][0] if votes[a] else nearest(a))
    for name in ('library.csv', 'library_extra.csv'):
        source, lost = rows(ROOT / 'docs' / name), []
        with open(OUT / name, 'w', newline='') as f:
            w = csv.writer(f)
            w.writerow(['address', 'name', 'module'])
            for r in source:
                a = int(r['address'], 16)
                if place(a):
                    w.writerow([f'0x{place(a):08x}', r['name'], r['module']])
                else:
                    lost.append(r['name'])
        if lost:
            print(f'{name}: not found: {", ".join(lost)}')

    imports.write(INT.pe, OUT / 'imports.csv')
    missing = [f for f in functions if f[0] not in where]
    print(f'{len(where)} of {len(functions)} functions found, {len(same)} with the same code')
    for a, n, name, _ in missing:
        print(f'  0x{a:x} {n:5} {name} not found')
    for a, n in extra:
        print(f'  0x{a:x} {n:5} only in the international exe')
    game = [a for a, _, _, status in functions if a in where and status != 'library']
    print('Out of order:', [f'0x{b:x}' for a, b in zip(game, game[1:]) if where[a] > where[b]])
    ends = [f[0] for f in functions] + [CZ.end]
    wrong = [f'0x{a:x} {CZ.size(a, ends[i + 1])}/{n}' for i, (a, n, _, s) in enumerate(functions) if s != 'library' and CZ.size(a, ends[i + 1]) != n]
    print(f'Check of the sizes on the Czech exe: {len(wrong)} wrong', wrong[:12])


if __name__ == '__main__':
    main()
