"""How far a running tool is, for the progress window (tools/monitor.py). Each process keeps one small JSON file in
%TEMP%/fr3-re-jobs; nothing is printed or sent anywhere. Trouble with that file never stops the tool itself.
Run this file to see the window work: it pretends to do something for 15 seconds."""
import json, os, pathlib, sys, tempfile, threading, time

FOLDER = pathlib.Path(tempfile.gettempdir()) / 'fr3-re-jobs'
_file = FOLDER / f'{os.getpid()}.json'
_lock = threading.Lock()
_last = 0.0
_job = {}


def start(total):
    """A new piece of work of `total` steps. FR3_JOB="<done before> <total> <start time>" makes it part of a longer one:
    a script that runs a tool several times sets it."""
    part = os.environ.get('FR3_JOB', '').split()
    offset, whole, since = (int(part[0]), int(part[1]), float(part[2])) if len(part) == 3 else (0, total, time.time())
    _job.update(tool=pathlib.Path(sys.argv[0]).stem, args=sys.argv[1:4], pid=os.getpid(), offset=offset, steps=total,
                done=offset, total=whole, start=since, finished=False)
    _write(True)


def step(count=1):
    """`count` more steps are done. Call it from any thread."""
    with _lock:
        _job['done'] += count
    _write(False)


def finish():
    """The work is over, before the last step too (a search that found its answer)."""
    _job['finished'] = _job['offset'] + _job['steps'] >= _job['total']
    if not _job['finished']:
        _job['done'] = _job['offset'] + _job['steps']
    _write(True)


def _write(now):
    global _last
    with _lock:
        if not now and time.time() - _last < 0.2:
            return
        _last = time.time()
        for _ in range(5 if now else 1):
            try:
                FOLDER.mkdir(exist_ok=True)
                tmp = _file.with_suffix('.tmp')
                tmp.write_text(json.dumps({**_job, 'updated': _last}))
                os.replace(tmp, _file)
                return
            except OSError:  # the window is reading it just now
                time.sleep(0.02 if now else 0)


if __name__ == '__main__':
    start(150)
    for _ in range(150):
        time.sleep(0.1)
        step()
    finish()
    assert json.loads(_file.read_text())['done'] == 150 and json.loads(_file.read_text())['finished']
