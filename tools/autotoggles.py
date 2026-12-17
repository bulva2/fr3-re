"""Alternative spellings of a C function that mean the same, found by looking at its text: the toggles of
`python tools/searchsrc.py <file> <address> auto`. Most give the same instructions, but every one changes which temps the
compiler creates and when, and that decides ties between registers and between stack slots (tools/cgtrace.py --solve).
Works on the project's own style only: tabs, one statement a line, braces on their own lines.
It knows nothing of types or aliasing: reread what it finds (two swapped stores through pointers can overlap).
Run this file to check it."""
import re

NAME = r'[A-Za-z_]\w*'
DECLARATION = re.compile(rf'(\t+)((?:(?:unsigned|signed|const|volatile|static|struct)\s+)*{NAME}(?:\s*\*+\s*|\s+))({NAME})((?:\[[^\]]*\])*)(?: = (.*))?;')
NOT_TYPES = {'return', 'goto', 'else', 'case', 'typedef'}
PATH = rf'{NAME}(?:(?:->|\.){NAME}|\[\w+\])*'  # a name or a member, without calls
OPERAND = rf'(?:{PATH}|[\d.]+f?|0x[0-9a-f]+)'


def declaration(line):
    m = DECLARATION.fullmatch(line)
    return m if m and m[2].split()[0] not in NOT_TYPES else None


def names(text):
    return set(re.findall(rf'(?<![\w.>]){NAME}', text))


def statement(line):
    """(what it sets, what it reads) of a plain assignment without calls, else None."""
    m = re.fullmatch(rf'\t*({PATH}) ([-+*/|&]?)= ([^;?]*);', line)
    if not m or re.search(rf'{NAME}\(|\+\+|--', re.sub(r'\bsizeof\(', '', m[3])) or declaration(line):
        return None
    return m[1], {m[1]} | set(re.findall(PATH, m[3]))


def block_end(lines, at):
    """Index after the statement that starts at line `at` (a block, a control statement with its body, or one line)."""
    tabs = len(lines[at]) - len(lines[at].lstrip('\t'))
    if lines[at].strip() == '{':
        return next((n for n in range(at + 1, len(lines)) if lines[n].startswith('\t' * tabs + '}')), len(lines) - 1) + 1
    if re.match(r'\t*(if|for|while|switch|else)\b', lines[at]):
        end = block_end(lines, at + 1) if at + 1 < len(lines) else at + 1
        while end < len(lines) and re.match('\t' * tabs + r'else\b', lines[end]):
            end = block_end(lines, end)
        return end
    end = at + 1
    while end < len(lines) and len(lines[end]) - len(lines[end].lstrip('\t')) > tabs and lines[end].strip() not in '{}':
        end += 1  # a continuation
    return end


def toggles(function):
    """[(old text, [new texts], which occurrence)], old and new in whole lines."""
    lines, found = function.split('\n'), {}

    def add(first, last, *new):
        old = '\n' + '\n'.join(lines[first:last]) + '\n'
        which = ('\n' + '\n'.join(lines[:last]) + '\n').count(old) - 1
        found.setdefault((old, which), []).extend('\n' + '\n'.join(n) + '\n' for n in new if n != lines[first:last])

    for n, line in enumerate(lines):
        tabs = re.match(r'\t*', line)[0]
        after = lines[n + 1] if n + 1 < len(lines) else ''
        d = declaration(line)
        if d:
            last = n
            while last + 1 < len(lines) and declaration(lines[last + 1]):
                last += 1
            for other in range(n + 1, last + 1):  # two declarations the other way round
                between = [declaration(lines[k]) for k in range(n, other + 1)]
                if any(x[3] in names(y[5] or '') for i, x in enumerate(between) for y in between[i + 1:]):
                    continue
                add(n, other + 1, [lines[other], *lines[n + 1:other], line])
            if d[5] and not d[5].startswith('{') and not d[4] and 'static' not in d[2] and 'const' not in d[2]:
                if not any(d[3] in names(declaration(lines[k])[5] or '') for k in range(n + 1, last + 1)):
                    bare, value = f'{tabs}{d[2]}{d[3]};', f'{tabs}{d[3]} = {d[5]};'
                    rest = lines[last + 1:last + 2]
                    if rest == [''] and last + 2 < len(lines):
                        add(n, last + 3, [bare, *lines[n + 1:last + 2], value, lines[last + 2]])
                uses = [k for k in range(n + 1, len(lines)) if re.search(rf'(?<![\w.>]){d[3]}\b', lines[k])]
                if len(uses) == 1 and uses[0] - n < 8 and not re.search(rf'{d[3]}\b\s*(?:[-+*/]?=[^=]|\+\+|--)|&{d[3]}\b', lines[uses[0]]):
                    cast = d[5] if re.fullmatch(OPERAND, d[5]) else f'({d[5]})'
                    add(n, uses[0] + 1, [*lines[n + 1:uses[0]], re.sub(rf'(?<![\w.>]){d[3]}\b', lambda m: cast, lines[uses[0]])])
            # a local used by only one of the following inner blocks moves there
            if not d[5]:
                for k in range(last + 1, len(lines)):
                    if lines[k].strip() == '{' and not re.search(rf'\b{d[3]}\b', '\n'.join(lines[n + 1:k] + lines[block_end(lines, k):])):
                        add(n, k + 1, [*lines[n + 1:k + 1], re.match(r'\t*', lines[k])[0] + '\t' + line.lstrip('\t')])
            continue
        one, two = statement(line), statement(after)
        if one and two and one[0] not in two[1] and two[0] not in one[1] and one[0] != two[0] and after.startswith(tabs) and after[len(tabs)] != '\t':
            add(n, n + 2, [after, line])
        if m := re.fullmatch(r'(\t*)(if|while) \((.*)\)', line):
            condition = m[3]
            depth, parts, start = 0, [], 0
            for k, c in enumerate(condition):
                depth += (c == '(') - (c == ')')
                if not depth and condition.startswith(' && ', k):
                    parts.append(condition[start:k])
                    start = k + 4
            parts.append(condition[start:])
            end = block_end(lines, n)
            if m[2] == 'if' and len(parts) > 1 and '||' not in re.sub(r'\([^()]*\)', '', condition) and not any(
                    re.match(tabs + r'else\b', x) for x in lines[n:end]):
                for k in range(1, len(parts)):
                    inner = ['\t' + x if x else x for x in lines[n + 1:end]]
                    add(n, end, [f'{tabs}if ({" && ".join(parts[:k])})', f'{tabs}\tif ({" && ".join(parts[k:])})', *inner])
            if re.fullmatch(PATH, condition):
                add(n, n + 1, [f'{tabs}{m[2]} ({condition} != 0)'])
            if re.fullmatch('!' + PATH, condition):
                add(n, n + 1, [f'{tabs}{m[2]} ({condition[1:]} == 0)'])
        if m := re.fullmatch(r'(\t*)for \((.*); (.*); (.*)\)', line):
            end = block_end(lines, n)
            body = lines[n + 1:end]
            if not re.search(r'\bcontinue\b', '\n'.join(body)) and m[3]:
                inner = body[1:-1] if body[0].strip() == '{' else body
                start = [f'{tabs}{m[2]};'] if m[2] else []
                step = f'{tabs}\t{m[4]};'
                add(n, end, [*start, f'{tabs}while ({m[3]})', tabs + '{', *inner, step, tabs + '}'])
                add(n, end, [*start, f'{tabs}if ({m[3]})', tabs + '{', tabs + '\tdo', tabs + '\t{', *('\t' + x if x else x for x in inner), '\t' + step,
                             f'{tabs}\t}} while ({m[3]});', tabs + '}'])
        if m := re.fullmatch(rf'(\t*)({PATH}) ([-+*/])= (.*);', line):
            right = m[4] if re.fullmatch(OPERAND, m[4]) else f'({m[4]})'
            add(n, n + 1, [f'{tabs}{m[2]} = {m[2]} {m[3]} {right};'])
            if m[3] in '+*':
                add(n, n + 1, [f'{tabs}{m[2]} = {right} {m[3]} {m[2]};'])
        for m in re.finditer(rf'(?<![\w.>)*/%-] )(?<![\w.>\])])({OPERAND}) ([*+]|==|!=|<|>|<=|>=) ({OPERAND})(?![\w.(\[]|->| [*/%])', line):
            flipped = {'<': '>', '>': '<', '<=': '>=', '>=': '<='}.get(m[2], m[2])
            add(n, n + 1, [f'{line[:m.start()]}{m[3]} {flipped} {m[1]}{line[m.end():]}'])
        if m := re.fullmatch(r'(\t*)(if \(.*\))', line):  # the same test the other way round
            end = block_end(lines, n)
            then = block_end(lines, n + 1)
            if then < end and lines[then] == tabs + 'else':
                inverse = f'!({m[2][4:-1]})' if not re.fullmatch('!' + PATH, m[2][4:-1]) else m[2][5:-1]
                add(n, end, [f'{tabs}if ({inverse})', *lines[then + 1:end], tabs + 'else', *lines[n + 1:then]])
    return [(old, sorted(set(new)), which) for (old, which), new in found.items() if new]


def check():
    text = '''void f(int n)
{
	int a;
	float b = n * 2;

	for (a = 0; a < n; a++)
	{
		if (a && g(a))
			h(b);
	}
	x.one = 1;
	x.two = 2;
}
'''
    new = [text.replace(old, n) for old, some, _ in toggles(text) for n in some]
    for expected in ('\tfloat b = n * 2;\n\tint a;\n', '\tfloat b;\n\n\tb = n * 2;\n\tfor', '\ta = 0;\n\twhile (a < n)\n\t{\n', '\t\ta++;\n\t}\n',
                     '\t\tif (a)\n\t\t\tif (g(a))\n\t\t\t\th(b);\n', '\tx.two = 2;\n\tx.one = 1;\n', 'n > a'):
        assert any(expected in n for n in new), expected
    print('ok')


if __name__ == '__main__':
    check()
