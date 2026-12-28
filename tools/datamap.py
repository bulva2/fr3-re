"""Where every object's data lies in the original, in link order: the linker places CONST, CONST2, _DATA and _BSS object by object,
so a variable no file owns belongs to one of the objects between its two neighbours.
Usage: python tools/datamap.py                    one line per variable of link/globals.c with the objects that can own it
       python tools/datamap.py <segment>          the whole segment: ranges, gaps and overlaps"""
import csv, re, sys
import pefile
import match

SEGMENTS = ('CONST', 'CONST2', '_DATA', '_BSS')


def ranges():
    """[(first function, source, {segment: (address, size)})] in link order, and {name: address}."""
    pe = pefile.PE(str(match.ROOT / 'ghidra' / 'fr3.exe'))
    img, base = pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
    syms = match.Symbols()
    for r in csv.DictReader(open(match.ROOT / 'docs' / 'symbols.csv')):
        syms.known(r['name'], int(r['address'], 16), r['first seen'], r['kind'], True)
    files = [f for f in (match.ROOT / 'src').rglob('*.c') if not f.parent.name.startswith('_tmp')]
    out = []
    for src, obj in zip(files, match.parallel(match.compile_c, files)):
        text = src.read_text(errors='replace')
        marks = match.MARK.findall(text)
        if not marks:
            continue
        code, relocs, publics = match.parse_obj(obj)
        segments = dict(match.parse_obj.segments)
        sizes = segment_sizes(obj)
        match.check_relocs(src, code, relocs, publics, match.text_start(text, publics), img, base, syms)
        placed = match.check_relocs.seg_base
        out.append((int(marks[0][0], 16), src.relative_to(match.ROOT).as_posix(),
                    {s: (placed.get(s), sizes[s]) for s in SEGMENTS if sizes.get(s)}))
    return sorted(out), {n: a for n, a in syms.addr.items()}


def segment_sizes(obj):
    """Segment sizes from the object's SEGDEF records (_BSS has no data)."""
    names, sizes, i = [''], {}, 0
    while i < len(obj):
        kind, length = obj[i], int.from_bytes(obj[i + 1:i + 3], 'little')
        body = obj[i + 3:i + 2 + length]
        if kind in (0x96, 0xca):
            k = 0
            while k < len(body):
                names.append(body[k + 1:k + 1 + body[k]].decode('latin1'))
                k += 1 + body[k]
        elif kind in (0x98, 0x99):
            wide = 4 if kind & 1 else 2
            k = 1 + (3 if body[0] >> 5 == 0 else 0)
            size = int.from_bytes(body[k:k + wide], 'little')
            index = body[k + wide]
            if index & 0x80:
                index = (index & 0x7f) << 8 | body[k + wide + 1]
            sizes[names[index]] = size
        i += 3 + length
    return sizes


def main():
    files, addr = ranges()
    if len(sys.argv) > 1:
        end = 0
        for first, src, segs in files:
            if sys.argv[1] not in segs:
                continue
            a, n = segs[sys.argv[1]]
            if a is None:
                print(f'{"?":>8}          {n:7x}  {src} (not placed)')
                continue
            note = f'gap {a - end:x}' if a - end > 7 else f'OVERLAP {end - a:x}' if a < end else ''
            print(f'{a:08x}-{a + n:08x} {n:7x}  {src} {note}')
            end = a + n
        return
    text = (match.ROOT / 'link' / 'globals.c').read_text()
    names = re.findall(r'(?m)^(?!extern)(?:[\w ]+[ *]|\} )(\w+)(?:\[\w*\])?(?: =|;)', text)
    for name in sorted(names, key=lambda n: addr.get('_' + n, 0)):
        a = addr.get('_' + name)
        if a is None:
            print('no address:', name)
            continue
        hits = []
        for seg in ('_DATA', '_BSS'):
            placed = [(k, s[seg]) for k, (_, _, s) in enumerate(files) if s.get(seg, (None,))[0]]
            before = [(k, p) for k, p in placed if p[0] <= a]
            after = [(k, p) for k, p in placed if p[0] > a]
            if before and after:
                k, (b, n) = max(before, key=lambda x: x[1][0])
                j, (c, _) = min(after, key=lambda x: x[1][0])
                hits.append((seg, k, b + n, j, c))
        if not hits:
            print(f"{a:08x} {name:28} before the first or after the last placed object")
            continue
        seg, k, b, j, c = hits[0] if a < 0x59b600 or len(hits) == 1 else hits[-1]
        print(f'{a:08x} {name:28} gap {b:x}-{c:x}  [{k}] {files[k][1]} .. [{j}] {files[j][1]} ({j - k - 1} between)')


if __name__ == '__main__':
    main()
