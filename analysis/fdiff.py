"""Compare the code of TTIHOR.DLL with the original function by function (jumps and calls made relative).
fdiff.py          one line per function that differs
fdiff.py N[,N]    the difference of functions N; never the licence check"""
import re, sys, difflib
import common
LICENCE = 78
def norm(rows, starts):
    base = rows[0][0]; out = []
    for a, n, t, note in rows:
        m = re.match(r'(j\w+|dw|case \d+:) 0x([0-9a-f]+)$', t)
        if m: t = f'{m[1]} +{int(m[2], 16) - base:x}'
        m = re.match(r'call 0x([0-9a-f]+)$', t)
        if m: t = f'call f{starts.get(int(m[1], 16), m[1])}'
        t = re.sub(r'cs:\[bx[^\]]*\]', 'cs:[bx+T]', t)
        if re.match(r'S2:', note): note = 'S2'
        m = re.match(r'push 0x([0-9a-f]+)$', t)
        if m and out and out[-1] == 'push 0x0 ;seg S2': t = f'push f{starts.get(int(m[1], 16), m[1])}'
        out.append(t + (' ;' + note if note else ''))
    return out
def main():
    want = [int(n) for n in sys.argv[1].split(',')] if len(sys.argv) > 1 else None
    A, B = (common.functions(str(common.HERE / p)) for p in ('ref/TTIHOR.DLL', 'TTIHOR.DLL'))
    if not want: print(f'{len(A)}/{len(B)} functions')
    sa = {f[0][0]: i for i, f in enumerate(A)}; sb = {f[0][0]: i for i, f in enumerate(B)}
    bad = 0
    for i, (a, b) in enumerate(zip(A, B)):
        x, y = norm(a, sa), norm(b, sb)
        if want:
            if i in want and i != LICENCE:
                print(f'--- f{i}')
                strip = lambda s: [re.sub(r'^(j\w+|dw|case \d+:) \+.*', r'\1', q) for q in s]
                for l in list(difflib.unified_diff(strip(x), strip(y), 'original', 'built', lineterm='', n=3))[2:220]: print(l)
        elif x != y:
            bad += 1
            r = difflib.SequenceMatcher(None, x, y, autojunk=False).ratio()
            print(f'  {i:3} {a[0][0]:04x}/{b[0][0]:04x}  {len(x)}/{len(y)} instructions  {r:.3f}')
    if not want: print(bad, 'differ')
main()
