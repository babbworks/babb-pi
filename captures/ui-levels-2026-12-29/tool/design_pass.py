#!/usr/bin/env python3
"""Design pass on the plain screens: device screen dumps (top) against a proposal.

Usage: python3 design_pass.py DUMP_DIR OUT.png   (needs Pillow)
Only rectangles, circles and a 5x7 letter table, so firmware can draw the same.
"""
import sys
from PIL import Image, ImageDraw, ImageFont

BLACK, WHITE, TAB = (0, 0, 0), (255, 255, 255), (58, 58, 58)
BLUE, PURPLE = (68, 136, 255), (187, 102, 255)
GLYPHS = {  # 5x7, one int per row
    "A": (14, 17, 17, 31, 17, 17, 17), "B": (30, 17, 17, 30, 17, 17, 30),
    "C": (14, 17, 16, 16, 16, 17, 14), "D": (30, 17, 17, 17, 17, 17, 30),
    "E": (31, 16, 16, 30, 16, 16, 31), "I": (31, 4, 4, 4, 4, 4, 31),
    "K": (17, 18, 20, 24, 20, 18, 17), "N": (17, 25, 25, 21, 19, 19, 17),
    "O": (14, 17, 17, 17, 17, 17, 14), "P": (30, 17, 17, 30, 16, 16, 16),
    "S": (15, 16, 16, 14, 1, 1, 30), "T": (31, 4, 4, 4, 4, 4, 4),
    "U": (17, 17, 17, 17, 17, 17, 14),
}


def width(word):
    return len(word) * 12 - 2


def text(d, x, y, word):
    for n, ch in enumerate(word):
        for row, bits in enumerate(GLYPHS[ch]):
            for col in range(5):
                if bits & (16 >> col):
                    px, py = x + n * 12 + col * 2, y + row * 2
                    d.rectangle([px, py, px + 1, py + 1], fill=WHITE)


def tab(d, word, right=False):
    w = width(word) + 8
    x = 128 - w if right else 0
    d.rectangle([x, 106, x + w - 1, 127], fill=TAB)
    text(d, x + 4, 110, word)


def disc(d, r, colour):
    d.ellipse([64 - r, 51 - r, 64 + r, 51 + r], fill=colour)


def wedge(d, kind):
    rows, colour = [(1, 1), (3, 2), (5, 2), (7, 2)], PURPLE
    if kind == "learn":
        rows, colour = rows[::-1], BLUE
    y = 51 - 24
    for w, h in rows:
        x = 64 - w * 7 // 2
        d.rectangle([x, y, x + w * 7 - 1, y + h * 7 - 1], fill=colour)
        y += h * 7


def screen(state, kind="work"):
    im = Image.new("RGB", (128, 128), BLACK)
    d = ImageDraw.Draw(im)
    if state == "paused":
        for x in (43, 71):
            d.rectangle([x, 20, x + 13, 82], fill=WHITE)
        tab(d, "BACK")
        tab(d, "OUT", True)
    elif state in ("out", "in"):
        disc(d, 49, WHITE)
        if state == "out":
            disc(d, 39, BLACK)
        if kind != "work":
            wedge(d, kind)
        tab(d, "IN" if state == "out" else "OUT")
        tab(d, "KIND" if state == "out" else "PAUSE", True)
    return im


def dumped(path):
    im = Image.new("RGB", (128, 128))
    for y, row in enumerate(open(path).read().split()):
        for x in range(128):
            v = int(row[4 * x:4 * x + 4], 16)
            im.putpixel((x, y), (((v >> 11) & 31) * 255 // 31,
                                 ((v >> 5) & 63) * 255 // 63, (v & 31) * 255 // 31))
    return im


dumps, out = sys.argv[1], sys.argv[2]
cases = [("01-out-work", "out", "work"), ("02-out-teach", "out", "teach"),
         ("04-in-learn", "in", "learn"), ("05-paused", "paused", "work")]
sheet = Image.new("RGB", (4 * 408 + 24, 2 * 432 + 24), (206, 206, 202))
d = ImageDraw.Draw(sheet)
font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 18)
for i, (name, state, kind) in enumerate(cases):
    for j, (label, im) in enumerate((("on the device now", dumped(f"{dumps}/{name}.hex")),
                                     ("proposed", screen(state, kind)))):
        x, y = 24 + i * 408, 24 + j * 432
        sheet.paste(im.resize((384, 384), Image.NEAREST), (x, y))
        d.text((x, y + 392), label, font=font, fill=BLACK)
sheet.save(out)
