#!/bin/bash
# power-first routing pipeline on scratch copies: manual escapes -> maze pre-routes (B.Cu) -> fanout -> Freerouting
set -e
S=/tmp/claude-1000/-home-hermann-Documents-keyboards/ebb5081c-5bcf-44ea-aaec-c8897f47829d/scratchpad; T=/home/hermann/Documents/iv3-clock/tools
cd $S/rt
cp /home/hermann/Documents/iv3-clock/hardware/iv3-clock.kicad_pcb w0.kicad_pcb; cp /home/hermann/Documents/iv3-clock/hardware/iv3-clock.kicad_pro w0.kicad_pro
python3 $S/rt/manual.py > manual.json
python3 $S/applycopy.py w0.kicad_pcb manual.json w0m.kicad_pcb 2>&1 | grep -v "assert\|swig" | tail -1
cp w0.kicad_pro w0m.kicad_pro
MAZE_LAYERS=B.Cu timeout 1500 python3 $T/maze.py w0m.kicad_pcb pre1.json $(cat pre1.args) 2>&1 | grep -v "assert\|swig" | grep -v "ripped 0" || true
python3 $T/fanout.py pre1.kicad_pcb fan.json 2>&1 | grep -v "assert\|swig"
python3 $S/applycopy.py pre1.kicad_pcb fan.json w1.kicad_pcb 2>&1 | grep -v "assert\|swig" | tail -1
for i in 1 2; do python3 $T/fanout.py w1.kicad_pcb fanF$i.json F1 /+5V 2>&1 | grep -v "assert\|swig"; python3 $S/applycopy.py w1.kicad_pcb fanF$i.json w1.kicad_pcb 2>&1 | grep -v "assert\|swig" | tail -1; done
cp w0.kicad_pro w1.kicad_pro
kicad-cli pcb drc --refill-zones --format json --severity-all -o w1drc.json w1.kicad_pcb >/dev/null 2>&1 || true
python3 -c "
import json,collections;d=json.load(open('w1drc.json'))
print('w1 DRC',collections.Counter(v['type'] for v in d['violations'] if v['type'] not in ('lib_footprint_mismatch','silk_overlap','silk_over_copper','silk_edge_clearance','lib_footprint_issues','copper_edge_clearance','hole_clearance','solder_mask_bridge')))"
