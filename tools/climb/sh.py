from var import *
SL = re.compile(r'ebp - (0x[0-9a-f]+|\d+)')
def tx(d, a, rel):
    o = []
    for i in md.disasm(bytes(d), a):
        s = i.mnemonic + ' ' + i.op_str; m = SL.search(s)
        if any(rel(i.address + k) for k in range(i.size)): s = i.mnemonic + ' ' + bytes(0 if rel(i.address + k) else i.bytes[k] for k in range(i.size)).hex()
        if i.group(1) or i.group(2): s = i.mnemonic
        o.append((SL.sub('S', s), m and int(m[1], 0)))
    return o
def shape(a, m):
    O = tx(img[a - base:a - base + size[a]], a, based.__contains__); N = tx(m[0], 0, m[1].__contains__); N = N[:len(O)] if len(N) > len(O) else N
    s = difflib.SequenceMatcher(None, [x[0] for x in O], [x[0] for x in N], autojunk=False)
    ops = [x for x in s.get_opcodes() if x[0] != 'equal']; mp = collections.defaultdict(collections.Counter)
    for i, k, n in s.get_matching_blocks():
        for q in range(n):
            if O[i + q][1] is not None: mp[O[i + q][1]][N[k + q][1]] += 1
    return sum(max(b - a2, d - c) for _, a2, b, c, d in ops), {o: c.most_common(1)[0][0] for o, c in mp.items()}, ops, O, N
if __name__ == '__main__':
    a = 0x4a03d0; b = body(a); it = [m.start() for m in re.finditer(r'\t\t\tADD_TO_SAVE_LIST\(&driver_profiles \[profile_index\]\.\w+ \[player_index', b)]
    for nm, t in (('base', b), ('if5', b[:it[5]] + 'if (player_index) { }\n' + b[it[5]:])):
        m = match.compile_variants(SRC, text, a, [t])[0]; d, mp, ops, O, N = shape(a, m)
        print(nm, 'shape', d, 'wrong slots', [(o, n) for o, n in sorted(mp.items()) if o != n])
        for op, i, j, k, l in ops[:14]: print('   ', op, [x[0] for x in O[i:j]], '|', [x[0] for x in N[k:l]])


