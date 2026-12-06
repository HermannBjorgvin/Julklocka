# SES -> copy, widen neck-downs, rip clashes, DRC; then print maze specs for what is left. usage: post.sh SES
S=/tmp/claude-1000/-home-hermann-Documents-keyboards/ebb5081c-5bcf-44ea-aaec-c8897f47829d/scratchpad; T=/home/hermann/Documents/iv3-clock/tools; cd $S/rt
F="grep -v assert\|swig"
python3 $T/ses_apply.py $1 > ../fr/ses_all.json
python3 ../fr/dedupe.py w1.kicad_pcb ../fr/ses_all.json ../fr/ses_new.json 2>&1 | grep -v "assert\|swig"
python3 -c "
import json;d=json.load(open('../fr/ses_new.json'))
for c in d:
  if c[0]=='route_trace' and c[1]['width']<0.15: c[1]['width']=0.15
json.dump(d,open('../fr/ses_w.json','w'))"
python3 ../applycopy.py w1.kicad_pcb ../fr/ses_w.json w2.kicad_pcb 2>&1 | grep -v "assert\|swig" | tail -1; cp w1.kicad_pro w2.kicad_pro
kicad-cli pcb drc --refill-zones --format json --severity-all -o w2drc.json w2.kicad_pcb >/dev/null 2>&1
python3 ripbad.py w2.kicad_pcb w2drc.json ../fr/ses_w.json ../fr/ses_r.json 2>&1 | grep -v "assert\|swig"
python3 ../applycopy.py w1.kicad_pcb ../fr/ses_r.json w2.kicad_pcb 2>&1 | grep -v "assert\|swig" | tail -1
kicad-cli pcb drc --refill-zones --format json --severity-all -o w2drc.json w2.kicad_pcb >/dev/null 2>&1
python3 drcsum.py w2drc.json; python3 ../uncspec.py w2drc.json
