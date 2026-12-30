"""asm.py N [DLL]: listing of function N of segment 2 (never the licence check)."""
import common, sys
LIC=78
for n in map(int,sys.argv[1].split(',')):
    if n==LIC: continue
    for r in common.functions(sys.argv[2] if len(sys.argv)>2 else 'ref/TTIHOR.DLL')[n]: print(f'{r[0]:04x} {r[2]}'+(f' ;{r[3]}' if r[3] else ''))
