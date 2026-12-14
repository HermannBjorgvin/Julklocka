#!/usr/bin/env python3
"""make_features.py [PICKS.json] [-o FEATURES.h]: writes ../src/features.h, which says what this build includes.

../features.json lists everything that can be left out. PICKS.json is what the picker page saves:
{"keep": {"sparkle": false, "carol": true, ...}}; a feature it does not name is kept. Without the argument it is
../picks.json, the choices this firmware is built from; "all" keeps everything. A feature that is left out is not
compiled in: SET passes over its page and "P n" refuses it.
"""
import json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
spec = json.load(open(os.path.join(HERE, "..", "features.json")))
args = sys.argv[1:]
dest = os.path.join(HERE, "..", "src", "features.h")
if "-o" in args: dest = args.pop(args.index("-o") + 1); args.remove("-o")
picks = args[0] if args else os.path.join(HERE, "..", "picks.json")
keep = {} if picks == "all" else json.load(open(picks)).get("keep", {})
known = {f["id"] for f in spec["features"]}
for k in keep:
    if k not in known: sys.exit("%s: no such feature (see features.json)" % k)
out = ["// What this build includes: written by tools/make_features.py from features.json%s." % ("" if picks == "all" else " and " + os.path.basename(picks)),
       "// 1 = kept, 0 = left out (not compiled in; SET passes over its page). Do not edit by hand.", "#pragma once"]
dropped = []
for f in spec["features"]:
    if not f["macro"]: continue
    on = bool(keep.get(f["id"], True))
    if not on: dropped.append(f["name"])
    out.append("#define %-22s %d  // %s" % (f["macro"], on, f["name"]))
open(dest, "w").write("\n".join(out) + "\n")
print("features.h: left out: " + (", ".join(dropped) if dropped else "nothing"))
