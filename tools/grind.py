"""Runs the search tools on the functions that are not byte-identical yet, keeps a record of what it has already
tried (ref/grind.json), and shows how far it has got. No AI involved: it only drives searchsrc.py, objdis.py,
cgtrace.py and match.py, keeps a change when the function gets closer and the rest of the file does not get worse,
and puts the file back when it does not.

    pythonw tools/grind.py            the window
    python tools/grind.py --once <hex address> [strategy] [auto_variants]    one round in the terminal
    python tools/grind.py --list      what the record holds

Strategies:
    decl    the order of the function's local declarations (the ones without an initialiser), which is what decides
            stack slots; random orders first, then swaps, 3-cycles and rotations around the best one
    auto    searchsrc.py's own `auto`: equivalent spellings of statements, declarations and conditions
    solve   cgtrace.py --solve: does not change anything, records how close a different register or stack order
            would get and what creation order it would need
"""
import ast, collections, csv, hashlib, itertools, json, math, os, pathlib, random, re, signal, subprocess, sys, tempfile, threading, time

ROOT = pathlib.Path(__file__).resolve().parent.parent
LEDGER = ROOT / 'ref' / 'grind.json'
MARK = re.compile(r'// FUNCTION: (0x[0-9a-f]+)')
MARK_NAME = re.compile(r'// FUNCTION: (0x[0-9a-f]+)\n[^(\n]*?(\w+)\s*\(')
PYTHON = sys.executable
CGPYTHON = ROOT / 'tools' / '.venv-mcp' / 'Scripts' / 'python.exe'   # cgtrace needs the debug-API venv
if sys.platform == 'darwin':  # there the compiler runs in wccemu.py, which needs no debug API
    CGPYTHON = pathlib.Path(sys.executable)
STRATEGIES = ('smart', 'decl', 'auto', 'solve')
VERIFY_VERSION = 2
SMART_NEAR_MISS = 5               # at or below this many differing instructions, a function is a near miss
SMART_DRY_ROUNDS = 8              # no-improvement auto/decl rounds before a normal function counts as saturated
SMART_DRY_VARIANTS = 100000       # ... or this many variants without any improvement
SMART_NEAR_DRY_ROUNDS = 12        # near misses get more chances
SMART_NEAR_DRY_VARIANTS = 150000


# --------------------------------------------------------------------------- the work queue and the record

def sources():
    """address -> the source file whose marker claims it"""
    out = {}
    for path in sorted(ROOT.joinpath('src').rglob('*.c')):
        if path.parent.name.startswith('_tmp'):
            continue
        for addr in MARK.findall(path.read_bytes().decode('latin-1')):
            out[int(addr, 16)] = path
    return out


def queue():
    """the functions that have source but are not byte-identical, worst score first"""
    files = sources()
    out = []
    for row in csv.DictReader(open(ROOT / 'docs' / 'functions.csv')):
        addr = int(row['address'], 16)
        if row['status'] == 'nonmatching' and addr in files:
            out.append({'addr': addr, 'name': row['name'], 'size': int(row['size']),
                        'score': float(row['score'] or 0), 'file': files[addr]})
    return sorted(out, key=lambda f: f['score'])


def load():
    try:
        return json.loads(LEDGER.read_text())
    except (OSError, ValueError):
        return {}


def save(record):
    LEDGER.parent.mkdir(exist_ok=True)
    LEDGER.write_text(json.dumps(record, indent=1, sort_keys=True))


def entry(record, function):
    key = '0x%x' % function['addr']
    e = record.setdefault(key, {})
    e.setdefault('name', function['name'])
    e.setdefault('file', str(function['file'].relative_to(ROOT)).replace('\\', '/'))
    e.setdefault('rounds', [])
    e.setdefault('tried', 0)
    return e


# --------------------------------------------------------------------------- measuring

CHILD = {}          # the tool a round is running right now, so Stop can end it at once


def _job_count(pid):
    """(done, total) from the jobs.py progress file of a running tool, or None."""
    try:
        data = json.loads((pathlib.Path(tempfile.gettempdir()) / 'fr3-re-jobs' / f'{pid}.json').read_text())
        return data.get('done', 0), data.get('total', 0)
    except (OSError, ValueError):
        return None


def run(args, cwd=ROOT, timeout=3600, progress=None, extra_env=None):
    """Run one of our tools. The process is remembered so kill_child() can end it (and its own workers)
    mid-search, and nothing new starts once a stop has been asked for. With `progress`, poll the child's
    jobs.py file while it runs and call progress(done, total)."""
    if CHILD.get('stop'):
        return ''
    env = os.environ.copy()
    if extra_env:
        env.update(extra_env)
    if os.name == 'nt':
        env.setdefault('FR3_NO_WINDOW', '1')
        child = subprocess.Popen([str(a) for a in args], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                 text=True, cwd=str(cwd), env=env, creationflags=0x08000000)  # CREATE_NO_WINDOW
    else:
        child = subprocess.Popen([str(a) for a in args], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                 text=True, cwd=str(cwd), env=env, start_new_session=True)  # a group of its own, for kill_child()
    CHILD['process'] = child
    out, deadline = None, time.time() + timeout
    try:
        while True:
            try:
                out, _ = child.communicate(timeout=0.25 if progress else timeout)
                break
            except subprocess.TimeoutExpired:
                if not progress:
                    kill_child()
                    out = ''
                    break
                count = _job_count(child.pid)
                if count:
                    progress(*count)
                if time.time() >= deadline:
                    kill_child()
                    out = ''
                    break
        if out is not None and progress:
            count = _job_count(child.pid)
            if count:
                progress(*count)
    finally:
        CHILD.pop('process', None)
    return out or ''


def kill_child():
    """End the tool that is running, with the worker processes and compilers it started."""
    CHILD['stop'] = CHILD['killed'] = True
    child = CHILD.get('process')
    if child and child.poll() is None:
        if os.name == 'nt':
            subprocess.run(['taskkill', '/T', '/F', '/PID', str(child.pid)], capture_output=True, creationflags=0x08000000)
        else:
            os.killpg(child.pid, signal.SIGKILL)


def differences(path):
    """address -> differing instructions, for every function of one file (one compile)"""
    out = {}
    for line in run([PYTHON, 'tools/objdis.py', path.relative_to(ROOT)]).splitlines():
        m = re.match(r'\s*(\d+) of\s+(\d+)\s+(0x[0-9a-f]+)', line)
        if m:
            out[int(m[3], 16)] = int(m[1])
    return out


def layout_drift(path):
    """First function whose compiled offset from the start of _TEXT differs from the original's address."""
    try:
        import match
        obj = match.compile_c(path)
        code, relocs, publics = match.parse_obj(obj)
        text = path.read_bytes().decode('latin-1').replace('\r\n', '\n')
        marks = match.MARK.findall(text)
        if not marks:
            return None
        start = match.text_start(text, publics)
        for a, name in marks:
            a = int(a, 16)
            pub = publics.get(name + '_')
            if not pub:
                continue
            delta = pub[1] - (a - start)
            if delta:
                return {'address': a, 'name': name, 'bytes': delta}
    except (Exception, SystemExit):
        return None
    return None


def verify_match(path, addr, text=None):
    """Run match.py on the file and parse the result for one function: bytes, relocations and file data."""
    if text is None:
        text = run([PYTHON, 'tools/match.py', path.relative_to(ROOT), '-v'])
    function_ok, seen, current = False, False, None
    relocations, data_errors, file_errors = [], [], []
    for line in text.splitlines():
        m = re.match(r'\s*(OK\s+)?([\d.]+)%\s+0x([0-9a-fA-F]+)\s+', line)
        if m:
            current = int(m[3], 16)
            if current == addr:
                seen = True
                function_ok = bool(m[1]) and float(m[2]) == 100.0
            continue
        if current == addr:
            rm = re.match(r'\s*relocation:\s*(.*)$', line)
            if rm:
                relocations.append(rm[1].strip())
        dm = re.match(r'\s*data:\s*(.*)$', line)
        if dm:
            data_errors.append(dm[1].strip())
        elif re.match(r'\s{2}\S.*\.c:\s', line):
            file_errors.append(line.strip())
    if not seen:
        tail = text.strip().splitlines()
        data_errors.append('match.py did not report this function' + (': ' + tail[-1] if tail else ''))
    drift = layout_drift(path) if not function_ok or data_errors else None
    return {'seen': seen, 'function_ok': function_ok and not file_errors, 'relocations': relocations,
            'data_errors': data_errors, 'file_errors': file_errors, 'drift': drift}


# --------------------------------------------------------------------------- the function's text

def body_of(path, addr):
    """the function's text after its marker line, and where it sits in the file"""
    text = path.read_bytes().decode('latin-1').replace('\r\n', '\n')
    start = text.index('// FUNCTION: 0x%x\n' % addr)
    end = text.find('// FUNCTION:', start + 5)
    end = len(text) if end < 0 else end
    marker, rest = text[start:end].split('\n', 1)
    return text, start + len(marker) + 1, end, rest


def write_body(path, addr, new_body):
    text, start, end, _ = body_of(path, addr)
    out = text[:start] + new_body + text[end:]
    path.write_bytes(out.replace('\n', '\r\n').encode('latin-1'))


# --------------------------------------------------------------------------- the strategies

DECLARATION = re.compile(r'(\t+)((?:unsigned |signed |const |struct |static )*\w+(?:\s*\*+\s*|\s+))(\w+)((?:\[[^\]]*\])?)(?:\s*=\s*[^;]+)?;$')
NOT_TYPES = {'return', 'goto', 'else', 'case', 'typedef'}


def declarations(body):
    """local declaration lines (plain or initialised); reordering them moves stack slots and lifetimes"""
    out = []
    for i, line in enumerate(body.split('\n')):
        m = DECLARATION.fullmatch(line)
        if m and m[2].split()[0] not in NOT_TYPES:
            out.append(i)
    return out


def decl_variants(body, tried, count=600):
    """random orders first, then the neighbourhood of the order the file already has"""
    lines = body.split('\n')
    at = declarations(body)
    if len(at) < 3:
        return {}
    names = [lines[i] for i in at]
    out, seen = {}, set()

    def add(order, label):
        key = tuple(order)
        if key in seen or key == tuple(names):
            return
        seen.add(key)
        new = lines[:]
        for pos, line in zip(at, order):
            new[pos] = line
        out[label] = '\n'.join(new)

    if tried < 2000:                      # still exploring: random orders
        rng = random.Random(tried)
        target = min(count, max(0, math.factorial(len(names)) - 1))
        attempts = 0
        while len(out) < target and attempts < target * 50 + 100:
            attempts += 1
            order = names[:]
            rng.shuffle(order)
            add(order, 'random %d' % len(out))
    else:                                 # climbing: swaps, 3-cycles and rotations of the current order
        n = len(names)
        for i, j in itertools.combinations(range(n), 2):
            o = names[:]
            o[i], o[j] = o[j], o[i]
            add(o, 'swap %d %d' % (i, j))
        for i, j, k in itertools.permutations(range(n), 3):
            o = names[:]
            o[i], o[j], o[k] = o[j], o[k], o[i]
            add(o, 'cycle %d %d %d' % (i, j, k))
        for i in range(n):
            for j in range(i + 2, n + 1):
                for shift in range(1, j - i):
                    o = names[:]
                    run_ = o[i:j]
                    o[i:j] = run_[shift:] + run_[:shift]
                    add(o, 'rot %d:%d %d' % (i, j, shift))
    return out


def search_variants(path, addr, variants, progress=None):
    """score a set of whole-function texts with searchsrc.py; returns (best score, label, text)"""
    listing = ROOT / 'ref' / ('grind-%x.py' % addr)
    listing.parent.mkdir(exist_ok=True)
    listing.write_text('variants = ' + repr(variants))
    try:
        out = run([PYTHON, 'tools/searchsrc.py', path.relative_to(ROOT), '0x%x' % addr, listing.relative_to(ROOT)], progress=progress)
    finally:
        listing.unlink(missing_ok=True)
    best = (9999, None)
    for line in out.splitlines():
        m = re.match(r'\s*(\d+) instr\s+(\S.*)', line)
        if m and m[2] != 'unchanged' and int(m[1]) < best[0]:
            best = (int(m[1]), m[2].strip())
    return best[0], best[1], variants.get(best[1])


def search_auto(path, addr, budget, progress=None, seed=None):
    """searchsrc.py's own auto mode; returns (best score, the changes it printed)"""
    extra_env = {'FR3_SEARCH_SEED': str(seed)} if seed is not None else None
    out = run([PYTHON, 'tools/searchsrc.py', path.relative_to(ROOT), '0x%x' % addr, 'auto', budget],
              progress=progress, extra_env=extra_env)
    best, changes, current = 9999, [], None
    for line in out.splitlines():
        m = re.match(r'\s*(\d+) instr\s*$', line)
        if m:
            if current is not None and current[0] < best:
                best, changes = current
            current = (int(m[1]), [])
            continue
        m = re.match(r"\s+('.*')(?: #\d+)?$", line)      # the old text
        if m and current:
            current[1].append([ast.literal_eval(m[1])])
            continue
        m = re.match(r"\s+-> ('.*')$", line)             # what replaces it
        if m and current and current[1]:
            current[1][-1].append(ast.literal_eval(m[1]))
    if current is not None and current[0] < best:
        best, changes = current
    changes = [c for c in changes if len(c) == 2]
    tried = int(next((m[1] for m in (re.match(r'(\d+) variants', l) for l in out.splitlines()) if m), budget))
    return best, changes, tried


def apply_changes(body, changes):
    out = body
    for old, new in changes:
        if old not in out:
            return None
        out = out.replace(old, new)
    return out


def previous_function(path, drift_addr):
    """The source function immediately before a drifted address (the one whose compiled size must be wrong)."""
    try:
        text = path.read_bytes().decode('latin-1').replace('\r\n', '\n')
        prev = None
        for a, name in MARK_NAME.findall(text):
            a = int(a, 16)
            if a < drift_addr:
                prev = (a, name)
            else:
                break
        return prev
    except OSError:
        return None


def task_for(path, addr, name=None):
    """A queue-shaped function record for an address, even when it is not currently in docs/functions.csv as nonmatching."""
    row = None
    csv_path = ROOT / 'docs' / 'functions.csv'
    try:
        for r in csv.DictReader(open(csv_path)):
            if int(r['address'], 16) == addr:
                row = r
                break
    except OSError:
        pass
    return {'addr': addr, 'name': (row['name'] if row else (name or '0x%x' % addr)),
            'size': int(row['size']) if row else 0,
            'score': float(row['score'] or 0) if row else 0.0, 'file': path}


def _ident(sym):
    if not sym or sym.startswith('L$') or sym.startswith('__'):
        return None
    s = sym
    if s.endswith('_'):
        s = s[:-1]
    if s.startswith('_'):
        s = s[1:]
    return s if re.fullmatch(r'[A-Za-z_]\w*', s) else None


def _address_candidates():
    """address -> set of source identifiers that can name it."""
    out = collections.defaultdict(set)
    try:
        for r in csv.DictReader(open(ROOT / 'docs' / 'functions.csv')):
            a = int(r['address'], 16)
            if r['name']:
                out[a].add(r['name'])
    except OSError:
        pass
    for filename in ('symbols.csv', 'library.csv'):
        try:
            for r in csv.DictReader(open(ROOT / 'docs' / filename)):
                ident = _ident(r.get('name', ''))
                if ident:
                    out[int(r['address'], 16)].add(ident)
        except (OSError, ValueError):
            pass
    try:
        for path in (ROOT / 'src').rglob('*.c'):
            if path.parent.name.startswith('_tmp'):
                continue
            text = path.read_bytes().decode('latin-1')
            for a, name in MARK_NAME.findall(text):
                out[int(a, 16)].add(name)
    except OSError:
        pass
    return out


def auto_repair(function, e, record, log=print):
    """Try small mechanical fixes for rejected byte-identical functions: missing initialisers and wrong symbol names."""
    path, addr = function['file'], function['addr']
    changed = False
    if e.get('verified') is True or e.get('drift'):
        return False
    try:
        sig = hashlib.sha1(path.read_bytes() + repr((e.get('relocations'), e.get('data_errors'), e.get('drift'))).encode()).hexdigest()
    except OSError:
        return False
    if e.get('repair_tried') == sig:
        return False
    e['repair_tried'] = sig

    # 1. "uninitialised here but initialised in the original: give it an initialiser"
    for msg in list(e.get('data_errors') or []):
        m = re.match(r'(\S+) at 0x[0-9a-f]+ is uninitialised here but initialised in the original: give it an initialiser', msg)
        if not m:
            continue
        ident = _ident(m[1])
        if not ident:
            continue
        text = path.read_bytes().decode('latin-1').replace('\r\n', '\n')
        pat = re.compile(r'(?m)^(\s*[^\n;=]*\b' + re.escape(ident) + r'\s*(?:\[[^\]]*\])?)(\s*;)\s*$')
        matches = list(pat.finditer(text))
        if len(matches) != 1:
            continue
        decl = matches[0].group(1)
        init = ' = {0}' if '[' in decl else ' = 0'
        new_text = text[:matches[0].start()] + decl + init + ';' + text[matches[0].end():]
        backup = path.read_bytes()
        path.write_bytes(new_text.replace('\n', '\r\n').encode('latin-1'))
        result = verify_match(path, addr)
        if result['function_ok'] or result['seen'] and len(result['data_errors']) < len(e.get('data_errors') or []):
            apply_verification(e, result)
            e['solved'] = e.get('best') == 0 and e.get('verified') is True
            log('  AUTO-FIX: initialised %s' % ident)
            changed = True
        else:
            path.write_bytes(backup)
            break

    # 2. wrong known symbol names in relocations
    for _ in range(6):
        if e.get('verified') is True or e.get('drift'):
            break
        rels = list(e.get('relocations') or [])
        if not rels:
            break
        candidates = _address_candidates()
        _, _, _, body = body_of(path, addr)
        fixed = False
        for msg in rels:
            alias = False   # an old name for the right address: its declaration and other uses change too
            m = re.match(r'(\S+) is 0x[0-9a-f]+ \(.*?\) but the original uses 0x([0-9a-f]+) here$', msg)
            if m:
                old_sym, target = m[1], int(m[2], 16)
            else:
                m = re.match(r'0x([0-9a-f]+) is already .*?, but this code calls it (\S+)$', msg)
                if not m:
                    continue
                target, old_sym, alias = int(m[1], 16), m[2], True
            old_ident = _ident(old_sym)
            if not old_ident or not re.search(r'\b' + re.escape(old_ident) + r'\b', body):
                continue
            cands = sorted(c for c in candidates.get(target, ()) if c and c != old_ident)
            for cand in cands:
                backup = path.read_bytes()
                word = r'\b' + re.escape(old_ident) + r'\b'
                if alias:
                    path.write_bytes(re.sub(word, cand, backup.decode('latin-1')).encode('latin-1'))
                else:
                    write_body(path, addr, re.sub(word, cand, body))
                result = verify_match(path, addr)
                # no report (it didn't compile) also means no relocation errors: that is not an improvement
                better = result['function_ok'] or (result['seen'] and not result.get('drift') and len(result['relocations']) < len(rels))
                if better:
                    apply_verification(e, result)
                    e['solved'] = e.get('best') == 0 and e.get('verified') is True
                    log('  AUTO-FIX: relocation %s -> %s (original target 0x%x)' % (old_ident, cand, target))
                    changed = True
                    fixed = True
                    break
                path.write_bytes(backup)
            if fixed:
                break
        if not fixed:
            break
    save(record)
    return changed


def apply_verification(e, result):
    e['verified'] = result['function_ok']
    e['relocations'] = result['relocations']
    e['data_errors'] = result['data_errors']
    e['file_errors'] = result['file_errors']
    e['drift'] = result.get('drift')
    e['data_ok'] = not result['data_errors']
    e['checked'] = time.strftime('%Y-%m-%d %H:%M')
    e['verifier'] = VERIFY_VERSION


def smart_round(function, record, log=print, auto_variants=None, progress=None, force=False):
    """Try cheap declaration orders, then auto spellings; keep going while a round improves the function.
    Functions whose search has stopped improving are marked saturated and skipped on later runs until their
    source changes; `force` (Selected function only) gives a stalled function one more fresh-seed attempt."""
    changed = False
    e = record.get('0x%x' % function['addr'], {})
    _, _, _, body = body_of(function['file'], function['addr'])
    body_sig = hashlib.sha1(body.encode('latin-1')).hexdigest()
    if e.get('saturated') is True:
        if e.get('stalled_body') and e['stalled_body'] != body_sig:
            log('  source changed since it was saturated: giving it another chance')
            e['saturated'] = False
            e['dry_rounds'] = 0
            e['dry_variants'] = 0
            e.pop('stalled_body', None)
            e.pop('sat_when', None)
            save(record)
        elif not e.get('stalled_body'):
            e['stalled_body'] = body_sig
            save(record)
    elif e.get('best') not in (None, 0) and saturation_met(e):
        e['saturated'] = True
        e['stalled_body'] = body_sig
        e['sat_when'] = time.strftime('%Y-%m-%d %H:%M')
        save(record)
    if e.get('best') != 0 and (e.get('decl_body') != body_sig or e.get('decl_version') != 2):
        kept = round_of(function, 'decl', record, log, auto_variants, progress)
        changed = changed or kept
        e = record.get('0x%x' % function['addr'], {})
        e['decl_body'] = body_sig
        e['decl_version'] = 2
        save(record)
    if e.get('best') == 0 and e.get('verified') is False and not e.get('drift'):
        changed = auto_repair(function, e, record, log) or changed
    e = record.get('0x%x' % function['addr'], {})
    if e.get('solved') is True and e.get('verified') is True:
        return changed
    if e.get('verified') is False and e.get('drift'):
        return changed
    if e.get('saturated') is True and not force:
        dr, dv = dry_state(e)
        log('  saturated: no improvement in %d rounds / %d variants; skipping (source unchanged; pick the row and press "Selected function only" to force one fresh-seed retry)'
            % (dr, dv))
        return changed
    if force and e.get('saturated') is True:
        log('  forced retry of a saturated function (one fresh seed)')
    near_miss = isinstance(e.get('best'), int) and 0 < e['best'] <= SMART_NEAR_MISS
    no_progress_left = 3 if near_miss else 1
    for _ in range(5):
        if CHILD.get('stop'):
            break
        e = record.get('0x%x' % function['addr'], {})
        if e.get('solved') is True and e.get('verified') is True:
            break
        if e.get('verified') is False and e.get('drift'):
            break
        if e.get('best') == 0 and e.get('verified') is False:
            changed = auto_repair(function, e, record, log) or changed
            e = record.get('0x%x' % function['addr'], {})
            if e.get('verified') is False:
                break
        kept = round_of(function, 'auto', record, log, auto_variants, progress)
        changed = changed or kept
        e = record.get('0x%x' % function['addr'], {})
        if e.get('best') == 0 and e.get('verified') is False:
            changed = auto_repair(function, e, record, log) or changed
        if e.get('saturated') is True:
            log('  no further auto rounds: saturated')
            break
        if not kept:
            no_progress_left -= 1
            if no_progress_left <= 0:
                break
    return changed


_SLOT_MD = None
_SLOT_ORIG = {}
SLOT_EBP = re.compile(r'ebp (?:\+ \w+\*\d )?([-+]) (0x[0-9a-f]+)')


def slot_quality(path, addr):
    """(differing instruction shapes, wrong stack slots) of our function against the original."""
    global _SLOT_MD
    import difflib, pefile
    from capstone import Cs, CS_ARCH_X86, CS_MODE_32
    import match
    if _SLOT_MD is None:
        _SLOT_MD = Cs(CS_ARCH_X86, CS_MODE_32)
    size = next(int(r['size']) for r in csv.DictReader(open(ROOT / 'docs' / 'functions.csv')) if int(r['address'], 16) == addr)
    key = (addr, size)
    if key not in _SLOT_ORIG:
        img = pefile.PE(str(ROOT / 'ghidra' / 'fr3.exe'), fast_load=True).get_memory_mapped_image()
        _SLOT_ORIG[key] = img[addr - 0x400000:addr - 0x400000 + size]
    O = slot_ins(_SLOT_ORIG[key], addr)
    obj = match.compile_c(path)
    code, relocs, publics = match.parse_obj(obj)
    text = path.read_bytes().decode('latin-1').replace('\r\n', '\n')
    name = next((n for a, n in MARK_NAME.findall(text) if int(a, 16) == addr), None)
    off = publics.get(name + '_', ('_TEXT', 0))[1] if name else 0
    N = slot_ins(code[off:off + size + 64], addr)[:len(O) + 40]
    sm = difflib.SequenceMatcher(None, [x[0] for x in O], [x[0] for x in N], autojunk=False)
    shape_bad = len(O) - sum(b.size for b in sm.get_matching_blocks())
    M = collections.defaultdict(collections.Counter)
    for b in sm.get_matching_blocks():
        for k in range(b.size):
            for o, n in zip(O[b.a + k][1], N[b.b + k][1]):
                M[o][n] += 1
    wrong = sum(1 for o in M if M[o].most_common(1)[0][0] != o)
    return shape_bad, wrong


def slot_ins(data, start):
    out = []
    for i in _SLOT_MD.disasm(data, start):
        s = i.mnemonic + ' ' + i.op_str
        offs = [int(m[1], 16) * (1 if m[0] == '+' else -1) for m in SLOT_EBP.findall(s)]
        shape = re.sub(r'0x[0-9a-f]{4,}', 'A', SLOT_EBP.sub('ebp+X', s))
        if i.mnemonic == 'jmp' or i.mnemonic.startswith('j') or i.mnemonic == 'call':
            shape = i.mnemonic
        out.append((shape, offs))
    return out


def dry_state(e):
    """(rounds, variants) spent since the last improvement; derived from older round records when not stored yet."""
    if isinstance(e.get('dry_rounds'), int) and isinstance(e.get('dry_variants'), int):
        return e['dry_rounds'], e['dry_variants']
    dry_rounds = dry_variants = 0
    for r in reversed(e.get('rounds', [])):
        if r.get('strategy') not in ('auto', 'decl'):
            continue
        if r.get('skipped') or r.get('stopped'):
            continue
        if r.get('kept') or r.get('beat') or r.get('sideways'):
            break
        dry_rounds += 1
        dry_variants += int(r.get('variants') or 0)
    return dry_rounds, dry_variants


def saturation_met(e):
    """True once random spelling/declaration search has stopped producing anything for too long."""
    best = e.get('best')
    near = isinstance(best, int) and 0 < best <= SMART_NEAR_MISS
    max_rounds = SMART_NEAR_DRY_ROUNDS if near else SMART_DRY_ROUNDS
    max_variants = SMART_NEAR_DRY_VARIANTS if near else SMART_DRY_VARIANTS
    dry_rounds, dry_variants = dry_state(e)
    return (dry_rounds >= 3 and dry_variants >= max_variants) or dry_rounds >= max_rounds


def auto_budget(e):
    """How many spellings one auto round may try: more for near misses and fresh functions, less for stagnant ones."""
    best = e.get('best')
    near = isinstance(best, int) and 0 < best <= SMART_NEAR_MISS
    tried = e.get('tried') or 0
    if near:
        return 20000 if tried >= 20000 else 4000
    if tried < 20000:
        return 2000
    dry_rounds, _ = dry_state(e)
    return 20000 if dry_rounds == 0 else 8000


# --------------------------------------------------------------------------- one round

def round_of(function, strategy, record, log=print, auto_variants=None, progress=None):
    """One go at one function. Keeps a change only when the function improves and nothing else in the file does
    worse; otherwise the file goes back as it was."""
    path, addr = function['file'], function['addr']
    e = entry(record, function)
    before_text = path.read_bytes()
    before = differences(path)
    previous = e.get('best') if isinstance(e.get('best'), int) else None
    current = before.get(addr)
    baseline = current if previous is None else min(previous, current if current is not None else previous)
    if previous is not None and current is not None and current < previous:
        e['previous_best'] = previous
    e['best'] = baseline
    best_note = '' if baseline is None else ', previous best %d' % baseline
    log('%s (%s): %s instructions differ%s, strategy %s' % (function['name'], path.name, before.get(addr), best_note, strategy))
    if before.get(addr) == 0:        # docs/functions.csv can be stale: a neighbour's length shifts the file
        result = verify_match(path, addr)
        e['verified'] = result['function_ok']
        e['relocations'] = result['relocations']
        e['data_errors'] = result['data_errors']
        e['file_errors'] = result['file_errors']
        e['drift'] = result.get('drift')
        e['data_ok'] = not result['data_errors']
        e['checked'] = time.strftime('%Y-%m-%d %H:%M')
        e['verifier'] = VERIFY_VERSION
        e['solved'] = result['function_ok']
        note = 'already byte-identical'
        if result['function_ok']:
            note += ': match.py OK'
        else:
            note += ': match.py rejects (%d relocation error(s))' % len(result['relocations'])
            if result.get('drift'):
                dr = result['drift']
                note += '; layout drift %+d bytes at 0x%x %s (fix the earlier differing function first)' % (dr['bytes'], dr['address'], dr['name'])
        if result['data_errors']:
            note += '; data/errors: %d' % len(result['data_errors'])
        e['rounds'].append({'strategy': 'none', 'variants': 0, 'best': 0, 'kept': False,
                            'note': note, 'verified': result['function_ok'],
                            'relocations': len(result['relocations']), 'data_errors': len(result['data_errors']),
                            'when': time.strftime('%Y-%m-%d %H:%M'), 'seconds': 0})
        log('  ' + note)
        if not result['function_ok'] and not result.get('drift'):
            auto_repair(function, e, record, log)
        save(record)
        return False
    started, tried, best, candidate = time.time(), 0, None, None
    beat = False
    new_count = None
    seed = None
    sideways = False
    before_slot = slot_quality(path, addr) if before.get(addr) is not None and 0 < before.get(addr) <= 5 else None

    if strategy == 'solve':
        if not CGPYTHON.exists():
            log('  cgtrace needs tools/.venv-mcp; skipped')
            return False
        out = run([CGPYTHON, 'tools/cgtrace.py', path.relative_to(ROOT), '0x%x' % addr, '--solve'], timeout=7200)
        floor = min((int(m) for m in re.findall(r'(\d+) instructions differ with', out)), default=None)
        order = next((l.strip() for l in out.splitlines() if l.strip().startswith('needed:')), None)
        e['rounds'].append({'strategy': 'solve', 'variants': 0, 'best': before.get(addr), 'floor': floor,
                            'needs': order, 'when': time.strftime('%Y-%m-%d %H:%M'),
                            'seconds': round(time.time() - started)})
        log('  reordering alone would leave %s' % floor)
        save(record)
        return False

    if CHILD.get('stop'):
        log('  stopped')
        save(record)
        return False
    _, _, _, body = body_of(path, addr)
    if strategy == 'decl':
        variants = decl_variants(body, e['tried'])
        if not variants:
            log('  fewer than three declarations without an initialiser: try the auto strategy instead')
            e['rounds'].append({'strategy': 'decl', 'variants': 0, 'best': before.get(addr), 'skipped': 'fewer than three plain declarations',
                                'when': time.strftime('%Y-%m-%d %H:%M'), 'seconds': 0})
            save(record)
            return False
        tried = len(variants)
        best, label, candidate = search_variants(path, addr, variants, progress)
        log('  %d orders tried, best %s (%s)' % (tried, best, label))
    else:
        budget = auto_variants if auto_variants is not None else auto_budget(e)
        seed = 1 + sum(1 for r in e.get('rounds', []) if r.get('strategy') == 'auto')
        best, changes, tried = search_auto(path, addr, budget, progress, seed=seed)
        candidate = apply_changes(body, changes) if changes else None
        log('  %d spellings tried, best %s (seed %d)' % (tried, best, seed))

    if CHILD.get('stop'):          # how many of the budget were really scored is unknown: count none
        log('  stopped')
        e['rounds'].append({'strategy': strategy, 'variants': 0, 'best': e.get('best'), 'kept': False,
                            'stopped': True, 'when': time.strftime('%Y-%m-%d %H:%M'),
                            'seconds': round(time.time() - started)})
        save(record)
        return False
    e['tried'] += tried
    kept = False
    if candidate is not None and best < (before.get(addr) or 9999):
        write_body(path, addr, candidate)
        after = differences(path)
        worse = [a for a, n in after.items() if n > before.get(a, 0)]
        accepted = after.get(addr, 9999) < before.get(addr, 9999) and not worse
        slot_after = None
        if not accepted and before_slot is not None and not worse and after.get(addr, 9999) == before.get(addr, 9999):
            slot_after = slot_quality(path, addr)
            accepted = slot_after < before_slot
            sideways = accepted
        if accepted:
            kept = True
            new_count = after.get(addr)
            beat = baseline is None or new_count < baseline
            if sideways:
                if e.get('best') is None or new_count < e['best']:
                    if e.get('best') is not None:
                        e['previous_best'] = e['best']
                    e['best'] = new_count
                e['verified'] = False
                e['solved'] = False
                e['relocations'] = []
                e['data_errors'] = []
                e['file_errors'] = []
                e['drift'] = None
                e['data_ok'] = None
                e['checked'] = time.strftime('%Y-%m-%d %H:%M')
                log('  sideways kept: %d instructions differ (previous best %s), wrong stack slots %d -> %d, shapes %d -> %d'
                    % (new_count, baseline, before_slot[1], slot_after[1], before_slot[0], slot_after[0]))
            elif new_count == 0:
                result = verify_match(path, addr)
                e['verified'] = result['function_ok']
                e['relocations'] = result['relocations']
                e['data_errors'] = result['data_errors']
                e['file_errors'] = result['file_errors']
                e['drift'] = result.get('drift')
                e['data_ok'] = not result['data_errors']
                e['checked'] = time.strftime('%Y-%m-%d %H:%M')
                e['verifier'] = VERIFY_VERSION
                suffix = ', match.py says OK' if result['function_ok'] else ', match.py rejects (%d relocation error(s))' % len(result['relocations'])
                if result.get('drift') and not result['function_ok']:
                    dr = result['drift']
                    suffix += '; layout drift %+d bytes at 0x%x %s' % (dr['bytes'], dr['address'], dr['name'])
                if result['data_errors']:
                    suffix += ', data/errors: %d' % len(result['data_errors'])
            else:
                e['verified'] = False
                e['relocations'] = []
                e['data_errors'] = []
                e['file_errors'] = []
                e['drift'] = None
                e['data_ok'] = None
                suffix = ''
            if not sideways:
                if beat:
                    if baseline is not None:
                        e['previous_best'] = baseline
                    e['best'] = new_count
                    old_text = 'none' if baseline is None else str(baseline)
                    log('  NEW BEST: %s instructions differ now (previous best %s)%s'
                        % (new_count, old_text, suffix))
                else:
                    log('  kept: %s instructions differ now (previous best %s)%s'
                        % (new_count, baseline, suffix))
            if new_count == 0 and e.get('verified') is False and not e.get('drift'):
                auto_repair(function, e, record, log)
        else:
            path.write_bytes(before_text)
            log('  put back (%s)' % ('other functions got worse' if worse else 'no better in the file'))
    round_record = {'strategy': strategy, 'variants': tried, 'best': e.get('best'), 'kept': kept,
                    'previous_best': baseline, 'beat': beat, 'differ': new_count,
                    'stopped': bool(CHILD.pop('killed', False)),
                    'when': time.strftime('%Y-%m-%d %H:%M'), 'seconds': round(time.time() - started)}
    if seed is not None:
        round_record['seed'] = seed
    if sideways:
        round_record['sideways'] = True
        round_record['slot_before'] = list(before_slot)
        round_record['slot_after'] = list(slot_after)
    newly_saturated = False
    if strategy in ('auto', 'decl') and not round_record.get('stopped'):
        dr, dv = dry_state(e)
        if kept or beat:
            dr, dv = 0, 0
            e['saturated'] = False
            e.pop('stalled_body', None)
            e.pop('sat_when', None)
        else:
            dr += 1
            dv += int(tried or 0)
        e['dry_rounds'], e['dry_variants'] = dr, dv
        if e.get('best') != 0 and saturation_met(e):
            if e.get('saturated') is not True:
                newly_saturated = True
            e['saturated'] = True
            e['stalled_body'] = hashlib.sha1(body.encode('latin-1')).hexdigest()
            e['sat_when'] = time.strftime('%Y-%m-%d %H:%M')
            round_record['saturated'] = True
    e['rounds'].append(round_record)
    e['solved'] = e.get('best') == 0 and e.get('verified') is True
    if newly_saturated:
        dr, dv = dry_state(e)
        log('  saturated: no improvement in %d rounds / %d variants; smart mode will skip it until the source changes or you force it' % (dr, dv))
    save(record)
    return kept


# --------------------------------------------------------------------------- the window

def gui():
    import tkinter as tk
    from tkinter import ttk

    record = load()
    work = queue()
    root = tk.Tk()
    root.title('fr3-re: grind the functions that still differ')
    root.geometry('1260x650')

    top = ttk.Frame(root, padding=8)
    top.pack(fill='x')
    state = tk.StringVar(value='idle')
    strategy = tk.StringVar(value='smart')
    auto_variants = tk.StringVar(value='')
    from_back = tk.BooleanVar(value=False)
    untried_only = tk.BooleanVar(value=False)
    running = threading.Event()

    ttk.Label(top, textvariable=state, width=70).grid(row=0, column=0, columnspan=4, sticky='w')
    bar = ttk.Progressbar(top, length=420, mode='determinate')
    bar.grid(row=1, column=0, columnspan=2, sticky='w', pady=4)
    totals = tk.StringVar()
    ttk.Label(top, textvariable=totals).grid(row=1, column=2, columnspan=2, sticky='w', padx=8)
    ttk.OptionMenu(top, strategy, 'smart', *STRATEGIES).grid(row=2, column=0, sticky='w')
    start = ttk.Button(top, text='Start')
    start.grid(row=2, column=1, sticky='w')
    stop = ttk.Button(top, text='Stop', state='disabled')
    stop.grid(row=2, column=2, sticky='w')
    once = ttk.Button(top, text='Selected function only')
    once.grid(row=2, column=3, sticky='w', padx=8)
    ttk.Label(top, text='auto variants (blank = auto):').grid(row=2, column=4, sticky='e', padx=(12, 2))
    ttk.Entry(top, textvariable=auto_variants, width=8).grid(row=2, column=5, sticky='w')
    ttk.Checkbutton(top, text='Start from back', variable=from_back).grid(row=2, column=6, sticky='w', padx=(12, 0))
    ttk.Checkbutton(top, text='Only untried', variable=untried_only).grid(row=2, column=7, sticky='w', padx=(12, 0))

    columns = ('addr', 'name', 'file', 'best', 'previous', 'match', 'tried', 'rounds', 'last')
    table = ttk.Treeview(root, columns=columns, show='headings', height=20)
    for c, w in zip(columns, (90, 220, 170, 60, 90, 110, 90, 60, 190)):
        table.heading(c, text={'addr': 'address', 'best': 'differ', 'previous': 'previous best', 'match': 'match.py',
                               'tried': 'variants tried', 'rounds': 'rounds', 'last': 'last run'}.get(c, c))
        table.column(c, width=w, anchor='w')
    table.pack(fill='both', expand=True, padx=8, pady=4)
    log_line = tk.StringVar()
    ttk.Label(root, textvariable=log_line, padding=6).pack(fill='x')

    def refresh():
        chosen = table.selection()
        table.delete(*table.get_children())
        done = differ = 0
        for f in work:
            e = record.get('0x%x' % f['addr'], {})
            best = e.get('best')
            previous = e.get('previous_best')
            if previous is None:
                for rr in reversed(e.get('rounds', [])):
                    if rr.get('previous_best') is not None:
                        previous = rr['previous_best']
                        break
            differ += best if isinstance(best, int) else 0
            done += 1 if e.get('solved') is True and e.get('verified') is True else 0
            if e.get('verified') is True:
                match_note = 'OK' + (' data!' if e.get('data_errors') else '')
            elif e.get('verified') is False:
                if e.get('drift'):
                    match_note = 'drift %+d' % e['drift']['bytes']
                elif e.get('relocations'):
                    match_note = 'reloc %d' % len(e['relocations'])
                elif e.get('data_errors'):
                    match_note = 'data!'
                else:
                    match_note = 'rejected'
            else:
                match_note = 'unverified' if best == 0 else ''
            stalled = e.get('saturated') is True or (isinstance(best, int) and best > 0 and saturation_met(e))
            if stalled and not (e.get('solved') is True and e.get('verified') is True):
                match_note = (match_note + ' stalled').strip()
            last = e['rounds'][-1] if e.get('rounds') else {}
            table.insert('', 'end', iid='0x%x' % f['addr'], values=(
                '0x%x' % f['addr'], f['name'], f['file'].name,
                '' if best is None else best, '' if previous is None else previous, match_note,
                e.get('tried', 0), len(e.get('rounds', [])),
                '%s %s%s' % (last.get('strategy', ''), last.get('when', ''),
                             ' kept' if last.get('kept') else (' stopped' if last.get('stopped') else
                             (' ' + last['skipped'] if last.get('skipped') else '')))))
        for iid in chosen:
            if table.exists(iid):
                table.selection_add(iid)
        bar['maximum'] = max(len(work), 1)
        bar['value'] = done
        totals.set('%d of %d verified matching in the record, %d instructions still differ (best known)'
                   % (done, len(work), differ))

    def ui(call, *args):                            # the worker thread touches Tk only through this
        try:
            root.after(0, call, *args)
        except RuntimeError:
            pass                                    # the window has been closed

    def log(text):
        ui(log_line.set, text)

    def buttons(busy):
        start['state'] = 'disabled' if busy else 'normal'
        once['state'] = 'disabled' if busy else 'normal'
        stop['state'] = 'normal' if busy else 'disabled'

    def done():
        running.clear()
        thread['it'] = None
        state.set('idle')
        buttons(False)
        refresh()

    def worker(only=None, auto_limit=None, reverse=False, only_untried=False):
        targets = list(reversed(work)) if reverse else list(work)
        if only_untried:
            targets = [f for f in targets if not record.get('0x%x' % f['addr'], {}).get('rounds')]
        pending = collections.deque([only] if only else targets)
        if only and only_untried and record.get('0x%x' % only['addr'], {}).get('rounds'):
            ui(log_line.set, '%s has already been tried; uncheck Only untried to force it' % only['name'])
            ui(done)
            return
        if not pending:
            ui(log_line.set, 'nothing to do: no untried functions match the current selection')
            ui(done)
            return
        attempts = {}
        changed_any = False
        forced_addr = only['addr'] if only else None

        def queue_culprit(f, e):
            """If rejection is layout drift, run the earlier function first, then retry f."""
            if e.get('solved') is True or e.get('verified') is not False or not e.get('drift'):
                return False
            dr = e['drift']
            prev = previous_function(f['file'], dr['address'])
            if not prev:
                return False
            pa, pname = prev
            if pa == f['addr']:
                return False
            sig = (f['addr'], dr['address'], dr['bytes'])
            if attempts.get(sig, 0) >= 2:
                return False
            attempts[sig] = attempts.get(sig, 0) + 1
            culprit = task_for(f['file'], pa, pname)
            pending.appendleft(f)
            pending.appendleft(culprit)
            ui(log_line.set, 'layout drift %+d at 0x%x: running earlier function %s (0x%x) first'
               % (dr['bytes'], dr['address'], culprit['name'], culprit['addr']))
            return True

        try:
            # Re-check old best-0 ledger entries once with the current verifier, without re-running identical work.
            match_cache = {}
            for f in list(pending):
                if not running.is_set():
                    break
                key = '0x%x' % f['addr']
                e = record.get(key, {})
                if e.get('best') == 0 and e.get('verifier') != VERIFY_VERSION:
                    if f['file'] not in match_cache:
                        match_cache[f['file']] = run([PYTHON, 'tools/match.py', f['file'].relative_to(ROOT), '-v'])
                    result = verify_match(f['file'], f['addr'], text=match_cache[f['file']])
                    apply_verification(e, result)
                    e['solved'] = result['function_ok']
                    save(record)
            if match_cache:
                ui(refresh)
            while pending:
                if not running.is_set():
                    break
                f = pending.popleft()
                key = '0x%x' % f['addr']
                e = record.get(key, {})
                if e.get('solved') is True and e.get('verified') is True:
                    continue
                if queue_culprit(f, e):
                    continue
                ui(log_line.set, 'working on %s' % f['name'])
                ui(state.set, '%s  (0x%x)' % (f['name'], f['addr']))

                def show_progress(done, total):
                    ui(state.set, '%s  (0x%x)  variants tried: %d / %d' % (f['name'], f['addr'], done, total))

                if strategy.get() == 'smart':
                    changed = smart_round(f, record, log, auto_limit, show_progress, force=(f['addr'] == forced_addr))
                else:
                    changed = round_of(f, strategy.get(), record, log, auto_limit, show_progress)
                changed_any = changed_any or changed
                ui(refresh)
                e = record.get(key, {})
                queue_culprit(f, e)
            if changed_any and not CHILD.get('stop'):
                ui(log_line.set, 'refreshing docs/functions.csv and progress...')
                run([PYTHON, 'tools/match.py'])
                run([PYTHON, 'tools/progress.py'])
        finally:
            ui(done)

    def go(only=None):
        if thread['it'] and thread['it'].is_alive():
            log_line.set('still busy with the function above; press Stop first')
            return
        text = auto_variants.get().strip()
        auto_limit = None
        if text:
            try:
                auto_limit = int(text)
            except ValueError:
                auto_limit = 0
            if auto_limit <= 0:
                log_line.set('auto variants must be a positive number, or blank for automatic')
                return
        CHILD.pop('stop', None)
        CHILD.pop('killed', None)
        running.set()
        buttons(True)
        thread['it'] = threading.Thread(target=worker, args=(only, auto_limit, from_back.get(), untried_only.get()), daemon=True)
        thread['it'].start()

    def halt():
        running.clear()                             # no more functions after this one
        state.set('stopping')
        stop['state'] = 'disabled'
        threading.Thread(target=kill_child, daemon=True).start()  # and end the search running now

    def selected():
        """the function whose row is picked in the table, if any"""
        chosen = set(table.selection())
        return next((f for f in work if '0x%x' % f['addr'] in chosen), None)

    def go_one():
        f = selected()
        if f is None:
            log_line.set('pick a row in the table first')
            return
        e = record.get('0x%x' % f['addr'], {})
        if e.get('solved') is True and e.get('verified') is True:
            log_line.set('%s already matches; nothing to do' % f['name'])
            return
        go(f)

    thread = {'it': None}
    start['command'] = lambda: go()
    stop['command'] = halt
    once['command'] = go_one
    table.bind('<Double-1>', lambda _event: go_one())
    refresh()
    root.mainloop()


# --------------------------------------------------------------------------- terminal

def main():
    args = sys.argv[1:]
    if args and args[0] == '--list':
        record = load()
        for key, e in sorted(record.items(), key=lambda kv: -(kv[1].get('best') or 0)):
            match = ''
            if e.get('verified') is True:
                match = '  OK' + (' (data!)' if e.get('data_errors') else '')
            elif e.get('verified') is False:
                match = '  rejected: reloc %d, data %d' % (len(e.get('relocations') or []), len(e.get('data_errors') or []))
                if e.get('drift'):
                    match += ', layout drift %+d at 0x%x %s' % (e['drift']['bytes'], e['drift']['address'], e['drift']['name'])
            elif e.get('best') == 0:
                match = '  unverified'
            if e.get('solved') is not True and (e.get('saturated') is True or (isinstance(e.get('best'), int) and e['best'] > 0 and saturation_met(e))):
                match += '  stalled'
            print('%-10s %-40s best %-5s %6d variants, %d rounds%s' %
                  (key, e.get('name', ''), e.get('best'), e.get('tried', 0), len(e.get('rounds', [])), match))
        return
    if args and args[0] == '--once':
        addr = int(args[1], 16)
        strategy = args[2] if len(args) > 2 else 'decl'
        auto_limit = None
        if len(args) > 3:
            try:
                auto_limit = int(args[3])
            except ValueError:
                auto_limit = 0
            if auto_limit <= 0:
                sys.exit('auto variants must be a positive integer')
        function = next((f for f in queue() if f['addr'] == addr), None)
        if not function:
            sys.exit('0x%x is not a function with source that still differs' % addr)
        record = load()
        round_of(function, strategy, record, auto_variants=auto_limit)
        return
    gui()


if __name__ == '__main__':
    main()
