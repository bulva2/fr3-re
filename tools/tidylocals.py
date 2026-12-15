"""Move locals into the innermost block that uses them and merge `T x; x = ...;` into an initialiser, keeping each
change only if the compiled object stays identical (code, relocations, publics). Works on unfinished functions too.

Usage: python tools/tidylocals.py <file.c> ...   then run tools/match.py on the files (it also checks data layout).
"""
import pathlib
import re
import sys

import match

DR = re.compile(r'^(\t+)((?:const |unsigned |struct )*[A-Za-z_]\w* \**)(\w+);$')
DECL = re.compile(r'\t+(const |unsigned )*[A-Za-z_]\w* \**\w+(\[\w*\])? = .*;$')


def compiled(path, text):
    """What the compiled text has to keep identical, or None if it doesn't compile."""
    obj = match.compile_text(path, text)
    if obj is None:
        return None
    code, rel, pub = match.parse_obj(obj)
    return bytes(code), sorted(map(str, rel)), pub


def blocks(lines):
    """(opening line, closing line) of every brace block."""
    stack, out = [], []
    for k, l in enumerate(lines):
        if l.strip() == '{':
            stack.append(k)
        elif re.match(r'\t*\}', l):
            out.append((stack.pop(), k))
    return out


def candidates(func):
    lines = func.split('\n')
    all_blocks = blocks(lines)
    for k, l in enumerate(lines):
        m = DR.match(l)
        if not m or m[2].strip() in ('return', 'goto'):
            continue
        ind, typ, name = m.groups()
        used = [i for i, x in enumerate(lines) if i != k and re.search(r'(?<![\w.>])%s\b' % name, x)]
        around = [b for b in all_blocks if b[0] < k < b[1]]
        if not used or not around:
            continue
        own = min(around, key=lambda b: b[1] - b[0])
        inner = [b for b in all_blocks if own[0] < b[0] and b[1] < own[1] and all(b[0] < i < b[1] for i in used)]
        if inner:
            b = min(inner, key=lambda b: b[1] - b[0])
            new = lines[:]
            ins = [re.match(r'\t*', lines[b[0]])[0] + '\t' + typ + name + ';']
            if not (DR.match(lines[b[0] + 1]) or DECL.match(lines[b[0] + 1])):
                ins.append('')
            new[b[0] + 1:b[0] + 1] = ins
            del new[k]
            if new[k] == '' and new[k - 1].strip() == '{':
                del new[k]
            yield 'scope ' + name, '\n'.join(new)
        end = k
        while end < len(lines) and lines[end]:
            end += 1
        x = end + 1 < len(lines) and re.match(r'^\t+%s = (.*;)$' % name, lines[end + 1])
        if x and all(DR.match(y) or ' = ' in y for y in lines[k + 1:end]):
            decl = f'{ind}{typ}{name} = {x[1]}'
            yield 'init ' + name, '\n'.join(lines[:k] + [decl] + lines[k + 1:end + 1] + lines[end + 2:])
            yield 'init last ' + name, '\n'.join(lines[:k] + lines[k + 1:end] + [decl, ''] + lines[end + 2:])


def improve(path, text, base, tried):
    todo = []
    starts = [m.start() for m in re.finditer(r'^// FUNCTION:', text, flags=re.M)] + [len(text)]
    for a, b in zip(starts, starts[1:]):
        try:
            found = list(candidates(text[a:b]))
        except IndexError:  # unbalanced braces (a macro): leave it alone
            continue
        for what, func in found:
            if (text[a:b], what) in tried:
                continue
            todo.append(((text[a:b], what), text[a + 13:a + 21], text[:a] + func + text[b:]))
    for k in range(0, len(todo), match.WORKERS):  # a batch at a time; the first that works wins, as if tried in order
        batch = todo[k:k + match.WORKERS]
        for (key, address, new), result in zip(batch, match.parallel(lambda t: compiled(path, t[2]), batch)):
            tried.add(key)
            if result == base:
                print(path.name, address, key[1])
                return new


def main():
    for arg in sys.argv[1:]:
        path = pathlib.Path(arg).resolve()
        text = path.read_bytes().decode('latin-1').replace('\r\n', '\n')
        base, tried = compiled(path, text), set()
        if base is None:
            sys.exit(f'{arg}: does not compile')
        new = improve(path, text, base, tried)
        while new:
            text = new
            new = improve(path, text, base, tried)
        path.write_bytes(text.replace('\n', '\r\n').encode('latin-1'))


if __name__ == '__main__':
    main()
