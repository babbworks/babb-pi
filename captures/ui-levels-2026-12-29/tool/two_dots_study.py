#!/usr/bin/env python3
"""Study sheet for the two-dot mark. Concept only, not firmware.

Usage: python3 two_dots_study.py OUT.png   (needs Pillow and DejaVu)
"""
import pathlib, sys
from PIL import Image, ImageDraw, ImageFont

exec((pathlib.Path(__file__).parent / "extension.py").read_text().split("ROLES =")[0])
LETTERS.update({
    "0": "01110 10001 10011 10101 11001 10001 01110", "1": "00100 01100 00100 00100 00100 00100 01110",
    "2": "01110 10001 00001 00110 01000 10000 11111", "3": "11110 00001 00001 01110 00001 00001 11110",
    "4": "00010 00110 01010 10010 11111 00010 00010", "5": "11111 10000 11110 00001 00001 10001 01110",
    "9": "01110 10001 10001 01111 00001 00010 01100", ":": "00000 00100 00100 00000 00100 00100 00000",
})
NONE, PUNCHED, TOLD, HELD = 0, 1, 2, 3  # HELD: paused, inside the end not yet reached


def dot(d, x, y, size, value):
    def circle(inset, colour):
        d.ellipse([x + inset, y + inset, x + size - 1 - inset, y + size - 1 - inset], fill=colour)
    ring = max(2, size // 9)
    circle(0, WHITE)
    if value != PUNCHED:
        circle(ring, BLACK)
    if value == TOLD:
        circle(size * 3 // 10, WHITE)
    if value == HELD:
        w, h = size // 9, size * 2 // 5
        for bx in (x + size // 2 - w - w // 2 - 1, x + size // 2 + w // 2 + 1):
            d.rectangle([bx, y + (size - h) // 2, bx + w - 1, y + (size + h) // 2], fill=WHITE)


def pair(d, x, y, size, left, right):
    dot(d, x, y, size, left)
    dot(d, x + size, y, size, right)


def word(d, x, y, text):
    for i, ch in enumerate(text):
        bitmap(d, x + i * 12, y, LETTERS[ch], 2, WHITE)


def state(left, right, a=None, b=None, t1=None, t2=None):
    im, d = base()
    pair(d, 0, 14 if (t1 or t2) else 24, 64, left, right)
    if t1:
        word(d, 1, 84, t1)
    if t2:
        word(d, 69, 84, t2)
    if a:
        tab(d, a)
    if b:
        tab(d, b, True)
    return im


def day():
    im, d = base()
    word(d, 29, 3, "TODAY")
    d.line([0, 21, 127, 21], fill=GREY)
    marks = [(1, 1), (1, 1), (2, 1), (1, 2), (1, 1), (1, 0)]
    for n, (left, right) in enumerate(marks):
        pair(d, 6 + (n % 3) * 42, 32 + (n // 3) * 26, 16, left, right)
    word(d, 35, 88, "5:45")
    tab(d, "SHOW")
    tab(d, "DOWN", True)
    return im


SHEET = [
    ("Each button owns the dot above it: left starts, right ends", [
        ("out. A starts", state(NONE, NONE, "IN", "KIND")),
        ("in. B ends, under the empty dot", state(PUNCHED, NONE, "PAUSE", "OUT")),
        ("paused. the end waits", state(PUNCHED, HELD, "BACK", "OUT")),
        ("done, shown briefly", state(PUNCHED, PUNCHED)),
    ]),
    ("A third fill: told later, not punched at the time", [
        ("forgot to punch out, then said when", state(PUNCHED, TOLD, "OK", "FIX", "09:15", "11:30")),
        ("forgot to punch in", state(TOLD, PUNCHED, "OK", "FIX", "09:15", "11:30")),
        ("start missing: needs you", state(NONE, PUNCHED, "ADD", "LATER", None, "11:30")),
        ("a whole day, at a glance", day()),
    ]),
]
SCALE, GAP = 3, 22
CELL = 128 * SCALE
sheet = Image.new("RGB", (GAP + 4 * (CELL + GAP), len(SHEET) * (CELL + 84) + GAP), (206, 206, 202))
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
