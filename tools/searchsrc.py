"""Random search over source variants of one function: applies 1..max spellings from a list of alternatives at a time,
compiles each combination, climbs from the best ones, and ranks by differing instructions (relocated bytes and branch
targets ignored). Finds fixes
that need two changes at once, which trying alternatives one by one (trysrc.py) misses; a few thousand variants a second.
The list is a Python file that sets `toggles = [(old, [alternative, ...]), (old, [...], k), ...]`: every occurrence of
`old` inside the function is replaced, or only the k-th (from 0). Stops at the first variant with no difference;
confirm it with match.py (relocation targets aren't checked here). The source file is left untouched.
Instead of toggles the Python file can set `variants = {label: function text, ...}` (`OLD` is the current text, from the
line after the marker): all of them are tried, once each.
`auto` instead of a file takes the toggles from tools/autotoggles.py: equivalent spellings found in the text. A file can add
them to its own with `toggles += auto(OLD)`.
Environment: NOSLOTS=1 counts every [ebp-x] as equal, TOP=n prints n variants, RANGE=<from>-<to> (hex, the original's
addresses) counts only the differences in that part, so two open spots of one function can be searched separately.
Usage: python tools/searchsrc.py <src/file.c> <hex address> <toggles.py|auto> [variants, default 100000] [max, default 5] [--int]
--int: compares with the international exe; the address (and RANGE) is its own."""
import re
import concurrent.futures, difflib, functools, os, pathlib, random, runpy, sys
sys.path.insert(0, os.path.dirname(__file__))
import capstone, pefile
import autotoggles, jobs as progress, match

if os.name == 'nt' and os.environ.get('FR3_NO_WINDOW'):
    # pythonw has no console; without this every ProcessPoolExecutor worker pops up its own console window.
    import _winapi
    _create_process = _winapi.CreateProcess
    def _hidden_create_process(*args):
        args = list(args)
        if len(args) > 5:
            args[5] = (args[5] or 0) | 0x08000000  # CREATE_NO_WINDOW
        return _create_process(*args)
    _winapi.CreateProcess = _hidden_create_process

src, addr = pathlib.Path(sys.argv[1]).resolve(), int(sys.argv[2], 16)
limit = int(sys.argv[4]) if len(sys.argv) > 4 else 100000
most = int(sys.argv[5]) if len(sys.argv) > 5 else 5
pe = pefile.PE(str(match.ORIGINAL), fast_load=True)
pe.parse_data_directories([pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_BASERELOC']])
img, base = pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
based = {base + e.rva + k for b in pe.DIRECTORY_ENTRY_BASERELOC for e in b.entries if e.type == 3 for k in range(4)}
text = src.read_bytes().decode('latin-1').replace('\r\n', '\n')
row, marked = match.find_function(text, addr)
size = int(row['size'])


def instructions(data, start, relocated):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    ins = list(md.disasm(data, start))
    while ins and (ins[-1].mnemonic in ('nop', 'lea', 'mov') and len(set(ins[-1].op_str.replace('[', '').replace(']', '').split(', '))) == 1):
        ins.pop()  # the compiler's no-op filler after the function
    if os.environ.get('NOSLOTS'):  # count every [ebp - x] as the same slot; NOSLOTS=<n> (hex) only those from [ebp - n] on
        near = int(os.environ['NOSLOTS'], 16)
        return [i.mnemonic if i.group(capstone.CS_GRP_JUMP) or i.group(capstone.CS_GRP_CALL) else
                re.sub(r'ebp - (\w+)', lambda m: 'slot' if int(m[1], 0) >= near else m[0], f'{i.mnemonic} {i.op_str}') if '[ebp - ' in i.op_str else
                tuple(None if relocated(i.address + k) else i.bytes[k] for k in range(i.size)) for i in ins]
    return [i.mnemonic if i.group(capstone.CS_GRP_JUMP) or i.group(capstone.CS_GRP_CALL) else
            tuple(None if relocated(i.address + k) else i.bytes[k] for k in range(i.size)) for i in ins]


orig = instructions(img[addr - base:addr - base + size], addr, based.__contains__)
first, last = 0, len(orig)
if os.environ.get('RANGE'):  # RANGE=<from>-<to> (hex addresses): count only the differences in that part of the original
    a, b = (int(x, 16) for x in os.environ['RANGE'].split('-'))
    starts = [i.address for i in capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32).disasm(img[addr - base:addr - base + size], addr)]
    first, last = sum(x < a for x in starts), sum(x < b for x in starts)
start = text.index(f'// FUNCTION: 0x{marked:x}\n')
end = text.find('// FUNCTION:', start + 5)
end = len(text) if end < 0 else end
body = text[start:end]
marker, OLD = body.split('\n', 1)
listed = {'toggles': autotoggles.toggles(OLD)} if sys.argv[3] == 'auto' else runpy.run_path(sys.argv[3], {'OLD': OLD, 'auto': autotoggles.toggles})
toggles, variants = listed.get('toggles', []), listed.get('variants')


@functools.lru_cache(None)  # most spellings give code already seen
def difference(code, relocated):
    ops = difflib.SequenceMatcher(None, orig, instructions(code, 0, relocated.__contains__), autojunk=False).get_opcodes()
    return sum(max(i2 - i1, j2 - j1) for op, i1, i2, j1, j2 in ops
               if op != 'equal' and i2 >= first and i1 < last)


def score(functions):
    return [9999 if made is None else difference(*made) for made in match.compile_variants(src, text, marked, functions)]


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


BATCH = 100  # variants in one file; 25 took twice as long (starting the compiler costs more than compiling)


def scores(pool, functions):
    out = []
    for part in pool.map(score, [functions[n:n + BATCH] for n in range(0, len(functions), BATCH)]):
        out += part
        progress.step(len(part))
    return out


def main():
    global best
    print(f'{score([body])[0]} instr unchanged', flush=True)
    # Processes, not threads: disassembling and comparing is Python code, which threads run one at a time.
    workers = min(match.WORKERS, 61)  # 61: Windows' limit for a process pool
    progress.start(len(variants) if variants else limit)
    with concurrent.futures.ProcessPoolExecutor(workers) as pool:
        if variants:
            found = scores(pool, [f'{marker}\n{v}' for v in variants.values()])
            progress.finish()
            for s, label in sorted(zip(found, variants), key=lambda x: x[0])[:int(os.environ.get('TOP', 20))]:
                print(f'{s:4} instr  {label}')
            return
        queue, seen, idle = [[]] + [[c] for c in single], set(), 0
        while len(seen) < limit and idle < 200 and not (best and best[0][0] == 0):
            jobs = []
            for _ in range(min(workers * 50, limit)):
                changes = queue.pop(0) if queue else pick()
                variant = apply(changes)
                if variant is not None and variant not in seen:
                    seen.add(variant)
                    jobs.append((changes, variant))
            idle = 0 if jobs else idle + 1
            best += [(s, c) for s, (c, _) in zip(scores(pool, [v for _, v in jobs]), jobs)]
            rng.shuffle(best)  # equally good ones take turns, so the climb can drift sideways
            best = sorted(best, key=lambda b: b[0])[:60]
    progress.finish()
    print(f'{len(seen)} variants')
    for s, changes in sorted(best, key=lambda b: (b[0], len(b[1])))[:5]:
        print(f'{s:4} instr')
        for old, new, *k in changes:
            print(f'       {old!r}{f" #{k[0]}" if k else ""}\n    -> {new!r}')


best, rng = [], random.Random(int(os.environ.get('FR3_SEARCH_SEED', '1')))
if __name__ == '__main__':  # the worker processes import this file too
    main()
