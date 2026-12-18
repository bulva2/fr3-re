"""Job dispatcher for long unattended runs under Wine (Linux): one job per Wine prefix (slot), each in its own process
group, killed with all its children when over its time limit; free slots take the next line of the queue file. Every
10 minutes a sanity line (per-core CPU, running jobs) goes to the log, and if the CPU is under 85% while jobs are queued,
another slot (a new prefix, hard-linked from ~/.wine) is added, up to MAX_SLOTS.
Queue lines: `<seconds>\t<name>\t<shell command>`; the command runs in the repo with WINEPREFIX set to its slot and
writes its output to <dir>/<name>.log. Edit the queue file at any time; lines are taken from the top.
Usage: python tools/dispatch.py <dir>   (dir holds queue.txt, done.txt, dispatch.log and the job logs)"""
import os, pathlib, shutil, signal, subprocess, sys, time

ROOT = pathlib.Path(__file__).resolve().parent.parent
HOME = pathlib.Path.home()
MAX_SLOTS = 8
D = pathlib.Path(sys.argv[1])
QUEUE, DONE, LOG = D / 'queue.txt', D / 'done.txt', D / 'dispatch.log'


def log(text):
    with open(LOG, 'a') as f:
        f.write(time.strftime('%m-%d %H:%M ') + text + '\n')


def prefix(n):
    p = HOME / ('.wine' if n == 1 else f'.wine{n}')
    if not p.exists():  # a new slot: registry copied, everything else hard-linked
        p.mkdir()
        for f in (HOME / '.wine').glob('*.reg'):
            shutil.copy2(f, p)
        shutil.copytree(HOME / '.wine' / 'dosdevices', p / 'dosdevices', symlinks=True)
        subprocess.run(['cp', '-al', str(HOME / '.wine' / 'drive_c'), str(p / 'drive_c')], check=True)
    subprocess.run(['wineserver', '-p'], env=dict(os.environ, WINEPREFIX=str(p)))
    return p


def cpu():
    def sample():
        return [list(map(int, l.split()[1:9])) for l in open('/proc/stat') if l.startswith('cpu') and l[3].isdigit()]
    a = sample()
    time.sleep(5)
    b = sample()
    out = []
    for x, y in zip(a, b):
        idle = (y[3] + y[4]) - (x[3] + x[4])
        total = sum(y) - sum(x)
        out.append(round(100 * (total - idle) / max(total, 1)))
    return out


def pop():
    if not QUEUE.exists():
        return None
    lines = QUEUE.read_text().splitlines()
    while lines and (not lines[0].strip() or lines[0].startswith('#')):
        lines.pop(0)
    if not lines:
        lines = fallback()
        if not lines:
            return None
    QUEUE.write_text(''.join(l + '\n' for l in lines[1:]))
    seconds, name, command = lines[0].split('\t', 2)
    return int(seconds), name, command


def fallback():
    """The queue ran dry: deeper `cgtrace --solve 6` runs over the unmatched functions with markers, the ones traced least
    recently first, so the CPU never waits for a person. Returns queue lines."""
    import csv, re
    marks = {}
    for f in (ROOT / 'src').rglob('*.c'):
        if f.parent.name.startswith('_tmp'):
            continue
        for a in re.findall(r'// FUNCTION: 0x([0-9a-f]+)', f.read_text(errors='replace')):
            marks[int(a, 16)] = f
    rows = [r for r in csv.DictReader(open(ROOT / 'docs' / 'functions.csv')) if r['status'] == 'nonmatching']
    last = {}
    if (D / 'done_commands.txt').exists():
        for n, l in enumerate((D / 'done_commands.txt').read_text().splitlines()):
            m = re.search(r' (0x[0-9a-f]+) --solve', l)
            if m:
                last[int(m[1], 16)] = n
    rows = [r for r in rows if int(r['address'], 16) in marks]
    rows.sort(key=lambda r: (last.get(int(r['address'], 16), -1), int(r['size'])))
    out = []
    for r in rows[:8]:
        a = int(r['address'], 16)
        path = 'F:\\' + str(marks[a].relative_to(ROOT)).replace('/', '\\')
        out.append(f"10800\tdeep_{r['name']}\twine $HOME/.wine/drive_c/py64/python.exe -u 'F:\\tools\\cgtrace.py' "
                   f"'{path}' 0x{a:x} --solve 6")
    if out:
        log(f'queue empty: {len(out)} deeper cgtrace runs queued')
    return out


def lead(name):
    """A cgtrace job that reached 0 differing instructions by reordering is a lead: note it in leads.txt (for a targeted
    toggles file) and queue, at the front, an `auto` search with the function's own spellings, which starts at once."""
    text = (D / f'{name}.log').read_text(errors='replace') if (D / f'{name}.log').exists() else ''
    if not name.startswith(('cg_', 'cg3_', 'deep_')) or '\n0 instructions differ' not in '\n' + text:
        return
    command = next((l for l in (D / 'done_commands.txt').read_text().splitlines() if f'\t{name}\t' in l), '') \
        if (D / 'done_commands.txt').exists() else ''
    parts = command.split("'")
    if len(parts) < 5:
        return
    src, addr = parts[3].replace('F:\\', '').replace('\\', '/'), parts[4].split()[0]
    with open(D / 'leads.txt', 'a') as f:
        f.write(f'{time.strftime("%m-%d %H:%M")}\t{name}\t{src}\t{addr}\n')
    job = f'3600\tauto_{name.split("_", 1)[1]}\tpython tools/searchsrc.py {src} {addr} auto 50000 5\n'
    lines = QUEUE.read_text().splitlines(True) if QUEUE.exists() else []
    QUEUE.write_text(job + ''.join(lines))
    log(f'lead: {name} reached 0 by reordering; queued auto_{name.split("_", 1)[1]}, noted in leads.txt')


class Adopted:
    """A job left running by an earlier dispatcher (its `bash -c` process group leader)."""
    def __init__(self, pid):
        self.pid = pid

    def poll(self):
        try:
            os.kill(self.pid, 0)
            return None
        except ProcessLookupError:
            return 0

    def wait(self):
        while self.poll() is None:
            time.sleep(1)


def adopt():
    """Jobs of an earlier dispatcher, with the time they started and their WINEPREFIX slot."""
    out = []
    for d in pathlib.Path('/proc').iterdir():
        if not d.name.isdigit():
            continue
        try:
            cmd = (d / 'cmdline').read_bytes().split(b'\0')
            env = dict(x.split(b'=', 1) for x in (d / 'environ').read_bytes().split(b'\0') if b'=' in x)
            if cmd[:2] != [b'bash', b'-c'] or os.getpgid(int(d.name)) != int(d.name) or b'WINEPREFIX' not in env:
                continue
            ticks = int((d / 'stat').read_text().rsplit(')', 1)[1].split()[19]) / os.sysconf('SC_CLK_TCK')
            boot = time.time() - float(open('/proc/uptime').read().split()[0])
            name = pathlib.Path(env[b'WINEPREFIX'].decode()).name
            n = 1 if name == '.wine' else int(name[5:])
            out.append((n, int(d.name), boot + ticks))
        except (OSError, ValueError, IndexError):
            pass
    return out


def main():
    slots = {n: None for n in range(1, int(os.environ.get('SLOTS', 5)) + 1)}  # n -> (proc, deadline, name, started)
    for n, pid, started in adopt():
        slots[n] = (Adopted(pid), started + 3600, f'adopted_{pid}', started)
        log(f'slot {n}: adopted running job {pid}')
    for n in slots:
        prefix(n)
    last_check = 0
    log(f'start, {len(slots)} slots')
    while True:
        for n, job in slots.items():
            if job:
                proc, deadline, name, started = job
                if proc.poll() is not None or time.time() > deadline:
                    if proc.poll() is None:
                        os.killpg(proc.pid, signal.SIGKILL)
                        proc.wait()
                        log(f'slot {n}: {name} killed at its time limit')
                    with open(DONE, 'a') as f:
                        f.write(f'{time.strftime("%m-%d %H:%M")}\t{name}\t{(time.time() - started) / 60:.0f} min\n')
                    lead(name)
                    slots[n] = None
            if not slots[n]:
                nxt = pop()
                if nxt:
                    seconds, name, command = nxt
                    env = dict(os.environ, WINEPREFIX=str(prefix(n)), WINEDEBUG='-all')
                    out = open(D / f'{name}.log', 'w')
                    proc = subprocess.Popen(['bash', '-c', command], cwd=ROOT, env=env, stdout=out, stderr=subprocess.STDOUT,
                                            stdin=subprocess.DEVNULL, start_new_session=True)
                    slots[n] = (proc, time.time() + seconds, name, time.time())
                    with open(D / 'done_commands.txt', 'a') as f:
                        f.write(f'{seconds}\t{name}\t{command}\n')
                    log(f'slot {n}: {name} started ({seconds // 60} min limit)')
        if time.time() - last_check > 600:
            last_check = time.time()
            usage = cpu()
            running = [f'{n}:{j[2]}' for n, j in slots.items() if j]
            queued = sum(1 for l in (QUEUE.read_text().splitlines() if QUEUE.exists() else []) if l.strip() and not l.startswith('#'))
            log(f'cpu {usage} running {running} queued {queued}')
            if sum(usage) / len(usage) < 85 and queued and all(slots.values()) and len(slots) < MAX_SLOTS:
                n = len(slots) + 1
                prefix(n)
                slots[n] = None
                log(f'cpu under 85% with jobs queued: slot {n} added')
        time.sleep(30)


if __name__ == '__main__':
    main()
