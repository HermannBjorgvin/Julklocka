#!/usr/bin/env python3
"""build.py: builds the page on which the clock's features are picked, into site/.

site/index.html lists everything in ../../features.json with a switch each; site/previews.json holds a few seconds of
every feature as the firmware itself plays it: the simulator (../../sim) runs the real setup() and loop() and its
tubes and lights are recorded 25 times a second. The page is published as a Claude artifact with a database; the
picks land there, one document a feature (picks/ID: {keep, note}), and state/build says when they are final.
Turning picks into firmware: save them as {"keep": {ID: true/false}} in ../../picks.json and run ../make_features.py.
"""
import base64, json, os, re, shutil, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
FW = os.path.normpath(os.path.join(HERE, "..", ".."))
SITE = os.path.join(HERE, "site")
START = ["prefs tz Atlantic/Reykjavik", "pref bootshow 0"]
def page(n, ms, clock="20:14:50", before=(), after=()):
    return START + list(before) + ["rtc 2026-12-14 " + clock, "boot"] + ["> P %d" % n] + list(after) + ["frames %d" % ms]
# what is recorded for each feature: the script for "sim ui", and what the page says under the picture
PREVIEW = {
    "face_time": (page(0, 6000), "the first 6 s"),
    "face_date": (page(1, 9000, "20:14:04"), "the first 9 s"),
    "face_countdown": (page(2, 11000), "the first 11 s"),
    "set_page": (page(7, 6400), "the first 6 s"),
    "light_show": (page(9, 6000), "6 s"),
    "sparkle": (page(10, 6000), "6 s"),
    "fireworks": (page(11, 10000), "10 s"),
    "wave": (page(12, 6000), "6 s"),
    "rain": (page(13, 8000), "8 s"),
    "snake": (page(14, 12000), "12 s: round the outside, then the zigzag"),
    "slots": (page(15, 9000, "20:14:56"), "9 s around a tenth second"),
    "grand_show": (page(16, 16000, after=["> K 1", "> K 1"]), "16 s from 20 s in: fireflies, the rope, rain and lightning, the snake"),
    "xmas_show": (page(17, 17500), "the first 17 s: snow, candles, the greeting"),
    "carol": (page(18, 16000), "the first 16 s"),
    "match": (page(19, 16000), "the first 16 s"),
    "grinch": (page(20, 16000), "the first 16 s"),
    "nutcracker": (page(21, 16000), "the first 16 s"),
    "hearth": (page(22, 16000), "16 s across the turn of a minute"),
    "snow_globe": (page(23, 14000), "the first 14 s"),
    "candles": (page(24, 10000), "the first 10 s"),
    "frost": (page(25, 16000, "20:14:48"), "16 s across the turn of a minute"),
    "sleigh": (page(26, 18000), "the first 18 s of 46"),
    "hour_strike": (page(0, 11000, "20:59:56"), "nine o'clock"),
    "power_on_show": (["prefs tz Atlantic/Reykjavik", "pref bootshow 1", "rtc 2026-12-14 20:14:30", "boot", "run 7500", "frames 15500"],
                      "the ceremony, 15 s from 7 s in: it catches, spreads, spins up, the time"),
    "xmas_on_faces": (START + ["rtc 2026-12-14 20:14:54", "boot", "> J 1", "> P 0", "frames 13000"], "the time face at Christmas, then a scene as the minute turns"),
}

def record(sim, script):
    """the frames of one script: 56 bytes each (8 segments, 8 brightness, 8 x RGB, 8 fainter segments, 8 their brightness)"""
    out = subprocess.run([sim, "ui"], input="\n".join(script) + "\n", capture_output=True, text=True, check=True).stdout
    frames = []
    for line in out.splitlines():
        f = line.split("\t")
        if len(f) != 6 or not f[0].isdigit(): continue
        b = bytes(int(x, 16) for x in f[1].split()) + bytes(int(x, 16) for x in f[2].split())
        for x in f[3].split(): b += bytes.fromhex(x)
        b += bytes(int(x, 16) for x in f[4].split()) + bytes(int(x, 16) for x in f[5].split())
        assert len(b) == 56, line
        frames.append(b)
    return frames

def pack(frames):
    """the first frame whole; then, a frame: 7 bytes saying which of the 56 changed (bit k of byte k / 8), and those bytes"""
    out, last = bytearray(frames[0]), frames[0]
    for f in frames[1:]:
        mask, changed = bytearray(7), bytearray()
        for k in range(56):
            if f[k] != last[k]: mask[k >> 3] |= 1 << (k & 7); changed.append(f[k])
        out += mask + changed
        last = f
    return bytes(out)

def main():
    os.makedirs(SITE, exist_ok=True)
    spec = json.load(open(os.path.join(FW, "features.json")))
    # the simulator, from a copy of the firmware with every feature in it, whatever this build leaves out
    tmp = tempfile.mkdtemp()
    for d in ("src", "sim"): shutil.copytree(os.path.join(FW, d), os.path.join(tmp, d))
    subprocess.run([sys.executable, os.path.join(FW, "tools", "make_features.py"), "all", "-o", os.path.join(tmp, "src", "features.h")], check=True, capture_output=True)
    sim = os.path.join(tmp, "sim", "sim-all")
    subprocess.run(["g++", "-std=gnu++17", "-O2", "-w", "-Isim/stubs", "-o", sim, "sim/sim.cpp"], cwd=tmp, check=True)
    previews, total = {}, 0
    for f in spec["features"]:
        script, says = PREVIEW[f["id"]]
        frames = record(sim, script)
        packed = pack(frames)
        previews[f["id"]] = {"n": len(frames), "ms": 40, "says": says, "data": base64.b64encode(packed).decode()}
        total += len(packed)
        print("%-15s %4d frames %6d bytes" % (f["id"], len(frames), len(packed)))
    json.dump(previews, open(os.path.join(SITE, "previews.json"), "w"), separators=(",", ":"))
    src = open(os.path.join(FW, "src", "seg7_ascii.h")).read()
    glyphs = [int(x, 16) for x in re.findall(r"0x[0-9A-Fa-f]{2}", src[src.index("SEG7_ASCII[96]"):])][:96]
    html = open(os.path.join(HERE, "page.html")).read()
    data = json.dumps({"spec": spec, "glyphs": glyphs}, ensure_ascii=False, separators=(",", ":")).replace("<", "\\u003c")
    assert "/*DATA*/null" in html
    open(os.path.join(SITE, "index.html"), "w").write(html.replace("/*DATA*/null", data))
    print("site/index.html, site/previews.json (%d KB of frames)" % (total // 1024))

if __name__ == "__main__":
    main()
