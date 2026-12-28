"""Print decompilation progress from docs/functions.csv and draw the README chart docs/progress/files.svg.
status: todo (no source), matching (compiles to the original bytes), nonmatching (source exists, bytes differ),
library (Watcom runtime, located by tools/libsyms.py; not counted, like mafia-re leaves out the C runtime).
Bar = matching bytes / all bytes. Implemented = functions with source.
Exact = byte-exact share of implemented bytes: a function counts only when it matches completely, weighted by size.
Average = mean per-function score over implemented functions (score column, written by match.py: 100 for a match,
reccmp-style instruction similarity otherwise), like mafia-re's Accuracy: partial credit, every function equal.
Also rewrites the Functions/Matching/Source columns of docs/file-map.md (nobody edits those by hand; Source is found
by `// FUNCTION:` markers, as tools/filemap_ranges.py does).
The chart: overall bar and stat tiles, code objects as squares grouped by subsystem, one bar per group and per object
still in progress.
A second chart, docs/progress/int.svg, has the files that differ in the international version (docs/int/files.csv)."""
import collections, csv, pathlib, re

ROOT = pathlib.Path(__file__).resolve().parent.parent
allrows = list(csv.DictReader(open(ROOT / 'docs' / 'functions.csv')))
rows = [r for r in allrows if r['status'] != 'library']
print(f"library      {len(allrows) - len(rows):5} functions  (Watcom runtime, not counted)")
size = collections.Counter()
count = collections.Counter(r['status'] for r in rows)
for r in rows:
    size[r['status']] += int(r['size'])
total = sum(size.values())
for status in sorted(count):
    print(f'{status:12} {count[status]:5} functions  {size[status]:8} bytes  {100 * size[status] / total:5.1f}%')

impl_n = count['matching'] + count['nonmatching']
impl_b = size['matching'] + size['nonmatching']
done = 100 * size['matching'] / total
acc = 100 * size['matching'] / impl_b if impl_b else 0
scores = [float(r.get('score') or 0) for r in rows if r['status'] in ('matching', 'nonmatching')]
avg = sum(scores) / len(scores) if scores else 0
print(f'exact {acc:.2f}% of implemented bytes, average {avg:.2f}% per function')

# Per object (file-map.md ranges): function count and how many match.
fmap = ROOT / 'docs' / 'file-map.md'
fm = fmap.read_bytes().decode()
by_addr = sorted((int(r['address'], 16), r['status'], int(r['size'])) for r in allrows)
source = {}
for p in sorted(f for f in (ROOT / 'src').rglob('*.c') if not f.parent.name.startswith('_tmp') and 'int' not in f.relative_to(ROOT / 'src').parts[:1]):
    for a in re.findall(r'// FUNCTION: 0x([0-9a-fA-F]+)', p.read_text(errors='replace')):
        source[int(a, 16)] = p.relative_to(ROOT / 'src').as_posix()
# (number, functions, matching, library, source, nonmatching, bytes, matching bytes, nonmatching bytes);
# functions and the byte columns leave out library functions (two CRT-tail objects mix both).
objects = []
def object_row(m):
    lo, hi = int(m[2], 16), int(m[3], 16)
    fns = [(s, b) for a, s, b in by_addr if lo <= a < hi]
    src = ', '.join(sorted({source[a] for a, _, _ in by_addr if lo <= a < hi and a in source}))
    st = [s for s, _ in fns]
    ok = st.count('matching')
    code = [(s, b) for s, b in fns if s != 'library']
    objects.append((m[1], len(code), ok, not code, src, st.count('nonmatching'),
                    sum(b for _, b in code), sum(b for s, b in code if s == 'matching'),
                    sum(b for s, b in code if s == 'nonmatching')))
    return f'| {m[1]} | `{m[2]}-{m[3]}` | {len(st)} | {ok or ''} |{m[4]}| {src} |'
fm = re.sub(r'^\| (\d+[a-z]?) \| `([0-9a-f]+)-([0-9a-f]+)` \| \d+ \| \d* \|(.*)\| [^|]* \|(?=\r?$)', object_row, fm, flags=re.M)
fmap.write_bytes(fm.encode())
code_objects = [o for o in objects if not o[3]]
complete = sum(1 for o in code_objects if o[2] == o[1])

started = [o for o in code_objects if o[4]]
print(f'objects      {complete} of {len(code_objects)} complete, {len(started)} with source')

# Subsystems: link-order ranges of object numbers.
from xml.sax.saxutils import escape
GROUPS = [  # (name, [(first, last object), ...]); a re-run of filemap_ranges.py that renumbers objects must update this
    ('System & Platform', [(1, 6), (19, 39)]),
    ('zlib 1.1.3', [(7, 18)]),
    ('Graphics (modules5)', [(40, 86)]),
    ('Misc (modules5)', [(87, 94)]),
    ('Network (modules5)', [(95, 104)]),
    ('3D Engine (modules5)', [(105, 135)]),
    ('Track & Effects (modules5)', [(136, 156)]),
    ('Sound (modules5)', [(157, 165)]),
    ('Input (modules5)', [(166, 174)]),
    ('UI Engine (modules5)', [(175, 247)]),
    ('Game Core & Flow (fr3)', [(248, 265)]),
    ('Game UI & Screens (fr3)', [(266, 326)]),
    ('Entities (fr3)', [(327, 501)]),
    ('Fader, Saves & Misc (fr3)', [(502, 513)]),
    ('Physics (fr3)', [(514, 522)]),
    ('App3D & AppSound (fr3)', [(523, 539)]),
    ('Database (fr3)', [(540, 555)]),
    ('Renderer, Race, AI Track, HUD', [(556, 563)]),  # objects from 564 on are the runtime library, not counted
]
groups = [(name, [o for o in code_objects if any(lo <= int(o[0].rstrip("abcdefgh")) <= hi for lo, hi in spans)]) for name, spans in GROUPS]
placed = collections.Counter(o[0] for _, objs in groups for o in objs)
bad = sorted(o[0] for o in code_objects if placed[o[0]] != 1)
assert not bad, f'objects in no group or several: {bad} (update GROUPS in tools/progress.py)'
assert sum(o[6] for o in code_objects) == total and sum(o[7] for o in code_objects) == size['matching'], \
    'file-map.md ranges miss functions that functions.csv counts'

def state(o):
    return 'done' if o[2] == o[1] else 'part' if o[4] or o[2] else 'track'
classes = collections.Counter(state(o) for o in code_objects)
in_progress = [o for o in code_objects if (o[4] and o[2] < o[1]) or o[5]]

STYLE = '''<style>
  .card { fill: #ffffff; stroke: #d0d7de; }
  .track { fill: #eaeef2; }
  .done { fill: #1a7f37; }
  .part { fill: #bf8700; }
  .tile { fill: #f6f8fa; }
  text { font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Helvetica, Arial, sans-serif; fill: #1f2328; font-variant-numeric: tabular-nums; }
  .muted { fill: #59636e; }
  @media (prefers-color-scheme: dark) {
    .card { fill: #0d1117; stroke: #3d444d; }
    .track { fill: #262c36; }
    .done { fill: #3fb950; }
    .part { fill: #d29922; }
    .tile { fill: #151b23; }
    text { fill: #f0f6fc; }
    .muted { fill: #9198a1; }
  }
</style>'''
W, CELL, GRID_X = 900, 14, 260
COLS = (W - 24 - GRID_X) // CELL
HEAD = 198  # overall bar and stat tiles above the grid
y = HEAD
grid = []
for name, objs in groups:
    grid.append(f'<text class="muted" x="24" y="{y + 10}" font-size="12">{escape(name)}</text>')
    for i, o in enumerate(objs):
        num, n, ok, _, source = o[:5]
        x, cy = GRID_X + (i % COLS) * CELL, y + (i // COLS) * CELL
        grid.append(f'<rect class="{state(o)}" x="{x}" y="{cy}" width="{CELL - 3}" height="{CELL - 3}" rx="2"><title>#{num} {escape(source or "no source")}: {ok} / {n} ({o[6]:,} B)</title></rect>')
    y += -(-len(objs) // COLS) * CELL + 6
bars_top = y + 30
list_top = bars_top + 22 * len(groups) + 36
height = list_top + 22 * len(in_progress) + 20
TILE_W = (W - 48 - 3 * 12) / 4
tiles = '\n'.join(
    f'<rect class="tile" x="{24 + k * (TILE_W + 12):.1f}" y="92" width="{TILE_W:.1f}" height="60" rx="6"/>'
    f'<text class="muted" x="{40 + k * (TILE_W + 12):.1f}" y="114" font-size="12">{label}</text>'
    f'<text x="{40 + k * (TILE_W + 12):.1f}" y="140" font-size="18" font-weight="600">{value}</text>'
    for k, (label, value) in enumerate([
        ('Implemented', f'{100 * impl_n / len(rows):.2f}% <tspan class="muted" font-size="12" font-weight="400">{impl_n:,} / {len(rows):,} fn</tspan>'),
        ('Accuracy, exact (bytes)', f'{acc:.2f}%'),
        ('Accuracy, average (per fn)', f'{avg:.2f}%'),
        ('Object files complete', f'{complete:,} <tspan class="muted" font-size="12" font-weight="400">/ {len(code_objects):,}</tspan>'),
    ]))
parts = [f'''<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{height}" viewBox="0 0 {W} {height}" role="img" aria-label="fr3.exe: {done:.2f}% decompiled, {complete} of {len(code_objects)} object files complete">
{STYLE}
<rect class="card" x="4.5" y="4.5" width="{W - 9}" height="{height - 9}" rx="6"/>
<text x="24" y="46" font-size="22" font-weight="600">fr3.exe</text>
<text class="muted" x="112" y="46" font-size="13">matching bytes with 💚 in total:</text>
<text x="{W - 24}" y="46" font-size="22" font-weight="600" text-anchor="end">{done:.2f}%</text>
<rect class="track" x="24" y="60" width="{W - 48}" height="12" rx="6"/>
<rect class="done" x="24" y="60" width="{(W - 48) * done / 100 and max((W - 48) * done / 100, 12):.2f}" height="12" rx="6"/>
{tiles}
<text x="24" y="{HEAD - 14}" font-size="14" font-weight="600">Object files</text>
<text x="{W - 24}" y="{HEAD - 14}" font-size="12" text-anchor="end"><tspan class="done">■</tspan> complete {classes['done']}   <tspan class="part">■</tspan> in progress {classes['part']}   <tspan class="track">■</tspan> not started {classes['track']}</text>'''] + grid

def stacked(x, y, w, part_of):  # stacked: matching bytes, then nonmatching bytes, on a track
    out = [f'<rect class="track" x="{x}" y="{y}" width="{w}" height="10" rx="5"/>']
    for cls, frac in reversed(part_of):  # widest (matching + nonmatching) first, matching drawn over it
        if frac:
            out.append(f'<rect class="{cls}" x="{x}" y="{y}" width="{max(w * frac, 10):.1f}" height="10" rx="5"/>')
    return out

BAR_X, BAR_W = 520, 270
parts.append(f'<text x="24" y="{bars_top - 12}" font-size="14" font-weight="600">Subsystems</text>')
parts.append(f'<text class="muted" x="{W - 24}" y="{bars_top - 12}" font-size="12" text-anchor="end">matching / implemented, by code bytes</text>')
for i, (name, objs) in enumerate(groups):
    y = bars_top + 22 * i
    b, mb, nb = (sum(o[k] for o in objs) for k in (6, 7, 8))
    ok, n = sum(o[2] for o in objs), sum(o[1] for o in objs)
    parts.append(f'<text x="24" y="{y + 11}" font-size="13">{escape(name)}</text>')
    left = '' if b == mb else f' · {b - mb} B left' if b - mb < 1024 else f' · {(b - mb) / 1024:,.0f} KB left'
    parts.append(f'<text class="muted" x="{BAR_X - 12}" y="{y + 11}" font-size="12" text-anchor="end">{len(objs)} obj · {ok:,} / {n:,} fn{left}</text>')
    parts += stacked(BAR_X, y + 2, BAR_W, [('done', mb / b), ('part', (mb + nb) / b)])
    parts.append(f'<text x="{W - 24}" y="{y + 11}" font-size="13" text-anchor="end">{100 * mb / b:.1f}%</text>')

parts.append(f'<text x="24" y="{list_top - 12}" font-size="14" font-weight="600">In progress</text>')
for i, (num, n, ok, _, source, *_rest) in enumerate(in_progress):
    y = list_top + 22 * i
    parts.append(f'<text class="muted" x="56" y="{y + 11}" font-size="13" text-anchor="end">{num}</text>')
    # Base names only (an object can be several files); the full paths are in the tooltip.
    short = ', '.join(p.strip().rsplit('/', 1)[-1] for p in source.split(',')) if source else 'no source'
    max_chars = (BAR_X - 12 - 68) // 7  # ~7 px a character at 13 px
    if len(short) > max_chars:
        short = short[:max_chars - 1] + '…'
    parts.append(f'<text x="68" y="{y + 11}" font-size="13"><title>{escape(source or "no source")}</title>{escape(short)}</text>')
    parts += stacked(BAR_X, y + 2, BAR_W, [('part', ok / n)])
    parts.append(f'<text x="{W - 24}" y="{y + 11}" font-size="13" text-anchor="end">{ok} / {n}</text>')
parts.append('</svg>')
files_svg = ROOT / 'docs' / 'progress' / 'files.svg'
files_svg.write_text('\n'.join(parts) + '\n', encoding='utf-8')
print('wrote', files_svg.relative_to(ROOT))

# The international version: only the files that differ from the Czech one.
listed = list(csv.DictReader(open(ROOT / 'docs' / 'int' / 'files.csv')))
finished = sum(r['state'] == 'done' for r in listed)
share = finished / len(listed)
TOP = 118
height = TOP + 22 * len(listed) + 16
parts = [f'''<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{height}" viewBox="0 0 {W} {height}" role="img" aria-label="International fr3.exe: {finished} of {len(listed)} differing files done">
{STYLE}
<rect class="card" x="4.5" y="4.5" width="{W - 9}" height="{height - 9}" rx="6"/>
<text x="24" y="46" font-size="22" font-weight="600">International fr3.exe</text>
<text class="muted" x="256" y="46" font-size="13">files that differ from the Czech version:</text>
<text x="{W - 24}" y="46" font-size="22" font-weight="600" text-anchor="end">{finished} / {len(listed)} done</text>''']
parts += stacked(24, 60, W - 48, [('done', share)])
parts.append(f'<text class="muted" x="24" y="{TOP - 14}" font-size="12">File · functions whose own code still differs</text>')
parts.append(f'<text class="muted" x="{W - 24}" y="{TOP - 14}" font-size="12" text-anchor="end">matching functions</text>')
for i, r in enumerate(listed):
    y, n, ok, done = TOP + 22 * i, int(r['functions']), int(r['matching']), r['state'] == 'done'
    parts.append(f'<text x="24" y="{y + 11}" font-size="13"><title>{escape(r["file"])}</title>{escape(r["file"].rsplit("/", 1)[-1])}</text>')
    left = 'done' if done else f'{r["changed"]} to fix' if r['changed'] != '0' else 'only addresses or data'
    parts.append(f'<text class="muted" x="{BAR_X - 12}" y="{y + 11}" font-size="12" text-anchor="end">{left}</text>')
    parts += stacked(BAR_X, y + 2, BAR_W, [('done' if done else 'part', ok / n)])
    parts.append(f'<text x="{W - 24}" y="{y + 11}" font-size="13" text-anchor="end">{ok} / {n}</text>')
parts.append('</svg>')
int_svg = ROOT / 'docs' / 'progress' / 'int.svg'
int_svg.write_text('\n'.join(parts) + '\n', encoding='utf-8')
print(f'international: {finished} of {len(listed)} differing files done, wrote {int_svg.relative_to(ROOT)}')
