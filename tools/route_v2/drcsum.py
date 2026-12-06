"""summarise a DRC json. usage: drcsum.py drc.json"""
import json, collections, sys
d = json.load(open(sys.argv[1]))
IGN = ('lib_footprint_mismatch', 'silk_overlap', 'silk_over_copper', 'silk_edge_clearance', 'lib_footprint_issues')
ACC = ('hole_clearance', 'solder_mask_bridge')  # SW3-5 pegs: accepted
print(collections.Counter(v['type'] for v in d['violations'] if v['type'] not in IGN), 'unconnected', len(d['unconnected_items']))
for v in d['violations']:
    if v['type'] in IGN or v['type'] in ACC:
        continue
    if v['type'] == 'copper_edge_clearance' and all(i['description'].startswith(('Pad', 'Arc', 'Segment', 'Line')) for i in v['items']):
        continue  # LED / side-switch pads at the cut-out / edge: accepted
    print(v['type'], ' | '.join(i['description'][:60] + ' @' + str(round(i['pos']['x'], 3)) + ',' + str(round(i['pos']['y'], 3)) for i in v['items']))
