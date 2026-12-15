"""Random search over source variants of one function: applies 1..max spellings from a list of alternatives at a time,
compiles each combination, climbs from the best ones, and ranks by differing instructions (relocated bytes and branch
targets ignored). Finds fixes
that need two changes at once, which trying alternatives one by one (trysrc.py) misses; 100+ variants a second.
The list is a Python file that sets `toggles = [(old, [alternative, ...]), (old, [...], k), ...]`: every occurrence of
`old` inside the function is replaced, or only the k-th (from 0). Stops at the first variant with no difference;
confirm it with match.py (relocation targets aren't checked here). The source file is left untouched.
Usage: python tools/searchsrc.py <src/file.c> <hex address> <toggles.py> [variants, default 5000] [max, default 5]"""
import concurrent.futures, csv, difflib, itertools, os, pathlib, random, re, runpy, shutil, sys
sys.path.insert(0, os.path.dirname(__file__))
import capstone, pefile
import match

ROOT = match.ROOT
src, addr = pathlib.Path(sys.argv[1]).resolve(), int(sys.argv[2], 16)
toggles = runpy.run_path(sys.argv[3])['toggles']
limit = int(sys.argv[4]) if len(sys.argv) > 4 else 5000
most = int(sys.argv[5]) if len(sys.argv) > 5 else 5
pe = pefile.PE(str(ROOT / 'ghidra' / 'fr3.exe'), fast_load=True)
pe.parse_data_directories([pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_BASERELOC']])
img, base = pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
based = {base + e.rva + k for b in pe.DIRECTORY_ENTRY_BASERELOC for e in b.entries if e.type == 3 for k in range(4)}
size = next(int(r['size']) for r in csv.DictReader(open(ROOT / 'docs' / 'functions.csv')) if int(r['address'], 16) == addr)


def instructions(data, start, relocated):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    ins = list(md.disasm(data, start))
    while ins and (ins[-1].mnemonic in ('nop', 'lea', 'mov') and len(set(ins[-1].op_str.replace('[', '').replace(']', '').split(', '))) == 1):
        ins.pop()  # the compiler's no-op filler after the function
    return [i.mnemonic if i.group(capstone.CS_GRP_JUMP) or i.group(capstone.CS_GRP_CALL) else
            tuple(None if relocated(i.address + k) else i.bytes[k] for k in range(i.size)) for i in ins]


orig = instructions(img[addr - base:addr - base + size], addr, based.__contains__)
text = src.read_bytes().decode('latin-1').replace('\r\n', '\n')
start = text.index(f'// FUNCTION: 0x{addr:x}\n')
end = text.find('// FUNCTION:', start + 5)
end = len(text) if end < 0 else end
body = text[start:end]
name = match.MARK.search(body).group(2) + '_'
ids = itertools.count()


def score(variant, check=False):
    folder = src.parent / f'_search{os.getpid()}_{next(ids)}'  # same file name: its length can change the code
    folder.mkdir()
    try:
        tmp = folder / src.name
        source = re.sub(r'(?m)^#include "', '#include "../', text[:start] + variant + text[end:])  # one folder deeper
        match.write_temp(tmp, source.replace('\n', '\r\n').encode('latin-1'))
        code, relocs, publics = match.parse_obj(match.compile_c(tmp))
    except SystemExit:  # doesn't compile
        if check:
            raise
        return 9999
    finally:
        shutil.rmtree(folder, ignore_errors=True)
    fix = {o + k for o, n, *_ in relocs for k in range(n)}
    first = publics[name][1]
    last = min((o for s, o in publics.values() if s == '_TEXT' and o > first), default=len(code))
    mine = instructions(code[first:last], first, fix.__contains__)
    ops = difflib.SequenceMatcher(None, orig, mine, autojunk=False).get_opcodes()
    return sum(max(i2 - i1, j2 - j1) for op, i1, i2, j1, j2 in ops if op != 'equal')


def apply(changes):
    out = body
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


for old, *_ in toggles:
    if old not in body:
        sys.exit(f'not in the function: {old!r}')
single = [(old, alt, *k) for old, alts, *k in toggles for alt in alts]


def pick():
    """A fresh random combination, or (two times in three) one of the best so far with a change dropped or added."""
    if best and rng.random() < 0.67:
        changes = list(rng.choice(best)[1])
        if changes and rng.random() < 0.4:
            changes.pop(rng.randrange(len(changes)))
        return (changes + rng.sample(single, rng.randint(1, min(2, len(single)))))[-max(2, most):]
    return rng.sample(single, min(len(single), rng.randint(2, max(2, most))))


def main():
    global best
    print(f'{score(body, check=True)} instr unchanged', flush=True)  # stops here with the compiler's message if the file itself fails
    queue, seen, idle = [[]] + [[c] for c in single], set(), 0
    # Processes, not threads: disassembling and comparing is Python code, which threads run one at a time.
    workers = min(os.cpu_count() or 1, 61)  # 61: Windows' limit for a process pool
    with concurrent.futures.ProcessPoolExecutor(workers) as pool:
        while len(seen) < limit and idle < 200 and not (best and best[0][0] == 0):
            jobs = []
            for _ in range(min(workers * 8, limit)):
                changes = queue.pop(0) if queue else pick()
                variant = apply(changes)
                if variant is not None and variant not in seen:
                    seen.add(variant)
                    jobs.append((changes, variant))
            idle = 0 if jobs else idle + 1
            scores = pool.map(score, [v for _, v in jobs])
            best = sorted(best + [(s, c) for s, (c, _) in zip(scores, jobs)], key=lambda b: (b[0], len(b[1])))[:20]
    print(f'{len(seen)} variants')
    for s, changes in best[:5]:
        print(f'{s:4} instr')
        for old, new, *k in changes:
            print(f'       {old!r}{f" #{k[0]}" if k else ""}\n    -> {new!r}')


best, rng = [], random.Random(1)
if __name__ == '__main__':  # the worker processes import this file too
    main()
