#!/usr/bin/env python3
"""Concept screens for docs/proposals/ui-levels.md. Not firmware output.

Usage: python3 sheet.py OUTPUT_DIR   (needs Pillow and the DejaVu fonts)
Each screen is drawn at the T-QT's 128x128 and scaled 3x without smoothing.
"""
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

FONTS = "/usr/share/fonts/truetype/dejavu/"
mono = lambda n: ImageFont.truetype(FONTS + "DejaVuSansMono-Bold.ttf", n)
sans = lambda n: ImageFont.truetype(FONTS + "DejaVuSans-Bold.ttf", n)
BLACK, WHITE, GREY, AMBER = (0, 0, 0), (255, 255, 255), (140, 140, 140), (255, 190, 0)


def mark(d, kind, cx, cy, r, col=WHITE):
    w = max(3, r // 5)
    if kind == "out":
        d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=col, width=w)
    elif kind == "in":
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=col)
    elif kind == "paused":
        bar = max(4, r // 2)
        for x in (cx - r * 2 // 3, cx + r * 2 // 3 - bar):
            d.rectangle([x, cy - r, x + bar, cy + r], fill=col)


BLUE, PURPLE = (68, 136, 255), (187, 102, 255)


def icon(d, which, cx, cy):
    """Muse's stepped wedges on a 7x7 grid: LEARN points down, TEACH up."""
    u = 7
    rows = [(1, 1), (3, 2), (5, 2), (7, 2)]  # (width, height) in units, TEACH order
    colour = PURPLE
    if which == "learn":
        rows, colour = rows[::-1], BLUE
    y = cy - 7 * u // 2
    for width, height in rows:
        x = cx - width * u // 2
        d.rectangle([x, y, x + width * u - 1, y + height * u - 1], fill=colour)
        y += height * u


def big(state, which=None, a=None, b=None):
    """Near-maximum circle with the kind of punch drawn inside."""
    im = screen(state, a, b, size=51, cy=55)
    if which:
        d = ImageDraw.Draw(im)
        icon(d, which, 64, 55)
    return im


def screen(kind=None, a=None, b=None, name=None, time=None, waiting=False,
           note=None, size=26, cy=46):
    im = Image.new("RGB", (128, 128), BLACK)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"  # hard pixel edges, as on the panel
    if kind:
        mark(d, kind, 64, cy, size)
    if waiting:
        d.text((112, 4), "+", font=mono(20), fill=WHITE, anchor="ma")
    if name:
        d.text((4, 4), name, font=mono(14), fill=GREY)
    if time:
        d.text((64, 72), time, font=mono(22), fill=WHITE, anchor="ma")
    if note:
        d.text((64, 96), note, font=mono(12), fill=AMBER, anchor="ma")
    if a or b:
        d.line([0, 110, 127, 110], fill=GREY)
        if a:
            d.text((3, 113), a, font=mono(13), fill=WHITE)
        if b:
            d.text((125, 113), b, font=mono(13), fill=WHITE, anchor="ra")
    return im


ROWS = [
    ("Hold screen (D-42)", [
        ("held: buttons record nothing", screen()),
        ("hold both: opens to the mark", screen("out", "IN", "more", cy=52, size=30)),
    ]),
    ("Three control sets (level 2)", [
        ("OUT", screen("out", "IN", "more", cy=52, size=30)),
        ("IN", screen("in", "OUT", "PAUSE", cy=52, size=30)),
        ("PAUSED, also a plain rest", screen("paused", "BACK", "OUT", cy=52, size=30)),
        ("IN, something waiting", screen("in", "OUT", "PAUSE", waiting=True, cy=52, size=30)),
    ]),
    ("Kind of punch (idea): when out, B cycles; A punches in with what is shown", [
        ("work: plain hollow circle", big("out", None, "IN", "kind")),
        ("B once: TEACH", big("out", "teach", "IN", "kind")),
        ("B twice: LEARN (B again: work)", big("out", "learn", "IN", "kind")),
    ]),
    ("The same kinds once in", [
        ("in: work", big("in", None, "OUT", "PAUSE")),
        ("in: TEACH", big("in", "teach", "OUT", "PAUSE")),
        ("in: LEARN", big("in", "learn", "OUT", "PAUSE")),
    ]),
    ("One state, four levels (IN)", [
        ("level 0: screen off", screen()),
        ("level 1: mark only", screen("in", cy=64, size=34)),
        ("level 2: mark and actions", screen("in", "OUT", "PAUSE", cy=52, size=30)),
        ("level 3: name and time", screen("in", "OUT", "PAUSE", name="G-07", time="0:41", size=20)),
    ]),
    ("Level 3 cases (break and earlier day are proposals)", [
        ("out", screen("out", "IN", "more", size=20)),
        ("rest: length so far", screen("paused", "BACK", "OUT", name="G-07", time="0:12", size=20)),
        ("break: 30 provided", screen("paused", "BACK", "OUT", name="BREAK", time="12/30", size=20)),
        ("left in since yesterday", screen("in", "OUT", "PAUSE", name="G-07", time="17:40",
                                           note="SINCE TUE", size=20)),
    ]),
]

SCALE, CELL, GAP, HEAD, CAP = 3, 384, 36, 44, 30
W = GAP + 4 * (CELL + GAP)
H = 100 + len(ROWS) * (HEAD + CELL + CAP + GAP)
sheet = Image.new("RGB", (W, H), (236, 236, 232))
d = ImageDraw.Draw(sheet)
d.text((GAP, 24), "Babb PI: plain logic screens", font=sans(34), fill=BLACK)
d.text((GAP, 68), "Concept, not firmware. A = left button, B = right button. 128x128 shown at 3x.",
       font=sans(18), fill=(80, 80, 80))
y = 110
for title, cells in ROWS:
    d.text((GAP, y), title, font=sans(22), fill=BLACK)
    for i, (caption, im) in enumerate(cells):
        x = GAP + i * (CELL + GAP)
        sheet.paste(im.resize((CELL, CELL), Image.NEAREST), (x, y + HEAD))
        d.text((x, y + HEAD + CELL + 6), caption, font=sans(17), fill=(60, 60, 60))
    y += HEAD + CELL + CAP + GAP

out = Path(sys.argv[1])
sheet.save(out / "ui-levels.jpg", quality=93)
sheet.save(out / "ui-levels.pdf", resolution=150)
