"""Where every object's data lies in the original, in link order: the linker places CONST, CONST2, _DATA and _BSS object by object,
so a gap belongs to one of the objects between its two neighbours, and an overlap is a variable in the wrong file.
Usage: python tools/datamap.py [segment]          ranges, gaps and overlaps"""
import csv, sys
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
    files, _ = ranges()
    for segment in sys.argv[1:] or SEGMENTS:
        print(segment)
        end = 0
        for first, src, segs in files:
            if segment not in segs:
                continue
            a, n = segs[segment]
            if a is None:
                print(f'{"?":>8}          {n:7x}  {src} (not placed)')
                continue
            note = f'gap {a - end:x}' if a - end > 7 else f'OVERLAP {end - a:x}' if a < end else ''
            print(f'{a:08x}-{a + n:08x} {n:7x}  {src} {note}')
            end = a + n


if __name__ == '__main__':
    main()
