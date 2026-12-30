#!/usr/bin/env python3
"""Sheet for docs/proposals/ui-extension.md. Concept only, not firmware.

Usage: python3 extension.py OUT.png   (needs Pillow and DejaVu)
"""
import sys
from PIL import Image, ImageDraw, ImageFont

BLACK, WHITE, TAB, GREY = (0, 0, 0), (255, 255, 255), (58, 58, 58), (120, 120, 120)
BLUE, PURPLE = (68, 136, 255), (187, 102, 255)

LETTERS = {
    "A": "01110 10001 10001 11111 10001 10001 10001", "B": "11110 10001 10001 11110 10001 10001 11110",
    "C": "01110 10001 10000 10000 10000 10001 01110", "D": "11110 10001 10001 10001 10001 10001 11110",
    "E": "11111 10000 10000 11110 10000 10000 11111", "F": "11111 10000 10000 11110 10000 10000 10000",
    "H": "10001 10001 10001 11111 10001 10001 10001", "I": "11111 00100 00100 00100 00100 00100 11111",
    "K": "10001 10010 10100 11000 10100 10010 10001", "L": "10000 10000 10000 10000 10000 10000 11111",
    "M": "10001 11011 10101 10101 10001 10001 10001", "N": "10001 11001 11001 10101 10011 10011 10001",
    "O": "01110 10001 10001 10001 10001 10001 01110", "P": "11110 10001 10001 11110 10000 10000 10000",
    "R": "11110 10001 10001 11110 10100 10010 10001", "S": "01111 10000 10000 01110 00001 00001 11110",
    "T": "11111 00100 00100 00100 00100 00100 00100", "U": "10001 10001 10001 10001 10001 10001 01110",
    "W": "10001 10001 10001 10101 10101 11011 10001", "X": "10001 10001 01010 00100 01010 10001 10001",
    "Y": "10001 10001 01010 00100 00100 00100 00100",
}
# One shape, one meaning, on a 7x7 grid.
ICONS = {
    "name":    "0000000 1111100 1000010 1010001 1000010 1111100 0000000",
    "note":    "1111111 0000000 1111111 0000000 1111111 0000000 1111000",
    "break":   "1111110 1000011 1000011 1000010 0111100 0000000 1111110",
    "switch":  "1001000 1101100 1111110 1111111 1111110 1101100 1001000",
    "new":     "0011100 0011100 1111111 1111111 1111111 0011100 0011100",
    "today":   "0000011 0000011 0011011 0011011 1111011 1111011 1111011",
    "confirm": "0000000 0000011 0000110 1001100 1111000 0110000 0000000",
    "fix":     "1100011 1110111 0111110 0011100 0111110 1110111 1100011",
    "clock":   "0011000 0011000 0011000 0011111 0011111 0000000 0000000",
}


def bitmap(d, x, y, rows, unit, colour):
    for r, row in enumerate(rows.split()):
        for c, bit in enumerate(row):
            if bit == "1":
                d.rectangle([x + c * unit, y + r * unit, x + (c + 1) * unit - 1,
                             y + (r + 1) * unit - 1], fill=colour)


def word_width(word):
    return len(word) * 12 - 2


def tab(d, word, right=False):
    w = word_width(word) + 8
    x = 128 - w if right else 0
    d.rectangle([x, 106, x + w - 1, 127], fill=TAB)
    for i, ch in enumerate(word):
        bitmap(d, x + 4 + i * 12, 110, LETTERS[ch], 2, WHITE)


def base():
    im = Image.new("RGB", (128, 128), BLACK)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    return im, d


def item(icon, verb):
    """A ring item: the icon large, A takes it by name, B turns to the next."""
    im, d = base()
    bitmap(d, 22, 9, ICONS[icon], 12, WHITE)
    tab(d, verb)
    tab(d, "NEXT", True)
    return im


def state(kind):
    im, d = base()
    if kind == "paused":
        for x in (43, 71):
            d.rectangle([x, 20, x + 13, 82], fill=WHITE)
        tab(d, "BACK"); tab(d, "OUT", True)
    else:
        d.ellipse([15, 2, 113, 100], fill=WHITE)
        if kind == "out":
            d.ellipse([25, 12, 103, 90], fill=BLACK)
        tab(d, "IN" if kind == "out" else "OUT")
        tab(d, "KIND" if kind == "out" else "PAUSE", True)
    return im


def cells(position, shape):
    """Two braille cells drawn as dots; bit n of the byte is dot n+1."""
    im, d = base()
    for n, byte in enumerate((position, shape)):
        ox = 14 + n * 62
        for bit, (cx, cy) in enumerate([(0, 0), (0, 1), (0, 2), (1, 0), (1, 1), (1, 2), (0, 3), (1, 3)]):
            x, y = ox + cx * 26, 14 + cy * 28
            if byte >> bit & 1:
                d.ellipse([x, y, x + 17, y + 17], fill=WHITE)
            else:
                d.rectangle([x + 8, y + 8, x + 9, y + 9], fill=GREY)
    return im


ROLES = 4 | 8 | 16          # kind, object, subject
BEGIN, END, INSTANT = 64, 32, 96
ROWS = [
    ("In every ring: B turns, A takes. Hold B: about this one.", [
        ("you are in; hold B", state("in")), ("name it (a code)", item("name", "NAME")),
        ("note it, write later", item("note", "NOTE")), ("break: then pick minutes", item("break", "BREAK")),
        ("switch to another", item("switch", "SWAP")),
    ]),
    ("Hold A: the record", [
        ("hold A, any state", state("out")), ("today's total", item("today", "TODAY")),
        ("reports waiting for you", item("confirm", "CHECK")), ("correct a mark", item("fix", "FIX")),
        ("set the clock", item("clock", "CLOCK")),
    ]),
    ("Raw level: each record as STREAM braille (v0.1b lab view, not an adopted form)", [
        ("punch in (32, opens)", cells(32, ROLES | BEGIN)), ("pause (33)", cells(33, ROLES | INSTANT)),
        ("back (32)", cells(32, ROLES | INSTANT)), ("punch out (32, closes)", cells(32, ROLES | END)),
        ("recalled, a report (96)", cells(96, ROLES | INSTANT)),
    ]),
]

SCALE, GAP = 3, 22
CELL = 128 * SCALE
sheet = Image.new("RGB", (GAP + 5 * (CELL + GAP), len(ROWS) * (CELL + 84) + GAP), (206, 206, 202))
d = ImageDraw.Draw(sheet)
font = lambda n: ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", n)
y = GAP
for title, row in ROWS:
    d.text((GAP, y), title, font=font(23), fill=BLACK)
    for i, (caption, im) in enumerate(row):
        x = GAP + i * (CELL + GAP)
        sheet.paste(im.resize((CELL, CELL), Image.NEAREST), (x, y + 34))
        d.text((x, y + 34 + CELL + 6), caption, font=font(18), fill=BLACK)
    y += CELL + 84
sheet.save(sys.argv[1])
