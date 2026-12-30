#!/usr/bin/env python3
"""Sheet for the two-dot mark (Morgen's idea). Concept only, not firmware.

Usage: python3 two_dots.py OUT.png   (needs Pillow and DejaVu)
"""
import pathlib, sys
from PIL import Image, ImageDraw, ImageFont

# Letters, icons and tabs come from extension.py (everything above its sheet).
exec((pathlib.Path(__file__).parent / "extension.py").read_text().split("ROLES =")[0])

LETTERS.update({
    "0": "01110 10001 10011 10101 11001 10001 01110", "1": "00100 01100 00100 00100 00100 00100 01110",
    "2": "01110 10001 00001 00110 01000 10000 11111", "3": "11110 00001 00001 01110 00001 00001 11110",
    "4": "00010 00110 01010 10010 11111 00010 00010", "5": "11111 10000 11110 00001 00001 10001 01110",
    "8": "01110 10001 10001 01110 10001 10001 01110", "9": "01110 10001 10001 01111 00001 00010 01100",
    ":": "00000 00100 00100 00000 00100 00100 00000",
})
WEDGE = {"learn": ("1111111 0111110 0111110 0011100 0011100 0001000 0001000", BLUE),
         "teach": ("0001000 0001000 0011100 0011100 0111110 0111110 1111111", PURPLE)}


def pair(d, x, y, size, left, right, ring):
    """Two dots that touch: left filled = started, right filled = ended."""
    for i, full in enumerate((left, right)):
        box = [x + i * size, y, x + (i + 1) * size - 1, y + size - 1]
        d.ellipse(box, fill=WHITE)
        if not full:
            d.ellipse([box[0] + ring, box[1] + ring, box[2] - ring, box[3] - ring], fill=BLACK)


def big(left, right, a, b):
    im, d = base()
    pair(d, 0, 20, 64, left, right, 7)
    tab(d, a)
    if b:
        tab(d, b, True)
    return im


ROWS = [(1, 0, "14:05", "learn"), (1, 1, "11:30", None), (1, 1, "09:15", "teach"),
        (0, 1, "08:00", None)]


def listing(wanted):
    """wanted: None for all, else a (left, right) pair."""
    im, d = base()
    if wanted is None:
        for i, ch in enumerate("ALL"):
            bitmap(d, 47 + i * 12, 3, LETTERS[ch], 2, WHITE)
    else:
        pair(d, 46, 1, 18, *wanted, 3)
    d.line([0, 21, 127, 21], fill=GREY)
    rows = [r for r in ROWS if wanted is None or r[:2] == wanted]
    for n, (left, right, time, kind) in enumerate(rows):
        y = 26 + n * 20
        pair(d, 1, y, 15, left, right, 3)
        for i, ch in enumerate(time):
            bitmap(d, 40 + i * 12, y, LETTERS[ch], 2, WHITE)
        if kind:
            bitmap(d, 110, y, WEDGE[kind][0], 2, WEDGE[kind][1])
    tab(d, "SHOW")
    tab(d, "DOWN", True)
    return im


SHEET = [
    ("The state, large", [
        ("out: nothing open", big(0, 0, "IN", "KIND")),
        ("in: started", big(1, 0, "OUT", "PAUSE")),
        ("just punched out: a full record", big(1, 1, "OK", None)),
    ]),
    ("The list: SHOW steps the filter at the top", [
        ("everything", listing(None)),
        ("only finished records", listing((1, 1))),
        ("only what is still open", listing((1, 0))),
    ]),
]
SCALE, GAP = 3, 22
CELL = 128 * SCALE
sheet = Image.new("RGB", (GAP + 3 * (CELL + GAP), len(SHEET) * (CELL + 84) + GAP), (206, 206, 202))
d = ImageDraw.Draw(sheet)
font = lambda n: ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", n)
y = GAP
for title, row in SHEET:
    d.text((GAP, y), title, font=font(23), fill=BLACK)
    for i, (caption, im) in enumerate(row):
        x = GAP + i * (CELL + GAP)
        sheet.paste(im.resize((CELL, CELL), Image.NEAREST), (x, y + 34))
        d.text((x, y + 34 + CELL + 6), caption, font=font(18), fill=BLACK)
    y += CELL + 84
sheet.save(sys.argv[1])
