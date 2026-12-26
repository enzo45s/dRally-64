#!/usr/bin/env python3
"""Elenca i punti in cui dati letti con D()/W() possono essere visti anche in
ordine nativo (big-endian su N64). E' un aiuto euristico, non una prova."""
import re, glob, collections
files = sorted(glob.glob('*.c'))
src = {f: re.sub(r'/\*.*?\*/', lambda m: '\n'*m[0].count('\n'), open(f, errors='ignore').read(), flags=re.S) for f in files}
src = {f: re.sub(r'//.*', '', s) for f, s in src.items()}
# globali definiti con un tipo diverso da byte
types = {}
for s in src.values():
    for m in re.finditer(r'^(?!extern|static|return|typedef)([A-Za-z_]\w*)[ \t]+(\**)[ \t]*([A-Za-z_]\w*)[ \t]*(\[[^;=]*)?(=|;)', s, re.M):
        t, star, name = m[1], m[2], m[3]
        if t not in ('__BYTE__','__SIGNED_BYTE__','char','void','FILE') and not star and m[4]:
            types[name] = t
out = collections.defaultdict(list)
for f, s in src.items():
    for n, line in enumerate(s.split('\n'), 1):
        if line.lstrip().startswith('extern'): continue
        for name in re.findall(r'\b[DWQ]\(\s*(?:\(__POINTER__\)\s*)?&?\s*([A-Za-z_]\w*)', line):
            if name in types and types[name] not in ('menubox_t', '__POINTER__'): out['A. D()/W() con base un array di tipo non byte'].append((f, n, f'{types[name]} {name}'))
        for name in re.findall(r'\(\s*(?:__POINTER__|__BYTE__ ?\*)\s*\)\s*&\s*([A-Za-z_]\w*)', line):
            if name in types: out['B. vista a byte di un globale nativo'].append((f, n, f'{types[name]} {name}'))
        if re.search(r'\(\s*(int|short|unsigned|unsigned int|unsigned short|float|__DWORD__|__WORD__|__SIGNED_DWORD__|__SIGNED_WORD__)\s*\*\s*\)', line):
            out['C. cast a puntatore nativo multi-byte'].append((f, n, line.strip()[:90]))
for k in sorted(out):
    print(f'\n## {k}: {len(out[k])}')
    for f, n, d in out[k]: print(f'{f}:{n}  {d}')
