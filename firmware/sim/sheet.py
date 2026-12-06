#!/usr/bin/env python3
"""Pictures of a show from sim's output: contact sheets (PNG) and a transcript.

usage: sim carol | sheet.py OUT_PREFIX [every_ms=150] [columns=6] [rows=24]
Writes OUT_PREFIX-NN.png (one frame every every_ms, read left to right, top to bottom, the time in seconds beside
each) and OUT_PREFIX.txt (one line every 100 ms: the text on the tubes, each tube's brightness 0-9 or a to k in
twentieths of the slot, and the lights).
"""
import re, sys, os
from PIL import Image, ImageDraw

here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "src", "seg7_ascii.h")).read()
ASCII = [int(x, 16) for x in re.findall(r"0x[0-9A-Fa-f]{2}", src[src.index("SEG7_ASCII[96]"):])][:96]
FONT = [0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F]

def char(v):
    v &= 0x7F
    if v == 0: return " "
    if v == 0x40: return "-"
    if v in FONT: return str(FONT.index(v))
    for want in "AbCcdEFGHhIiJLnOoPqrStUuY":
        if ASCII[ord(want) - 32] == v: return want
    return next((chr(i + 32) for i in range(1, 95) if ASCII[i] == v), "#")

def steps(share, level=9):  # half ticks lit, as applyBrightness() works it out at the top level: 0..20
    return (10 * 2 * share + 127) // 255

rows_in = [l.rstrip("\n").split("\t") for l in sys.stdin if l.strip()]
hexes = lambda r, k: [int(x, 16) for x in r[k].split()] if len(r) > k else [0] * 8
frames = [(int(r[0]), hexes(r, 1), hexes(r, 2), hexes(r, 3), hexes(r, 4), hexes(r, 5)) for r in rows_in]
prefix = sys.argv[1]
every = int(sys.argv[2]) if len(sys.argv) > 2 else 150
cols = int(sys.argv[3]) if len(sys.argv) > 3 else 6
rows = int(sys.argv[4]) if len(sys.argv) > 4 else 24

TW, TH, PAD, LABEL = 30, 46, 6, 44           # a tube's cell, the gap round a frame, room for the time
FW, FH = LABEL + 8 * TW + PAD, TH + 14 + PAD
SEGS = {0: (6, 3, 20, 3), 1: (22, 5, 22, 20), 2: (22, 26, 22, 41), 3: (6, 43, 20, 43), 4: (4, 26, 4, 41),
        5: (4, 5, 4, 20), 6: (6, 23, 20, 23)}

def draw(d, x0, y0, fr):
    ms, seg, br, led, faint, fbr = fr
    d.text((x0 + 2, y0 + 16), f"{ms / 1000:6.2f}", fill=(120, 120, 120))
    for i in range(8):
        x, y = x0 + LABEL + i * TW, y0
        r, g, b = led[i] >> 16 & 255, led[i] >> 8 & 255, led[i] & 255
        lit = tuple(int(255 * (c / 255) ** 0.45) for c in (r, g, b))  # lifted, so dim lights can be judged
        d.rounded_rectangle((x + 3, y + TH + 3, x + TW - 5, y + TH + 11), 3, fill=lit)
        # a segment is lit for the longer of the times of the sets it is in (the frame's, the fainter one's)
        def colour(bit):
            k = max(steps(br[i]) if seg[i] >> bit & 1 else 0, steps(fbr[i]) if faint[i] >> bit & 1 else 0) / 20
            return tuple(int(c * k ** 0.6) for c in (110, 255, 215)) if k else (22, 26, 26)
        for s, (ax, ay, bx, by) in SEGS.items():
            d.line((x + ax, y + ay, x + bx, y + by), fill=colour(s), width=3)
        d.ellipse((x + 24, y + 41, x + 28, y + 45), fill=colour(7))

picked = [fr for fr in frames if fr[0] % every < (frames[1][0] - frames[0][0])]
per = cols * rows
for n in range(0, len(picked), per):
    part = picked[n:n + per]
    im = Image.new("RGB", (cols * FW + PAD, ((len(part) + cols - 1) // cols) * FH + PAD), (0, 0, 0))
    d = ImageDraw.Draw(im)
    for k, fr in enumerate(part): draw(d, PAD + (k % cols) * FW, PAD + (k // cols) * FH, fr)
    im.save(f"{prefix}-{n // per + 1:02d}.png")
with open(prefix + ".txt", "w") as out:
    for ms, seg, br, led, faint, fbr in frames:
        if ms % 100 >= (frames[1][0] - frames[0][0]): continue
        text = "".join(char(v) + ("." if v & 0x80 else " ") for v in seg)
        level = "".join("0123456789abcdefghijk"[steps(b)] if s else "." for s, b in zip(seg, br))
        more = ""
        if any(faint):  # the fainter set: its segments (hex) and their level
            more = "  faint " + " ".join(f"{v:02X}" if v else "--" for v in faint) + "  " + \
                   "".join("0123456789abcdefghijk"[steps(b)] if s else "." for s, b in zip(faint, fbr))
        out.write(f"{ms / 1000:7.1f}  [{text}]  {level}  " + " ".join(f"{c:06X}" for c in led) + more + "\n")
print(f"{len(picked)} frames on {(len(picked) + per - 1) // per} sheets, transcript in {prefix}.txt")
