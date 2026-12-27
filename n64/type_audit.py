#!/usr/bin/env python3
"""Variabili dichiarate 'extern' con dimensione diversa dalla definizione.
Su N64 causano letture sbagliate o non allineate. Eseguire dalla radice."""
import re, glob, collections
SIZE = {'__BYTE__':1,'__SIGNED_BYTE__':1,'char':1,'unsigned char':1,'signed char':1,
 '__WORD__':2,'__SIGNED_WORD__':2,'short':2,'unsigned short':2,
 '__DWORD__':4,'__SIGNED_DWORD__':4,'int':4,'unsigned int':4,'unsigned':4,'long':4,'float':4,
 '__POINTER__':4,'void_cb':4,'double':8,'__QWORD__':8}
T = '|'.join(sorted(map(re.escape, SIZE), key=len, reverse=True))
RX = re.compile(r'^[ \t]*(extern[ \t]+)?(?:static[ \t]+|const[ \t]+|volatile[ \t]+)*('+T+r')(?![\w])[ \t]*(\**)[ \t]*(\w+)[ \t]*((?:\[[^\]]*\])*)[ \t]*(=|;|,)', re.M)
defs, exts = {}, collections.defaultdict(list)
for f in sorted(glob.glob('*.[ch]')):
    s = open(f, errors='ignore').read()
    s = re.sub(r'/\*.*?\*/', lambda m: '\n'*m[0].count('\n'), s, flags=re.S); s = re.sub(r'//.*', '', s)
    for m in RX.finditer(s):
        ext, t, star, name, arr, _ = m.groups()
        elem = 4 if star else SIZE[t]
        line = s.count('\n', 0, m.start(4)) + 1
        info = (elem, bool(arr), t+star+arr, f, line)
        if ext: exts[name].append(info)
        elif s[:m.start()].count('{') == s[:m.start()].count('}'): defs[name] = info
n = 0
for name, d in sorted(defs.items()):
    for e in exts.get(name, []):
        if e[0] != d[0] or e[1] != d[1]:
            n += 1; print(f'{name}: definita {d[2]} ({d[3]}:{d[4]}), usata come {e[2]} ({e[3]}:{e[4]})')
print(n, 'incongruenze')
