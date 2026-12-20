"""Runs the search tools on the functions that are not byte-identical yet, keeps a record of what it has already
tried (ref/grind.json), and shows how far it has got. No AI involved: it only drives searchsrc.py, objdis.py,
cgtrace.py and match.py, keeps a change when the function gets closer and the rest of the file does not get worse,
and puts the file back when it does not.

    pythonw tools/grind.py            the window
    python tools/grind.py --once <hex address> [strategy]    one round in the terminal
    python tools/grind.py --list      what the record holds

Strategies:
    decl    the order of the function's local declarations (the ones without an initialiser), which is what decides
            stack slots; random orders first, then swaps, 3-cycles and rotations around the best one
    auto    searchsrc.py's own `auto`: equivalent spellings of statements, declarations and conditions
    solve   cgtrace.py --solve: does not change anything, records how close a different register or stack order
            would get and what creation order it would need
"""
import ast, csv, itertools, json, os, pathlib, random, re, subprocess, sys, threading, time

ROOT = pathlib.Path(__file__).resolve().parent.parent
LEDGER = ROOT / 'ref' / 'grind.json'
MARK = re.compile(r'// FUNCTION: (0x[0-9a-f]+)')
PYTHON = sys.executable
CGPYTHON = ROOT / 'tools' / '.venv-mcp' / 'Scripts' / 'python.exe'   # cgtrace needs the debug-API venv
STRATEGIES = ('decl', 'auto', 'solve')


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


def run(args, cwd=ROOT, timeout=3600):
    """Run one of our tools. The process is remembered so kill_child() can end it (and its own workers)
    mid-search, and nothing new starts once a stop has been asked for."""
    if CHILD.get('stop'):
        return ''
    child = subprocess.Popen([str(a) for a in args], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                             text=True, cwd=str(cwd))
    CHILD['process'] = child
    try:
        out, _ = child.communicate(timeout=timeout)
    except subprocess.TimeoutExpired:
        kill_child()
        out = ''
    finally:
        CHILD.pop('process', None)
    return out or ''


def kill_child():
    """End the tool that is running, with the worker processes and compilers it started."""
    CHILD['stop'] = CHILD['killed'] = True
    child = CHILD.get('process')
    if child and child.poll() is None:
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(child.pid)], capture_output=True)


def differences(path):
    """address -> differing instructions, for every function of one file (one compile)"""
    out = {}
    for line in run([PYTHON, 'tools/objdis.py', path.relative_to(ROOT)]).splitlines():
        m = re.match(r'\s*(\d+) of\s+(\d+)\s+(0x[0-9a-f]+)', line)
        if m:
            out[int(m[3], 16)] = int(m[1])
    return out


def matching(path):
    """the addresses match.py calls OK in this file (bytes and relocations both)"""
    text = run([PYTHON, 'tools/match.py', path.relative_to(ROOT)])
    return {int(m, 16) for m in re.findall(r'OK\s+100\.00%\s+(0x[0-9a-f]+)', text)}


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

DECLARATION = re.compile(r'(\t+)((?:unsigned |signed |const |struct )*\w+(?:\s*\*+\s*|\s+))(\w+);$')


def declarations(body):
    """the lines that only declare a local (no initialiser): reordering them is safe and moves stack slots"""
    return [i for i, line in enumerate(body.split('\n')) if DECLARATION.fullmatch(line)]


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
        while len(out) < count:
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


def search_variants(path, addr, variants):
    """score a set of whole-function texts with searchsrc.py; returns (best score, label, text)"""
    listing = ROOT / 'ref' / ('grind-%x.py' % addr)
    listing.parent.mkdir(exist_ok=True)
    listing.write_text('variants = ' + repr(variants))
    try:
        out = run([PYTHON, 'tools/searchsrc.py', path.relative_to(ROOT), '0x%x' % addr, listing.relative_to(ROOT)])
    finally:
        listing.unlink(missing_ok=True)
    best = (9999, None)
    for line in out.splitlines():
        m = re.match(r'\s*(\d+) instr\s+(\S.*)', line)
        if m and m[2] != 'unchanged' and int(m[1]) < best[0]:
            best = (int(m[1]), m[2].strip())
    return best[0], best[1], variants.get(best[1])


def search_auto(path, addr, budget):
    """searchsrc.py's own auto mode; returns (best score, the changes it printed)"""
    out = run([PYTHON, 'tools/searchsrc.py', path.relative_to(ROOT), '0x%x' % addr, 'auto', budget])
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


# --------------------------------------------------------------------------- one round

def round_of(function, strategy, record, log=print):
    """One go at one function. Keeps a change only when the function improves and nothing else in the file does
    worse; otherwise the file goes back as it was."""
    path, addr = function['file'], function['addr']
    e = entry(record, function)
    before_text = path.read_bytes()
    before = differences(path)
    e['best'] = before.get(addr)
    log('%s (%s): %s instructions differ, strategy %s' % (function['name'], path.name, before.get(addr), strategy))
    if before.get(addr) == 0:        # docs/functions.csv can be stale: a neighbour's length shifts the file
        e['solved'] = True
        e['rounds'].append({'strategy': 'none', 'variants': 0, 'best': 0, 'kept': False,
                            'note': 'already byte-identical', 'when': time.strftime('%Y-%m-%d %H:%M'), 'seconds': 0})
        log('  already byte-identical: nothing to search for')
        save(record)
        return False
    started, tried, best, candidate = time.time(), 0, None, None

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
        best, label, candidate = search_variants(path, addr, variants)
        log('  %d orders tried, best %s (%s)' % (tried, best, label))
    else:
        budget = 2000 if e['tried'] < 20000 else 20000
        best, changes, tried = search_auto(path, addr, budget)
        candidate = apply_changes(body, changes) if changes else None
        log('  %d spellings tried, best %s' % (tried, best))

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
        if after.get(addr, 9999) < before.get(addr, 9999) and not worse:
            ok = matching(path)
            kept = True
            e['best'] = after.get(addr)
            log('  kept: %s instructions differ now%s' % (after.get(addr), ', match.py says OK' if addr in ok else ''))
        else:
            path.write_bytes(before_text)
            log('  put back (%s)' % ('other functions got worse' if worse else 'no better in the file'))
    e['rounds'].append({'strategy': strategy, 'variants': tried, 'best': e.get('best'), 'kept': kept,
                        'stopped': bool(CHILD.pop('killed', False)),
                        'when': time.strftime('%Y-%m-%d %H:%M'), 'seconds': round(time.time() - started)})
    e['solved'] = e.get('best') == 0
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
    root.geometry('1000x620')

    top = ttk.Frame(root, padding=8)
    top.pack(fill='x')
    state = tk.StringVar(value='idle')
    strategy = tk.StringVar(value='auto')
    running = threading.Event()

    ttk.Label(top, textvariable=state, width=70).grid(row=0, column=0, columnspan=4, sticky='w')
    bar = ttk.Progressbar(top, length=420, mode='determinate')
    bar.grid(row=1, column=0, columnspan=2, sticky='w', pady=4)
    totals = tk.StringVar()
    ttk.Label(top, textvariable=totals).grid(row=1, column=2, columnspan=2, sticky='w', padx=8)
    ttk.OptionMenu(top, strategy, 'auto', *STRATEGIES).grid(row=2, column=0, sticky='w')
    start = ttk.Button(top, text='Start')
    start.grid(row=2, column=1, sticky='w')
    stop = ttk.Button(top, text='Stop', state='disabled')
    stop.grid(row=2, column=2, sticky='w')
    once = ttk.Button(top, text='Selected function only')
    once.grid(row=2, column=3, sticky='w', padx=8)

    columns = ('addr', 'name', 'file', 'best', 'tried', 'rounds', 'last')
    table = ttk.Treeview(root, columns=columns, show='headings', height=20)
    for c, w in zip(columns, (90, 250, 200, 70, 90, 70, 190)):
        table.heading(c, text={'addr': 'address', 'best': 'differ', 'tried': 'variants tried',
                               'rounds': 'rounds', 'last': 'last run'}.get(c, c))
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
            differ += best if isinstance(best, int) else 0
            done += 1 if best == 0 else 0
            last = e['rounds'][-1] if e.get('rounds') else {}
            table.insert('', 'end', iid='0x%x' % f['addr'], values=(
                '0x%x' % f['addr'], f['name'], f['file'].name,
                '' if best is None else best, e.get('tried', 0), len(e.get('rounds', [])),
                '%s %s%s' % (last.get('strategy', ''), last.get('when', ''),
                             ' kept' if last.get('kept') else (' stopped' if last.get('stopped') else
                             (' ' + last['skipped'] if last.get('skipped') else '')))))
        for iid in chosen:
            if table.exists(iid):
                table.selection_add(iid)
        bar['maximum'] = max(len(work), 1)
        bar['value'] = done
        totals.set('%d of %d byte-identical in the record, %d instructions still differ'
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

    def worker(only=None):
        try:
            for f in ([only] if only else work):
                if not running.is_set():
                    break
                ui(log_line.set, 'working on %s' % f['name'])
                e = record.get('0x%x' % f['addr'], {})
                if e.get('best') == 0:
                    continue
                ui(state.set, '%s  (0x%x)' % (f['name'], f['addr']))
                round_of(f, strategy.get(), record, log)
                ui(refresh)
        finally:
            ui(done)

    def go(only=None):
        if thread['it'] and thread['it'].is_alive():
            log_line.set('still busy with the function above; press Stop first')
            return
        CHILD.pop('stop', None)
        CHILD.pop('killed', None)
        running.set()
        buttons(True)
        thread['it'] = threading.Thread(target=worker, args=(only,), daemon=True)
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
        if record.get('0x%x' % f['addr'], {}).get('best') == 0:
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
            print('%-10s %-40s best %-5s %6d variants, %d rounds' %
                  (key, e.get('name', ''), e.get('best'), e.get('tried', 0), len(e.get('rounds', []))))
        return
    if args and args[0] == '--once':
        addr = int(args[1], 16)
        strategy = args[2] if len(args) > 2 else 'decl'
        function = next((f for f in queue() if f['addr'] == addr), None)
        if not function:
            sys.exit('0x%x is not a function with source that still differs' % addr)
        record = load()
        round_of(function, strategy, record)
        return
    gui()


if __name__ == '__main__':
    main()
