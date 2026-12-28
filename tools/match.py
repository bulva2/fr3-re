"""Compile every src/**/*.c with the original's flags and compare it with the original fr3.exe.

Each function in a source file is preceded by a marker comment with its original address:
    // FUNCTION: 0x401030
The linker keeps an object's code together, so function k sits at our offset (addr_k - start) in the object's _TEXT,
where start is the first function's address less any jump table or array contents before it. A function is `matching` when
  1. every byte equals the original, except bytes the linker fills in (relocations), and its size is the same, and
  2. every relocation in it points where the original's bytes point: the target address implied by the original is
     computed for each relocation and must agree with the symbol's address. Symbol addresses come from function
     markers, docs/library.csv (Watcom runtime) and everything learned while checking; one name must always mean
     one address, and one address one name (runtime aliases excepted).
The file's initialised data (strings, constants, initialised globals) is compared too, at the addresses its code's
relocations place it; a difference there is reported per file.
Writes statuses into docs/functions.csv and every symbol learned into docs/symbols.csv.
--int (or FR3_VERSION=int) compares with the international exe of Oct 6 2004 instead: ghidra/fr3_int.exe, the tables in docs/int, and the
files in src/int in place of the normal ones. docs/int/files.csv lists the files that differ: every copy, and every normal file that still fails. The markers keep the Czech addresses; docs/int/functions.csv (tools/versionmap.py) translates them.
Usage: python tools/match.py [src/file.c ...] [-v] [--int]"""
import collections, contextlib, copy, concurrent.futures, csv, itertools, os, pathlib, re, shutil, subprocess, sys, tempfile, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import jobs

ROOT = pathlib.Path(__file__).resolve().parent.parent
W = ROOT / '3rdparty' / 'watcom11c'
if '--int' in sys.argv:
    sys.argv.remove('--int')
    os.environ['FR3_VERSION'] = 'int'  # for the processes we start, too
VERSION = os.environ.get('FR3_VERSION') or 'cz'
if VERSION not in ('cz', 'int'):
    sys.exit(f'FR3_VERSION={VERSION}: the versions are cz and int')
INT = VERSION == 'int'
ORIGINAL = ROOT / 'ghidra' / ('fr3_int.exe' if INT else 'fr3.exe')
TABLES = ROOT / 'docs' / 'int' if INT else ROOT / 'docs'
# Czech address of a function -> its address in the international exe
ADDRESS = {int(r['czech'], 16): r['address'] for r in csv.DictReader(open(TABLES / 'functions.csv')) if r['czech']} if INT else None
# macOS can't start wcc386.exe, a 32-bit Windows program: there it runs in a CPU emulator (wccemu.py). FR3_EMULATE=1 does the
# same on Linux, without Wine.
EMULATE = sys.platform == 'darwin' or os.name != 'nt' and bool(os.environ.get('FR3_EMULATE'))
if EMULATE:
    import wccemu


def win(path):
    """path as the compiler must see it. Under Wine (Linux), the Unix root is drive Z: and a leading / would read as an
    option, so /home/x.c becomes Z:\\home\\x.c. On Windows, paths in the repo go through BUILD_ROOT. With a Wine drive that leads to ROOT
    (FR3_WINE_ROOT, default F: when ~/.wine/dosdevices/f: points at ROOT), paths in the repo go through it: a long
    Z: path changes the code of some functions (en_list.c)."""
    path = str(path)
    if EMULATE:
        return wccemu.to_windows(path)
    if os.name == 'nt':
        return BUILD_ROOT + path[len(str(ROOT)):] if path == str(ROOT) or path.startswith(str(ROOT) + '\\') else path
    if WINE_ROOT and (path == str(ROOT) or path.startswith(str(ROOT) + '/')):
        return WINE_ROOT + path[len(str(ROOT)):].replace('/', '\\')
    return 'Z:' + path.replace('/', '\\')


def _wine_root():
    if os.environ.get('FR3_WINE_ROOT'):
        return os.environ['FR3_WINE_ROOT']
    f = pathlib.Path(os.environ.get('WINEPREFIX', pathlib.Path.home() / '.wine')) / 'dosdevices' / 'f:'
    return 'F:' if os.name != 'nt' and f.exists() and f.resolve() == ROOT else None


def _build_root():
    """Where the compiler sees the repo on Windows: always <drive>:\\fr3-re, wherever it really is. Watcom 11.0c picks
    `imul` or shifts by the heap address of a constant (tools/mulwatch.py), and the length of the paths moves the heap: 26
    functions of reward.c, ob_ents.c and ss_dt.c need these 9 characters. The length was found by testing, it isn't known
    from the original build. The drive is a `subst` of a temporary folder that holds a junction to the repo; it is shared
    by all runs and lasts until the next restart (`subst X: /d` removes it). A drive that already fits is used as it is."""
    import ctypes, hashlib
    k = ctypes.WinDLL('kernel32', use_last_error=True)
    target = ctypes.create_unicode_buffer(4096)
    free = []
    for letter in 'ZYXWVUTSRQPONMLKJIHGFED':
        if not k.QueryDosDeviceW(letter + ':', target, 4096):
            free.append(letter)
        elif target.value.startswith('\\??\\'):  # a subst drive; others (network, disks) aren't touched
            path = letter + ':\\fr3-re'
            if os.path.isdir(path) and os.path.samefile(path, ROOT):
                return path
    folder = pathlib.Path(tempfile.gettempdir()) / ('fr3-build-' + hashlib.md5(str(ROOT).lower().encode()).hexdigest()[:8])
    folder.mkdir(exist_ok=True)
    link = folder / 'fr3-re'
    if not link.exists():
        import _winapi
        try:
            _winapi.CreateJunction(str(ROOT), str(link))
        except FileExistsError:  # another run was faster
            pass
    for letter in free:
        if k.DefineDosDeviceW(0, letter + ':', str(folder)) and os.path.samefile(letter + ':\\fr3-re', ROOT):
            return letter + ':\\fr3-re'
    sys.exit('match.py: no free drive letter for the build path (see _build_root)')


WINE_ROOT = None if EMULATE else _wine_root()
BUILD_ROOT = _build_root() if os.name == 'nt' else None


def watcom_env(w):
    """The environment for running the compiler in w (on Linux, PATH stays a Unix one: the exe is given by its path)."""
    env = dict({} if EMULATE else os.environ, WATCOM=win(w), INCLUDE=f'{win(w / "h")};{win(w / "h" / "nt")}')
    if os.name == 'nt':
        env['PATH'] = f'{win(w / "binnt")};{win(w / "binw")};{os.environ["PATH"]}'
    return env


FLAGS = ['-zq', '-5r', '-s', '-otexanhl+', '-of', '-fp5', '-zw', '-ei', f'-fi={win(ROOT / "src" / "include" / "common.h")}', f'-i={win(ROOT / "src" / "include")}']
ENV = watcom_env(W)
if os.environ.get('FR3_WCGMEMORY'):  # opt-in: the code generator's memory limit in KB
    ENV['WCGMEMORY'] = os.environ['FR3_WCGMEMORY']


def sources():
    """Every source file of the target. A file in src/int/ is the international version of the one with the same path in src/, and takes its
    place there; the Czech build doesn't see it. `_tmp*`: scratch folders of a search that is running."""
    top = ROOT / 'src'
    files = {p.relative_to(top): p for p in top.rglob('*.c') if not any(x.startswith('_tmp') for x in p.parts)}
    own = {p.relative_to('int'): files.pop(p) for p in list(files) if p.parts[0] == 'int'}
    if INT:
        files.update(own)
    return [files[p] for p in sorted(files)]


# The international versions of headers come before the normal ones. src/int/inc is as long as src/include: a longer path flips reward.c's `imul`s.
OWN_HEADERS = [f'-i={win(ROOT / "src" / "int" / "inc")}'] if INT else []
FILE_FLAGS = re.compile(r'^//\s*FLAGS:(.*)$', re.M)  # per-file flags, replacing FLAGS[1:-1]
MARK = re.compile(r'^//\s*FUNCTION:\s*0x([0-9a-fA-F]+)[^\n]*\n[^(\n]*?(\w+)\s*\(', re.M)
MARK_INT = re.compile(MARK.pattern.replace('FUNCTION:', 'FUNCTION_INT:'), re.M)  # a function only the international exe has, with its address there
LOC_SIZE = {0: 1, 1: 2, 2: 2, 3: 4, 4: 1, 5: 2, 9: 4, 11: 6, 13: 4}


def index(b, i):
    """OMF index: 1 byte, or 2 if the high bit is set. Returns (value, next position)."""
    return ((b[i] & 0x7f) << 8 | b[i + 1], i + 2) if b[i] & 0x80 else (b[i], i + 1)


def parse_obj(obj):
    """Parse an OMF object: _TEXT bytes, relocations in _TEXT, public symbols.
    relocs: [(offset in _TEXT, size, self_relative, (kind, name), displacement)], kind 'ext' | 'seg' | 'grp'.
    publics: {name: (segment name, offset)} (PUBDEF and LPUBDEF)."""
    lnames, segs, grps, exts = [None], [None], [None], [None]
    code, relocs, publics = bytearray(), [], {}
    segdata = collections.defaultdict(bytearray)
    segfix = collections.defaultdict(set)
    datarel = []  # (segment, offset, target segment, displacement): pointers inside data
    seglen = {}
    threads = {}
    i, last = 0, None
    while i + 3 <= len(obj):
        t, n = obj[i], int.from_bytes(obj[i + 1:i + 3], 'little')
        b = obj[i + 3:i + 2 + n]
        i += 3 + n
        if t == 0x96:  # LNAMES
            j = 0
            while j < len(b):
                lnames.append(b[j + 1:j + 1 + b[j]].decode())
                j += 1 + b[j]
        elif t in (0x98, 0x99):  # SEGDEF: attr, length (2/4), name index
            segs.append(lnames[index(b, 1 + (4 if t == 0x99 else 2))[0]])
            seglen[segs[-1]] = int.from_bytes(b[1:5] if t == 0x99 else b[1:3], 'little')
        elif t == 0x9A:  # GRPDEF
            grps.append(lnames[index(b, 0)[0]])
        elif t in (0x8C, 0xB4):  # EXTDEF / LEXTDEF
            j = 0
            while j < len(b):
                exts.append(b[j + 1:j + 1 + b[j]].decode(errors='replace'))
                j = index(b, j + 1 + b[j])[1]
        elif t == 0xB0:  # COMDEF: name, type index, data type, length(s)
            j = 0
            while j < len(b):
                exts.append(b[j + 1:j + 1 + b[j]].decode(errors='replace'))
                j = index(b, j + 1 + b[j])[1]
                kind = b[j]
                j += 1
                for _ in range(2 if kind == 0x61 else 1):
                    j += {0x81: 3, 0x84: 4, 0x88: 5}.get(b[j], 1)
        elif t in (0x90, 0x91, 0xB6, 0xB7):  # PUBDEF / LPUBDEF
            _, j = index(b, 0)
            seg, j = index(b, j)
            if seg == 0:
                j += 2
            while j < len(b):
                name = b[j + 1:j + 1 + b[j]].decode(errors='replace')
                j += 1 + b[j]
                off = int.from_bytes(b[j:j + (4 if t & 1 else 2)], 'little')
                j = index(b, j + (4 if t & 1 else 2))[1]
                publics[name] = (segs[seg], off)
        elif t in (0xA0, 0xA1):  # LEDATA
            seg, j = index(b, 0)
            off = int.from_bytes(b[j:j + (4 if t == 0xA1 else 2)], 'little')
            j += 4 if t == 0xA1 else 2
            last = off if segs[seg] == '_TEXT' else None
            last_seg = (segs[seg], off)
            data = b[j:]
            buf = segdata[segs[seg]]
            buf.extend(b'\0' * max(0, off + len(data) - len(buf)))
            buf[off:off + len(data)] = data
            if last is not None:
                code.extend(b'\0' * max(0, off + len(data) - len(code)))
                code[off:off + len(data)] = data
        elif t in (0x9C, 0x9D):  # FIXUPP for the previous LEDATA
            j = 0
            while j < len(b):
                if b[j] & 0x80 == 0:  # THREAD: 0 D 0 method(3) thread(2)
                    frame, method, num = b[j] & 0x40, (b[j] >> 2) & 7, b[j] & 3
                    j += 1
                    if not frame:
                        idx, j = index(b, j)
                        threads[num] = (method & 3, idx)
                    elif method < 3:
                        j = index(b, j)[1]
                    continue
                self_rel = not b[j] & 0x40
                loc = (b[j] >> 2) & 0xf
                pos = ((b[j] & 3) << 8) | b[j + 1]
                fd = b[j + 2]
                j += 3
                if not fd & 0x80 and (fd >> 4) & 7 < 3:  # explicit frame datum
                    j = index(b, j)[1]
                if fd & 0x08:  # target from a thread; P supplies the high method bit
                    method, idx = threads[fd & 3]
                    method |= fd & 0x04
                else:
                    method = fd & 0x07
                    idx, j = index(b, j)
                disp = 0
                if not fd & 0x04:  # target displacement
                    size = 4 if t == 0x9D else 2
                    disp = int.from_bytes(b[j:j + size], 'little', signed=True)
                    j += size
                segfix[last_seg[0]].update(range(last_seg[1] + pos, last_seg[1] + pos + LOC_SIZE.get(loc, 4)))
                kind = method & 3
                if last is None:
                    if kind == 0 and self_rel is False and LOC_SIZE.get(loc, 4) == 4:
                        datarel.append((last_seg[0], last_seg[1] + pos, segs[idx], disp))
                    continue
                target = ('seg', segs[idx]) if kind == 0 else ('grp', grps[idx]) if kind == 1 else ('ext', exts[idx])
                relocs.append((last + pos, LOC_SIZE.get(loc, 4), self_rel, target, disp))
    parse_obj.datarel = datarel
    parse_obj.segments = {name: (bytes(segdata[name]) + b'\0' * (n - len(segdata[name])), segfix[name])
                          for name, n in seglen.items()}
    return bytes(code), relocs, publics


def markers(text):
    """[(address in the target exe, name)] of the marked functions, without those the target doesn't have."""
    if not INT:
        return MARK.findall(text)
    marks = [(m.start(), ADDRESS[int(m[1], 16)], m[2]) for m in MARK.finditer(text) if int(m[1], 16) in ADDRESS]
    return [(a, n) for _, a, n in sorted(marks + [(m.start(), '0x' + m[1], m[2]) for m in MARK_INT.finditer(text)])]


def find_function(text, addr):
    """(row in functions.csv, address in the marker) of the function in this source text that is at addr in the target exe."""
    marks = [int(a, 16) for a, _ in MARK.findall(text)]
    marker = next((a for a in marks if (int(ADDRESS.get(a, '0'), 16) if INT else a) == addr), None)
    row = next((r for r in csv.DictReader(open(TABLES / 'functions.csv')) if int(r['address'], 16) == addr), None)
    if marker is None or row is None:
        hint = f'; the Czech 0x{addr:x} is {ADDRESS[addr]} there' if INT and addr in marks and addr in ADDRESS else ''
        sys.exit(f'0x{addr:x} is not a function of this file in {ORIGINAL.name}{hint}')
    return row, marker


def text_start(text, publics):
    """Original address of our _TEXT: the first marked function's, less what precedes it in the segment (a switch's
    jump table or an initialised local array's contents)."""
    a, name = markers(text)[0]
    return int(a, 16) - publics.get(name + '_', ('_TEXT', 0))[1]


def text_segment(obj):
    """(code bytes, set of relocated byte offsets) of the object's _TEXT segment."""
    code, relocs, _ = parse_obj(obj)
    return code, {o + k for o, size, *_ in relocs for k in range(size)}


def flags_for(src):
    """The project flags, or the ones a `// FLAGS: ...` line in the file gives instead (the original build did not
    compile every file alike: e.g. some files lack -zu, which shows in their va_list)."""
    m = FILE_FLAGS.search(src.read_bytes().decode(errors='replace'))
    return [FLAGS[0], *m.group(1).split(), FLAGS[-1]] if m else list(FLAGS)


def write_temp(path, data):
    """Write a scratch source; retry while something (a virus scanner) briefly holds the file just written."""
    import time
    for _ in range(100):
        try:
            return path.write_bytes(data)
        except PermissionError:
            time.sleep(0.1)
    path.write_bytes(data)


def run_compiler(args, cwd, env=None):
    """wcc386 with args (paths in them already through win()), as subprocess.run() would return it."""
    exe, env = W / 'binnt' / 'wcc386.exe', env or ENV
    if EMULATE:
        return wccemu.run([win(exe), *args], win(cwd), env)
    return subprocess.run([win(exe) if os.name == 'nt' else str(exe), *args], env=env, capture_output=True, text=True,
                          cwd=win(cwd) if os.name == 'nt' else cwd,
                          creationflags=0x08000000 if os.name == 'nt' else 0)  # CREATE_NO_WINDOW: no console flashes from pythonw


def compile_c(src, home=None):
    """The object for src. `home` is where its #include "..." headers live, if not next to it."""
    if b'\n' in src.read_bytes().replace(b'\r\n', b''):
        sys.exit(f'{src}: needs CRLF line endings (Watcom 11.0c miscounts #line on LF files); see .gitattributes')
    with tempfile.TemporaryDirectory() as d:
        obj = pathlib.Path(d) / 'o.obj'
        homes = [home] if home else []
        folder, own = pathlib.Path(home or src.parent).resolve(), ROOT / 'src' / 'int'
        if folder.is_relative_to(own):  # an #include "..." of an international copy: next to the file it replaces
            homes.append(ROOT / 'src' / folder.relative_to(own))
        r = run_compiler([*(f'-i={win(h)}' for h in homes), *OWN_HEADERS, *flags_for(src), '-e=1000', f'-fo={win(obj)}', win(src)],
                         src.parent)  # -e: don't stop at 20 errors (compile_variants)
        with contextlib.suppress(OSError):  # another compile of the same file may have it open
            (src.parent / f'{src.stem}.err').unlink()  # the compiler leaves its warnings there; they are in r.stdout too
        if r.returncode:
            sys.exit(f'{src}: compile failed\n{r.stdout}{r.stderr}')
        return obj.read_bytes()


# Every logical core, the slow ones of a hybrid CPU too: jobs are short and handed out one at a time, so a slow core only
# ever adds work done. Threads do for compiling (the work is in wcc386.exe); Python-heavy work needs processes.
WORKERS = os.cpu_count() or 1


def parallel(f, items):
    """[f(x) for x in items] on all cores, in order. An exception, SystemExit too, is raised here like in a plain loop."""
    items = list(items)
    jobs.start(len(items))

    def run(x):
        try:
            return f(x)
        finally:
            jobs.step()

    with concurrent.futures.ThreadPoolExecutor(WORKERS) as pool:
        results = list(pool.map(run, items))
    jobs.finish()
    return results


_folders = itertools.count(os.getpid() % 40 * 1000 + 1)


@contextlib.contextmanager
def scratch_copy(src, text):
    """A file with `text` (latin-1, \\n line ends) that the compiler treats exactly like src: the same name in a folder of its own whose path has
    the same length, because both lengths can change the code (tools/mulwatch.py). Any number can exist side by side. Where src's folder has
    too short a name for that (src/zlib), the path is longer."""
    src = pathlib.Path(src).resolve()
    top = ROOT / 'src'
    length = len(str(src.parent.relative_to(top))) if src.is_relative_to(top) else 0
    while True:
        number, name = next(_folders), ''
        while number:
            number, digit = divmod(number, 36)
            name = '0123456789abcdefghijklmnopqrstuvwxyz'[digit] + name
        folder = top / f'_tmp{name}'.ljust(length, '_')
        try:
            folder.mkdir()
            break
        except (FileExistsError, PermissionError):  # another run's, or being deleted
            continue
    try:
        copy = folder / src.name
        write_temp(copy, text.replace('\n', '\r\n').encode('latin-1'))
        yield copy
    finally:
        for _ in range(20):
            shutil.rmtree(folder, ignore_errors=True)
            if not folder.exists():
                break
            time.sleep(0.05)  # a virus scanner still has it open


def compile_text(src, text):
    """Compile `text` (latin-1, \\n line ends) as if it were in src. Returns the object, or None if it doesn't compile. Calls can run side by side."""
    try:
        with scratch_copy(src, text) as copy:
            return compile_c(copy, pathlib.Path(src).resolve().parent)
    except SystemExit as e:
        compile_text.error = str(e)
        return None


BODY = re.compile(r'^\{\n.*?^\}\n', re.M | re.S)
OLD_STYLE = re.compile(r'^\w[^\n;{}]*\([\w, ]*\)[^\n]*\n(?:[^\n]*;[^\n]*\n)+;\n', re.M)  # zlib: has its prototypes elsewhere


def split_function(text, addr):
    """text as (before, function, after), where the functions before and after have lost their bodies."""
    parts = re.split(r'(?=^// FUNCTION: )', text, flags=re.M)
    at = next(n for n, part in enumerate(parts) if part.startswith(f'// FUNCTION: 0x{addr:x}\n'))
    prototypes = lambda some: ''.join(OLD_STYLE.sub('', BODY.sub(lambda m: ';\n', part, count=1)) for part in some)
    # a static function without a body is an error
    public = lambda some: re.sub(r'(?m)^(?:static|local) (?=[^\n={]*\(.*\)\)?;$|[^\n={;]*\([^;={]*\)\n?;$)', '', some)
    return public(parts[0] + prototypes(parts[1:at])), parts[at], public(prototypes(parts[at + 1:]))


def before_table(start, end, fix):
    """End of the function at start, whose code and a jump table for the next one reach to end: the table is a run of
    relocated dwords (one alone is a `jmp`) with up to 15 bytes of filler after it. Counted as code, it drowns the score."""
    for table in range(end, end - 16, -1):
        first = table
        while first - 4 > start and all(first - k in fix for k in (1, 2, 3, 4)):
            first -= 4
        if table - first > 4 and first % 4 == 0:  # not `mov [address], address`
            return first
    return end


def compile_variants(src, text, addr, functions, compiler=None):
    """Compile many spellings of the function at addr (a list of the text between its marker and the next one). They go
    into one file, each under its own name, so the compiler starts once for all of them: 100 in a file is some 50 times
    faster than a file each. Returns [(code, relocated offsets in it), or None where it doesn't compile]."""
    before, old, after = split_function(text, addr)
    name = MARK.search(old).group(2)
    numbered = {}
    for n, function in enumerate(functions):
        if function.count('{') != function.count('}'):
            continue  # would take the next ones with it
        # Errors name the variant: its number is the file name in every #line. __FILE__ is relocated, so that's harmless.
        function = re.sub(r'(?m)^(#line (?:\d+|VERSION\(\d+, \d+\))) ".*"', rf'\1 "v{n}"', re.sub(rf'\b{name}\b', f'{name}_{n}', function))
        numbered[n] = f'#line 1 "v{n}"\n{function}\n'
    out = [None] * len(functions)
    while numbered:
        obj = (compiler or compile_text)(src, before + ''.join(numbered.values()) + '#line 1 "rest"\n' + after)
        if obj is None:
            bad = {int(n) for n in re.findall(r'(?m)^v(\d+)\(\d+\): Error', compile_text.error)}
            if not bad and len(functions) > 1:  # one variant's error showed up in what follows it: find it
                half = len(functions) // 2
                return [x for some in (functions[:half], functions[half:]) for x in compile_variants(src, text, addr, some, compiler)]
            if not bad:
                break
            numbered = {n: function for n, function in numbered.items() if n not in bad}
            continue
        code, relocs, publics = parse_obj(obj)
        fix = {o + k for o, n, *_ in relocs for k in range(n)}
        starts = sorted(o for s, o in publics.values() if s == '_TEXT') + [len(code)]
        for n in numbered:
            start = next(o for p, (_, o) in publics.items() if re.fullmatch(rf'{name}_{n}_|_{name}_{n}@\d+', p))  # __stdcall: _name@16
            end = next((o for o in starts if o > start), len(code))
            end = before_table(start, end, fix)
            out[n] = code[start:end], frozenset(o - start for o in fix if start <= o < end)
        break
    return out


class Symbols:
    """Name <-> address bookkeeping. Every name has one address; every address one name, runtime aliases excepted."""

    def __init__(self):
        self.addr, self.where, self.kind = {}, {}, {}
        self.names = collections.defaultdict(set)
        self.aliases = collections.defaultdict(set)

    def known(self, name, addr, where, kind='code', alias_ok=False):
        self.addr[name], self.where[name], self.kind[name] = addr, where, kind
        self.names[addr].add(name)
        if alias_ok:
            self.aliases[addr].add(name)

    def claim(self, name, addr, where, kind):
        """Record that `where` needs `name` at `addr`. Returns an error message or None."""
        if name in self.addr:
            if self.addr[name] != addr:
                return f'{name} is 0x{self.addr[name]:x} ({self.where[name]}) but the original uses 0x{addr:x} here'
            return None
        others = self.names[addr] - self.aliases[addr] - {name}
        if others:
            return f'0x{addr:x} is already {", ".join(sorted(others))}, but this code calls it {name}'
        self.known(name, addr, where, kind)
        return None


STDCALL = re.compile(r'_(\w+)@\d+')
IMPORTS = {int(r['address'], 16): r['name'] for r in csv.DictReader(open(TABLES / 'imports.csv'))}


def check_relocs(src, code, relocs, publics, first, img, base, syms, trusted=lambda off: True):
    """Verify every relocation; returns {offset: message} for the ones that point somewhere else than the original's.
    A relocation outside a byte-identical function (`trusted`) only checks names already known: misplaced code would
    otherwise teach wrong addresses to every later file."""
    rel = str(src.relative_to(ROOT)).replace('/', '\\')  # backslashes on Linux too: symbols.csv has them
    seg_base = {'_TEXT': first}
    errors = {}
    pending = []
    for off, size, self_rel, (kind, name), disp in relocs:
        if size != 4:
            errors[off] = f'unsupported {size}-byte relocation to {name}'
            continue
        loc = first + off
        orig = int.from_bytes(img[loc - base:loc - base + 4], 'little', signed=self_rel)
        addend = int.from_bytes(code[off:off + 4], 'little', signed=True) + disp
        implied = (loc + 4 + orig if self_rel else orig) - addend
        implied &= 0xffffffff
        if kind == 'ext' and name in publics:  # defined in this file: check against our own segment
            kind, (name, pub_off) = 'seg', publics[name]
            implied -= pub_off
        if kind == 'seg':
            if name in seg_base and seg_base[name] != implied:
                errors[off] = (f'{name} of this file at 0x{implied:x} here, but 0x{seg_base[name]:x} by an earlier '
                               f'reference')
            seg_base.setdefault(name, implied)
        elif kind == 'grp':
            if implied != 0:  # FLAT/DGROUP-relative references must resolve to absolute addresses
                pending.append((off, f'{name}-relative reference resolves to 0x{implied:x}'))
        else:
            pending.append((off, name, implied))
    for item in pending:
        if len(item) == 2:
            errors[item[0]] = item[1]
            continue
        off, name, implied = item
        api = STDCALL.fullmatch(name)
        if api and api.group(1) + '_' in syms.addr:  # our own __stdcall function (WinMain, a window procedure)
            name, api = api.group(1) + '_', None
        if api:  # a Win32 API: must land on the import thunk of the same name (docs/imports.csv)
            if IMPORTS.get(implied) != api.group(1):
                errors[off] = (f'{name} is a call to {api.group(1)}, but the original calls '
                               f'{IMPORTS.get(implied, "something that is not an import thunk")} (0x{implied:x})')
            continue
        if name not in syms.addr and not trusted(off):
            errors[off] = f'{name} not checked: this function\'s bytes differ'
            continue
        e = syms.claim(name, implied, rel, 'code' if name.endswith('_') else 'data')
        if e:
            errors[off] = e
    for name, (seg, off) in publics.items():  # a segment no code reference places: use a symbol another file placed
        if seg not in seg_base and name in syms.addr and syms.where[name] != rel:
            seg_base[seg] = syms.addr[name] - off
    for name, (seg, off) in publics.items():  # our own symbols, now that segment bases are known
        if seg in seg_base and not name.startswith('L$'):
            api = STDCALL.fullmatch(name)
            if api and seg == '_TEXT':  # our own __stdcall function: the marker names it X_, not _X@N
                name = api.group(1) + '_'
            e = syms.claim(name, seg_base[seg] + off, rel, 'code' if seg == '_TEXT' else 'data')
            if e:
                errors.setdefault(-1, e)
    for _ in range(2):  # a segment only data points at (a string behind a pointer variable): place it from the pointer
        for seg, off, target, disp in getattr(parse_obj, 'datarel', ()):
            if seg in seg_base and target not in seg_base:
                data = parse_obj.segments[seg][0]
                loc = seg_base[seg] + off - base
                seg_base[target] = (int.from_bytes(img[loc:loc + 4], 'little')
                                    - int.from_bytes(data[off:off + 4], 'little', signed=True) - disp) & 0xffffffff
    check_relocs.seg_base = seg_base
    return errors


def check_data(segments, seg_base, img, base, end, publics=None, init_end=None):
    """Compare this file's initialised data (CONST, CONST2, _DATA) with the original at the addresses its code uses,
    and check every global sits in the right kind of section: the original's initialised data ends at init_end, so a
    _BSS symbol below it was initialised in the original (and a _DATA one above it was not). Returns messages."""
    out = []
    for name, (seg, off) in (publics or {}).items():
        if seg in ('_BSS', '_DATA') and seg in seg_base and init_end:
            a = seg_base[seg] + off
            if (seg == '_BSS') != (a >= init_end):
                out.append(f'{name} at 0x{a:x} is {"uninitialised" if seg == "_BSS" else "initialised"} here but '
                           f'{"initialised" if seg == "_BSS" else "uninitialised"} in the original: '
                           f'{"give it an initialiser" if seg == "_BSS" else "drop its initialiser"}')
    for name in ('CONST', 'CONST2', '_DATA'):
        data, fix = segments.get(name, (b'', set()))
        if not data:
            continue
        if name not in seg_base:
            out.append(f'{name}: {len(data)} bytes, but no code reference places it, so it is not checked')
            continue
        a = seg_base[name] - base
        bad = [k for k in range(len(data)) if k not in fix and (a + k >= end or img[a + k] != data[k])]
        if bad:
            out.append(f'{name} at 0x{seg_base[name]:x}: {len(bad)}/{len(data)} bytes differ, first at +0x{bad[0]:x} '
                       f'(ours {data[bad[0]:bad[0] + 8].hex()} original {img[a + bad[0]:a + bad[0] + 8].hex()})')
    return out


def similarity(orig, mine, addr):
    """How close a non-matching function is, the way reccmp scores it: difflib ratio of the two instruction lists, with
    addresses masked (relocations aren't resolved in our object). Only for the progress card's partial-credit number."""
    import difflib
    from capstone import Cs, CS_ARCH_X86, CS_MODE_32
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    asm = lambda b: [re.sub(r'0x[0-9a-f]{4,}', 'A', f'{i.mnemonic} {i.op_str}') for i in md.disasm(bytes(b), addr)]
    return 100 * difflib.SequenceMatcher(None, asm(orig), asm(mine), autojunk=False).ratio()


def write_files(states):
    """docs/int/files.csv: every file with a copy in src/int, and every normal file that doesn't give the international exe's code. A file that
    is right by itself, and only disagrees with files that are wrong (a variable's address), isn't one of them. Files that this run didn't check keep their rows."""
    wrong = {'src\\' + r['file'].replace('/', '\\') for r in states if not r['alone']}
    for r in states:
        if r['alone'] and r['blamed'] and r['blamed'] <= wrong:
            r['state'] = 'done'
    path, current = TABLES / 'files.csv', set(sources())
    listed = {r['file']: r for r in csv.DictReader(open(path))} if path.exists() else {}
    for r in states:
        listed.pop(r['file'], None)
        if r['state'] != 'done' or r['file'].startswith('int/'):
            listed[r['file']] = r
    with open(path, 'w', newline='') as f:
        w = csv.DictWriter(f, fieldnames=['file', 'functions', 'matching', 'changed', 'state'], extrasaction='ignore')
        w.writeheader()
        w.writerows(listed[name] for name in sorted(listed) if ROOT / 'src' / name in current)


def main():
    import pefile
    pe = pefile.PE(str(ORIGINAL))
    img, base = pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
    dgroup = next(x for x in pe.sections if x.Name.rstrip(b'\0') == b'DGROUP')
    init_end = base + dgroup.VirtualAddress + dgroup.SizeOfRawData  # initialised data ends here; .bss follows
    csv_path = TABLES / 'functions.csv'
    rows = list(csv.DictReader(open(csv_path)))
    by_addr = {int(r['address'], 16): r for r in rows}
    verbose = '-v' in sys.argv
    args = [a for a in sys.argv[1:] if a != '-v']
    all_files = sources()
    files = [pathlib.Path(a).resolve() for a in args] or all_files

    syms = Symbols()
    for lib in ('library.csv', 'library_extra.csv'):  # extra: hand-found runtime symbols libsyms.py misses
        for r in csv.DictReader(open(TABLES / lib)):
            syms.known(r['name'], int(r['address'], 16), lib, alias_ok=True)
    marks_by_file = {}
    for src in all_files:  # every marker everywhere, so a call into another file is checked against its marker
        marks = markers(src.read_text(errors='replace'))
        marks_by_file[src] = marks
        for a, n in marks:
            e = syms.claim(n + '_', int(a, 16), str(src.relative_to(ROOT)).replace('/', '\\'), 'code')
            if e:
                print(f'  marker conflict: {e}')

    total = good = data_bad = 0
    states, markers_only = [], copy.deepcopy(syms)  # for write_files
    work, again = list(zip(files, parallel(compile_c, files))), set()
    for src, obj in work:
        marks = marks_by_file.get(src) or markers(src.read_text(errors='replace'))
        addrs = [int(a, 16) for a, _ in marks]
        fname = {int(a, 16): n for a, n in marks}
        if not addrs:
            continue
        code, relocs, publics = parse_obj(obj)
        fix = {o + k for o, size, *_ in relocs for k in range(size)}
        segments = parse_obj.segments
        start = text_start(src.read_text(errors='replace'), publics)
        spans = []  # functions whose bytes (relocations aside) equal the original's: their relocations can teach names
        for a in addrs:
            if a in by_addr:
                size, off = int(by_addr[a]['size']), a - start
                orig, mine = img[a - base:a - base + size], code[off:off + size]
                if len(mine) == size and all(off + k in fix or mine[k] == orig[k] for k in range(size)):
                    spans.append((off, off + size))
        reloc_errors = check_relocs(src, code, relocs, publics, start, img, base, syms,
                                    lambda o: any(s <= o < e for s, e in spans))
        data_errors = check_data(segments, check_relocs.seg_base, img, base, len(img), publics, init_end)
        if src not in again and any('no code reference places it' in m for m in data_errors):
            again.add(src)  # a table only other files read: they may come later and place it
            work.append((src, obj))
            continue
        bad = [k for k in range(addrs[0] - start) if k not in fix and code[k] != img[start - base + k]]
        if bad:
            data_errors.append(f'_TEXT before the first function: {len(bad)}/{addrs[0] - start} bytes differ')
        good_before, changed = good, 0
        for a in addrs:
            row = by_addr.get(a)
            if not row:
                print(f'  {src.name}: 0x{a:x} is not a function start in {csv_path.relative_to(ROOT).as_posix()}')
                continue
            size, off = int(row['size']), a - start
            orig = img[a - base:a - base + size]
            mine = code[off:off + size]
            same = sum(1 for k in range(size) if off + k in fix or (k < len(mine) and mine[k] == orig[k]))
            bad_relocs = [m for o, m in reloc_errors.items() if off <= o < off + size]
            ok = same == size and len(mine) == size and not bad_relocs
            row['status'] = 'matching' if ok else 'nonmatching'
            row['score'] = '100.00' if ok else f'{similarity(orig, mine, a):.2f}'
            row['name'] = fname[a]
            total += 1
            good += ok
            if INT and not ok:  # does its own code differ, or did an earlier function only move it?
                own = publics.get(fname[a] + '_', ('_TEXT', off))[1]
                changed += any(own + k not in fix and code[own + k:own + k + 1] != orig[k:k + 1] for k in range(size))
            if verbose or not ok:
                print(f'  {"OK " if ok else "   "}{100 * same / size:6.2f}%  0x{a:08x} {size:5}  {row["name"]}  ({src.relative_to(ROOT)})')
                for m in bad_relocs:
                    print(f'       relocation: {m}')
                if verbose and same != size:
                    bad = [k for k in range(size) if off + k not in fix and (k >= len(mine) or mine[k] != orig[k])]
                    print('       first differences at +' + ', +'.join(f'0x{k:x}' for k in bad[:8]))
        if -1 in reloc_errors:
            print(f'  {src.relative_to(ROOT)}: {reloc_errors[-1]}')
        for m in data_errors:
            print(f'  data: {m}')
        data_bad += bool(data_errors)
        if INT:
            here = {n for _, n in marks}  # a function the target doesn't have must not be compiled for it
            extra = [n for _, n in MARK.findall(src.read_text(errors='replace')) if n not in here and n + '_' in publics]
            for n in extra:
                print(f'  {src.name}: {n} is not in {ORIGINAL.name}')
            errors = [*reloc_errors.values(), *data_errors]
            done = good - good_before == len(addrs) and not (extra or errors)
            alone = done
            if not (done or extra or changed):  # right by itself, and only at odds with what another file said before?
                alone = not check_relocs(src, code, relocs, publics, start, img, base, copy.deepcopy(markers_only)) and not [
                    m for m in check_data(segments, check_relocs.seg_base, img, base, len(img), publics, init_end) if 'no code reference' not in m]
            blamed = {f for m in errors for f in re.findall(r'\((src[^)]*)\)', m) + [syms.where[n] for n in re.findall(r'is already (\w+)', m)]}
            states.append({'file': src.relative_to(ROOT / 'src').as_posix(), 'functions': len(addrs), 'matching': good - good_before,
                           'changed': changed + len(extra), 'state': 'done' if done else 'open', 'alone': alone, 'blamed': blamed})
        print(f'{src.relative_to(ROOT)}: {len(addrs)} functions, _TEXT 0x{start:x}-0x{start + len(code):x}, '
              f'{len(relocs)} relocations, {len(reloc_errors)} wrong')

    # A function whose source was deleted is todo again; otherwise its old status skews progress.
    marked = {int(a, 16) for marks in marks_by_file.values() for a, _ in marks}
    for r in rows:
        if r['status'] in ('matching', 'nonmatching') and int(r['address'], 16) not in marked:
            r['status'], r['score'] = 'todo', ''

    # Names learned for functions nobody has decompiled yet go into the function list too.
    for name, a in syms.addr.items():
        r = by_addr.get(a)
        if r and r['status'] == 'todo' and syms.kind[name] == 'code' and syms.where[name] != 'library.csv':
            r['name'] = name.rstrip('_')
    print(f'{good}/{total} functions matching; data differs in {data_bad} of {len(files)} files')
    if os.environ.get('NO_CSV'):  # several of us run at once (useheader.py): their writes would cut the lists short
        return
    if INT:
        write_files(states)
    with open(csv_path, 'w', newline='') as f:
        w = csv.DictWriter(f, fieldnames=['address', 'size', 'name', 'status', 'score', *(['czech'] if INT else [])], restval='')
        w.writeheader()
        w.writerows(rows)
    with open(TABLES / 'symbols.csv', 'w', newline='') as f:
        w = csv.writer(f)
        w.writerow(['address', 'name', 'kind', 'first seen'])
        for name in sorted(syms.addr, key=lambda n: syms.addr[n]):
            if syms.where[name] != 'library.csv':
                w.writerow([f'0x{syms.addr[name]:08x}', name, syms.kind[name], syms.where[name]])


if __name__ == '__main__':
    main()
