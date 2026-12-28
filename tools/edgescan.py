"""Finds includes that turn a multiplication back into shifts, or into `imul` (see docs/matching-lessons.md, "imul or shifts"). It reads the address of the
hoisted constant's temp for every extra include, 100 in two seconds: an address ending in 00 gives shifts, any other `imul`.
Usage: python tools/edgescan.py <src/file.c> <text of the source line> [number of includes] [shift|imul|all] [header that must be in ...]
(an empty text: every line; `all` prints every set; stops after 45 seconds)"""
import itertools, random, re, sys, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import match, mulwatch

# a programmer includes these only where they are needed
PLATFORM = {'windows.h', 'winsock2.h', 'ws2tcpip.h', 'mmsystem.h', 'mmreg.h', 'dsound.h', 'dinput.h', 'dshow.h', 'guid.h', 'dmusici.h', 'dxerror.h', 'wmsdkidl.h', 'objbase.h', 'gdi.h', 'excpt.h', 'common.h'}

def main():
    src, needle = Path(sys.argv[1]), sys.argv[2]
    count = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    want = sys.argv[4] if len(sys.argv) > 4 else 'shift'
    fixed = tuple(sys.argv[5:])
    text = src.read_bytes().decode('latin1')
    have = set(re.findall(r'#include <([^>]+)>', text)) | set(fixed) | PLATFORM
    headers = [p.name for p in sorted(Path('src/include').glob('*.h')) if p.name not in have]
    sets = list(itertools.combinations(headers, count))
    if len(sets) > 1500:
        sets = random.Random(1).sample(sets, 1500)
    end = [m.end() for m in re.finditer(r'(?m)^#include <[^\n]*\n', text)][-1]

    stop = time.time() + 45

    def one(job):
        extra = job
        if time.time() > stop:  # ends by itself: killing it leaves the scratch folders behind
            return extra, None
        source = text[:end] + ''.join(f'#include <{h}>\r\n' for h in fixed + extra) + text[end:]
        with match.scratch_copy(src, source.replace('\r\n', '\n')) as copy:
            lines = [n for n, l in enumerate(source.split('\n'), 1) if needle in l]
            return extra, [x[3][-3:] for x in mulwatch.watch(copy, src.resolve().parent) if (x[0] in lines or not needle) and x[1] == 2]

    with ThreadPoolExecutor(8) as pool:
        for extra, found in pool.map(one, [()] + sets):
            if found is None:
                continue
            if not extra or want == 'all' or found and (found[0][-2:] == '00') == (want == 'shift'):
                print(' '.join(extra) or 'as it is', found)

if __name__ == '__main__':
    main()
