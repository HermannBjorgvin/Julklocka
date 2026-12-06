#!/bin/bash
# Export Specctra DSN (read-only on the board), add the antenna keepout, run Freerouting. Output: route/iv3-clock.ses
set -e
H=/home/hermann/Documents/iv3-clock/hardware; cd $H/route
python3 -c "
import pcbnew
b=pcbnew.LoadBoard('$H/iv3-clock.kicad_pcb')
assert pcbnew.ExportSpecctraDSN(b,'iv3-clock.dsn')
" 2>&1 | grep -v assert || true
python3 - <<'PY'
s=open('iv3-clock.dsn').read()
ko='    (keepout "antenna" (rect F.Cu 166500 -58400 194500 -49000))\n    (keepout "antenna" (rect B.Cu 166500 -58400 194500 -49000))\n'
import sys; sys.path.insert(0, '/home/hermann/Documents/iv3-clock/tools')
from place import P, X0, Y0
for k in range(2, 10):  # LED light cut-outs (3.75 x 3.35): no copper within 0.5 mm, except toward the LED's own pads
    x, y = X0 + P[f'D{k}'][0], Y0 + P[f'D{k}'][1]
    for hx, hy in ((2.03, 2.18), (2.6, 0.3)):
        for L in ('F.Cu', 'B.Cu'):
            ko += f'    (keepout "led" (rect {L} {round((x-hx)*1000)} {round(-(y+hy)*1000)} {round((x+hx)*1000)} {round(-(y-hy)*1000)}))\n'
from place import W, D
for L in ('F.Cu', 'B.Cu'):  # 0.5 mm copper-free band along the board edge
    for a, b, c, d in ((0, 0, W, 0.5), (0, D - 0.5, W, D), (0, 0, 0.5, D), (W - 0.5, 0, W, D)):
        ko += f'    (keepout "edge" (rect {L} {round((X0+a)*1000)} {round(-(Y0+d)*1000)} {round((X0+c)*1000)} {round(-(Y0+b)*1000)}))\n'
i=s.find('    (via '); s=s[:i]+ko+s[i:]
for h in ('H1', 'H2', 'H3', 'H4'):  # no copper under the standoffs / screw heads
    x, y = X0 + P[h][0], Y0 + P[h][1]
    for L in ('F.Cu', 'B.Cu'):
        s = s.replace('    (via ', f'    (keepout "mh" (circle {L} 7500 {round(x*1000)} {round(-y*1000)}))\n    (via ', 1)
w=s.find('(wiring'); s=s[:w]+s[w:].replace('(type route)','(type protect)')  # keep the power fanout fixed
open('iv3-clock.dsn','w').write(s)
PY
timeout 1500 java -jar /home/hermann/Documents/iv3-clock/tools/freerouting/freerouting-2.5.0.jar -de iv3-clock.dsn -do iv3-clock.ses -mp ${PASSES:-100} --gui.enabled=false > fr.log 2>&1
grep -v 'Auto-routing pass' fr.log | grep -A30 'could not be routed\|Auto-routing stage completed\|Optimiz' | grep -v '^\s*$' | cut -c1-220 | tail -30
