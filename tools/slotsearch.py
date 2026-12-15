"""Find the declaration order that puts a function's locals on the original's stack slots. Use it when only `[ebp - x]`
offsets differ: it swaps and moves the function's local declarations (the first run of lines before its first blank line
that end in `;`), climbing by the number of slots that land elsewhere (slotscore.py's count), and rewrites the file when all
of them are right. Declarations with an initialiser stay in their own order, since that order is code.
Usage: python tools/slotsearch.py <src/file.c> <hex address> [seconds, default 120]"""
import collections, concurrent.futures, difflib, pathlib, random, re, sys, time
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import csv
import capstone, pefile
import jobs as progress, match

ROOT = match.ROOT
src, addr = pathlib.Path(sys.argv[1]).resolve(), int(sys.argv[2], 16)
limit = float(sys.argv[3]) if len(sys.argv) > 3 else 120
text = src.read_bytes().decode('latin-1').replace('\r\n', '\n')
img = pefile.PE(str(ROOT / 'ghidra' / 'fr3.exe'), fast_load=True).get_memory_mapped_image()
size = next(int(r['size']) for r in csv.DictReader(open(ROOT / 'docs' / 'functions.csv')) if int(r['address'], 16) == addr)
EBP = re.compile(r'ebp (?:\+ \w+\*\d )?([-+]) (0x[0-9a-f]+|\d+)')


def instructions(code):
    """[(shape without stack offsets and addresses, [stack offsets])] of some code."""
    out = []
    for i in capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32).disasm(bytes(code), 0):
        s = f'{i.mnemonic} {i.op_str}'
        offsets = [int(v, 0) * (1 if sign == '+' else -1) for sign, v in EBP.findall(s)]
        branch = i.mnemonic[0] == 'j' or i.mnemonic == 'call' and 'ptr' not in s
        s = i.mnemonic if branch else re.sub(r'(?<=\[)0x[0-9a-f]+|(?<=\+ )0x[0-9a-f]{5,}|\b0x[0-9a-f]{5,}', 'A', EBP.sub('ebp', s))
        # A relocated address is 0 in our object.
        out.append((re.sub(r'\[0\]', '[A]', re.sub(r'\*4( \+ A)?\]', '*4]', s)), offsets))
    return out


original = instructions(img[addr - 0x400000:addr - 0x400000 + size])


def score(functions):
    """(instructions of another shape, slots elsewhere) per function text."""
    out = []
    for result in match.compile_variants(src, text, addr, functions):
        if result is None:
            out.append((9999, 9999))
            continue
        mine = instructions(result[0])[:len(original) + 40]
        maps, same = collections.defaultdict(collections.Counter), 0
        blocks = difflib.SequenceMatcher(None, [s for s, _ in original], [s for s, _ in mine], autojunk=False).get_matching_blocks()
        for b in blocks:
            same += b.size
            for k in range(b.size):
                for o, n in zip(original[b.a + k][1], mine[b.b + k][1]):
                    maps[o][n] += 1
        out.append((len(original) - same, sum(m.most_common(1)[0][0] != o for o, m in maps.items())))
    return out


def main():
    part = match.split_function(text, addr)[1]
    head = re.search(r'^\{\n((?:\t[^\n]*;\n)+)', part, re.M)
    lines = head[1].splitlines(True)
    fixed = [l for l in lines if '=' in l]

    def build(order):
        left = iter(fixed)  # initialised ones keep their order among themselves
        body = ''.join(next(left) if '=' in l else l for l in order)
        return part[:head.start(1)] + body + part[head.end(1):]

    rng, seen = random.Random(1), {}
    workers = min(match.WORKERS, 61)
    start = time.time()
    progress.start(int(limit))
    with concurrent.futures.ProcessPoolExecutor(workers) as pool:
        def evaluate(orders):
            new = [o for o in dict.fromkeys(orders) if o not in seen]
            chunks = [new[n:n + 25] for n in range(0, len(new), 25)]
            for chunk, scores in zip(chunks, pool.map(score, [[build(o) for o in c] for c in chunks])):
                seen.update(zip(chunk, scores))
            return new

        current = best = tuple(lines)
        evaluate([current])
        print('start: %d shapes, %d slots' % seen[current], flush=True)
        while seen[best] != (0, 0) and time.time() - start < limit:
            near = []
            for a in range(len(lines)):
                for b in range(len(lines)):
                    o = list(current)
                    if a < b:
                        o[a], o[b] = o[b], o[a]
                    else:
                        o.insert(b, o.pop(a))
                    near.append(tuple(o))
            new = evaluate(near)
            if not new:  # everything around is known: kick
                o = list(best)
                for _ in range(3):
                    a, b = rng.sample(range(len(o)), 2)
                    o[a], o[b] = o[b], o[a]
                current = tuple(o)
                evaluate([current])
                continue
            current = min(new, key=lambda o: (sum(seen[o]), rng.random()))
            if sum(seen[current]) < sum(seen[best]):
                best = current
                print('%d shapes, %d slots' % seen[best], flush=True)
            progress.step(0)
    progress.finish()
    print(f'{len(seen)} orders, {time.time() - start:.0f} s')
    print(''.join(l for l in build(best)[head.start(1):head.start(1) + len(head[1])]))
    if seen[best] == (0, 0):
        src.write_bytes(text.replace(part, build(best)).replace('\n', '\r\n').encode('latin-1'))
        print('written')


if __name__ == '__main__':  # the worker processes import this file too
    main()
