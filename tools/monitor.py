"""A window with a progress bar for every tool that is running (match.py, trysrc.py, searchsrc.py, ...), started by
anyone, in any terminal. It only reads the files tools/jobs.py writes, on this computer: it talks to no one, so it costs
no tokens. Usage: pythonw tools/monitor.py"""
import csv, ctypes, json, os, pathlib, sys, time, tkinter as tk
from tkinter import ttk
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import jobs

ROOT = pathlib.Path(__file__).resolve().parent.parent
KEEP = 600  # seconds a finished job stays in the list
NAMES = {'match': 'Compare with the original', 'trysrc': 'Try source variants', 'searchsrc': 'Random search',
         'slotscore': 'Try stack slot orders', 'tidylocals': 'Tidy local variables', 'flagsweep': 'Try compiler flags',
         'flagsearch': 'Try compiler flags', 'compilers': 'Try compiler versions', 'jobs': 'Demonstration'}
kernel32 = ctypes.windll.kernel32 if os.name == 'nt' else None


def running(pid):
    if not kernel32:
        try:
            os.kill(pid, 0)  # signal 0 only asks, outside Windows
            return True
        except OSError:
            return False
    handle = kernel32.OpenProcess(0x1000, False, pid)  # PROCESS_QUERY_LIMITED_INFORMATION; os.kill would end it
    if not handle:
        return False
    code = ctypes.c_ulong()
    kernel32.GetExitCodeProcess(handle, ctypes.byref(code))
    kernel32.CloseHandle(handle)
    return code.value == 259  # STILL_ACTIVE


def functions():
    with open(ROOT / 'docs' / 'functions.csv') as f:
        return {int(r['address'], 16): r['name'] for r in csv.DictReader(f)}


def title(job):
    """The tool, the source file and the function it works on."""
    words = [NAMES.get(job['tool'], job['tool'])]
    for arg in job['args']:
        if arg.lower().endswith('.c'):
            words.append(pathlib.PurePath(arg.replace('\\', '/')).name)
        elif len(words) > 1:
            try:
                words.append(names.get(int(arg, 16), arg))
            except ValueError:
                pass
            break
    return '  ·  '.join(words)


def duration(seconds):
    seconds = max(0, int(seconds))
    return f'{seconds // 3600}:{seconds // 60 % 60:02}:{seconds % 60:02}' if seconds >= 3600 else f'{seconds // 60}:{seconds % 60:02}'


def read():
    """The jobs, running ones first; old files are deleted."""
    found = {}
    for path in jobs.FOLDER.glob('*.json'):
        try:
            job = json.loads(path.read_text())
            if time.time() - job['updated'] > KEEP and not running(job['pid']):
                path.unlink()
                continue
        except (OSError, ValueError):
            continue
        between_runs = job['offset'] + job['steps'] < job['total'] and time.time() - job['updated'] < 10
        job['running'] = not job['finished'] and (between_runs or running(job['pid']))
        if not job['running'] and job['updated'] - job['start'] < 2:
            continue  # too quick to be worth a row
        key = job['start'], job['tool']  # the runs that make up one longer job share their start
        if key not in found or job['updated'] > found[key]['updated']:
            found[key] = job
    return sorted(found.values(), key=lambda j: (not j['running'], -j['start']))


class Row:
    def __init__(self, parent):
        self.frame = ttk.Frame(parent, padding=(12, 8))
        self.title = ttk.Label(self.frame, font=('Segoe UI', 10, 'bold'))
        self.percent = ttk.Label(self.frame, font=('Segoe UI', 10, 'bold'))
        self.bar = ttk.Progressbar(self.frame, maximum=100)
        self.detail = ttk.Label(self.frame, foreground='#666666')
        self.title.grid(row=0, column=0, sticky='w')
        self.percent.grid(row=0, column=1, sticky='e')
        self.bar.grid(row=1, column=0, columnspan=2, sticky='ew', pady=4)
        self.detail.grid(row=2, column=0, columnspan=2, sticky='w')
        self.frame.columnconfigure(0, weight=1)
        self.frame.pack(fill='x')

    def show(self, job):
        part = 1.0 if job['finished'] else min(1.0, job['done'] / max(1, job['total']))
        spent = (time.time() if job['running'] else job['updated']) - job['start']
        if job['running']:
            left = f", about {duration(spent / part * (1 - part))} left" if part > 0.02 else ''
            state = f"running for {duration(spent)}{left}"
        elif job['finished']:
            state = f"finished in {duration(spent)}" + (' (ended early)' if job['done'] < job['total'] else '')
        else:
            state = f"ended after {duration(spent)}"
        self.title['text'] = title(job)
        self.percent['text'] = 'Done' if job['finished'] else f'{part:.0%}'
        self.bar['value'] = part * 100
        self.detail['text'] = f"{job['done']} of {job['total']}, {state}"


def refresh():
    found = read()
    active = sum(j['running'] for j in found)
    window.title(f'FR3-RE jobs: {active} running' if active else 'FR3-RE jobs')
    while len(rows) < len(found):
        rows.append(Row(inside))
    while len(rows) > len(found):
        rows.pop().frame.destroy()
    for row, job in zip(rows, found):
        row.show(job)
    if found:
        empty.pack_forget()
    else:
        empty.pack(pady=40)
    window.after(500, refresh)


if __name__ == '__main__':
    names, rows = functions(), []
    window = tk.Tk()
    window.geometry('620x420')
    window.minsize(380, 160)
    canvas = tk.Canvas(window, highlightthickness=0)
    scroll = ttk.Scrollbar(window, command=canvas.yview)
    inside = ttk.Frame(canvas)
    item = canvas.create_window(0, 0, anchor='nw', window=inside)
    canvas['yscrollcommand'] = scroll.set
    scroll.pack(side='right', fill='y')
    canvas.pack(side='left', fill='both', expand=True)
    inside.bind('<Configure>', lambda e: canvas.configure(scrollregion=(0, 0, e.width, e.height)))
    canvas.bind('<Configure>', lambda e: canvas.itemconfigure(item, width=e.width))
    window.bind('<MouseWheel>', lambda e: inside.winfo_height() > canvas.winfo_height() and canvas.yview_scroll(-e.delta // 120, 'units'))
    empty = ttk.Label(inside, text='Nothing is running.')
    refresh()
    window.mainloop()
