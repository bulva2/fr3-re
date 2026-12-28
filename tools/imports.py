"""Write docs/imports.csv: every `jmp dword ptr [IAT slot]` import thunk in fr3.exe with its DLL, API name and, when it is
imported by number, the ordinal.
match.py checks that a call to a Win32 API (`_Name@N`, __stdcall) lands on the thunk of that same name."""
import csv, pathlib, struct
import pefile

ROOT = pathlib.Path(__file__).resolve().parent.parent
ORDINALS = {('DSOUND.dll', 2): 'DirectSoundEnumerateA', ('DSOUND.dll', 11): 'DirectSoundCreate8'}  # imported by ordinal only


def write(pe, path):
    img, base = pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
    slots = {imp.address: (e.dll.decode(), imp.name.decode() if imp.name
                           else ORDINALS.get((e.dll.decode(), imp.ordinal), f'#{imp.ordinal}'),
                           imp.ordinal if imp.import_by_ordinal else '')
             for e in pe.DIRECTORY_ENTRY_IMPORT for imp in e.imports}
    rows = [(base + o, *slots[t]) for o in range(len(img) - 6)
            if img[o] == 0xff and img[o + 1] == 0x25 and (t := struct.unpack_from('<I', img, o + 2)[0]) in slots]
    with open(path, 'w', newline='') as f:
        w = csv.writer(f)
        w.writerow(['address', 'dll', 'name', 'ordinal'])
        w.writerows([f'0x{a:08x}', *slot] for a, *slot in sorted(rows))
    print(len(rows), 'import thunks')


if __name__ == '__main__':
    write(pefile.PE(str(ROOT / 'ghidra' / 'fr3.exe')), ROOT / 'docs' / 'imports.csv')
