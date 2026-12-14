#!/usr/bin/env python3
"""make_features.py [PICKS.json]: writes ../src/features.h, which says what this build of the firmware includes.

../features.json lists everything that can be left out. PICKS.json is what the picker page saves:
{"keep": {"sparkle": false, "carol": true, ...}}; a feature it does not name is kept. Without PICKS.json everything is
kept. A feature that is left out is not compiled in: SET passes over its page and "P n" refuses it.
"""
import json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
spec = json.load(open(os.path.join(HERE, "..", "features.json")))
keep = json.load(open(sys.argv[1])).get("keep", {}) if len(sys.argv) > 1 else {}
known = {f["id"] for f in spec["features"]}
for k in keep:
    if k not in known: sys.exit("%s: no such feature (see features.json)" % k)
out = ["// What this build includes: written by tools/make_features.py from features.json%s." % (" and " + os.path.basename(sys.argv[1]) if len(sys.argv) > 1 else ""),
       "// 1 = kept, 0 = left out (not compiled in; SET passes over its page). Do not edit by hand.", "#pragma once"]
dropped = []
for f in spec["features"]:
    if not f["macro"]: continue
    on = bool(keep.get(f["id"], True))
    if not on: dropped.append(f["name"])
    out.append("#define %-22s %d  // %s" % (f["macro"], on, f["name"]))
open(os.path.join(HERE, "..", "src", "features.h"), "w").write("\n".join(out) + "\n")
print("features.h: left out: " + (", ".join(dropped) if dropped else "nothing"))
