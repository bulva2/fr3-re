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
        return None
    QUEUE.write_text(''.join(l + '\n' for l in lines[1:]))
    seconds, name, command = lines[0].split('\t', 2)
    return int(seconds), name, command


def main():
    slots = {n: None for n in range(1, int(os.environ.get('SLOTS', 5)) + 1)}  # n -> (proc, deadline, name, started)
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
