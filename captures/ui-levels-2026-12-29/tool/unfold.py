#!/usr/bin/env python3
"""Storyboard: the log's creation from one mark to ready. Concept only.

Usage: python3 unfold.py OUT.png   (needs Pillow and DejaVu)
"""
import sys
from PIL import Image, ImageDraw, ImageFont

BLACK, WHITE, DIM = (0, 0, 0), (255, 255, 255), (70, 70, 70)
PAPER = (206, 206, 202)


def font(n):
    return ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf", n)


def screen(word, draw):
    im = Image.new("RGB", (128, 128), BLACK)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    draw(d)
    if word:
        d.text((64, 118), word, font=font(13), fill=WHITE, anchor="mm")
    return im


def dot(d, x, y, r, c=WHITE):
    d.ellipse([x - r, y - r, x + r, y + r], fill=c)


def ring(d, r, w=4, x=64, y=54):
    d.ellipse([x - r, y - r, x + r, y + r], outline=WHITE, width=w)


def mark(d):
    dot(d, 64, 54, 6)


def call(d):
    d.line([64, 14, 64, 94], fill=WHITE, width=3)
    dot(d, 40, 54, 9)


def cross(d):
    ring(d, 34)
    dot(d, 64, 54, 6)
    for x, r in ((108, 3), (100, 4), (90, 5)):
        dot(d, x, 54, r)


def reenter(d):
    for r in (44, 28, 14):
        ring(d, r, 3)
    dot(d, 64, 54, 4)


def grid(cols, rows, mine=False):
    """Position c sits at column c%16, row c//16; cells 8 px."""
    def draw(d):
        x0, y0 = 64 - cols * 4, 54 - rows * 4
        for r in range(rows):
            for c in range(cols):
                pos = r * 16 + c
                shut = cols == 16 and pos & 16 and pos & 1  # M and D: not initiable
                dot(d, x0 + c * 8 + 4, y0 + r * 8 + 4, 2, DIM if shut else WHITE)
        if mine:
            d.ellipse([x0, y0, x0 + 8, y0 + 8], outline=(68, 136, 255), width=2)
    return draw


def diamond(d):
    d.polygon([(64, 24), (94, 54), (64, 84), (34, 54)], outline=WHITE, width=5)
    dot(d, 64, 54, 5)


def pair(d):
    for x in (32, 96):
        ring(d, 31, 6, x=x)


STEPS = [
    ("mark", "a distinction", mark), ("call", "a side is named", call),
    ("cross", "the boundary crossed", cross), ("re-enter", "inside itself", reenter),
    ("in", "1: what the mark makes", grid(1, 1)), ("in is may to", "4 relations", grid(4, 1)),
    ("reverse", "each has a reverse: 8", grid(8, 1)), ("self other", "16", grid(16, 1)),
    ("possible", "fact or possible: 32", grid(16, 2)), ("substance", "sign or substance: 64", grid(16, 4)),
    ("world", "frame or world: 128\n(dim: only by way of another)", grid(16, 8)),
    ("GENESIS", "your signature opens\nposition 0", grid(16, 8, True)),
    ("this device", "a board inside yours", reenter), ("terms", "in, is, may, to", grid(4, 1)),
    ("clock", "time enters by anchor", diamond), ("", "ready", pair),
]
SCALE, GAP = 2, 18
CELL = 128 * SCALE
sheet = Image.new("RGB", (GAP + 4 * (CELL + GAP), 4 * (CELL + 66) + 120), PAPER)
d = ImageDraw.Draw(sheet)
d.text((GAP, 16), "The log's creation, one mark to ready", font=font(24), fill=BLACK)
for i, (word, caption, fn) in enumerate(STEPS):
    x, y = GAP + i % 4 * (CELL + GAP), 60 + i // 4 * (CELL + 66)
    sheet.paste(screen(word, fn).resize((CELL, CELL), Image.NEAREST), (x, y))
    d.multiline_text((x, y + CELL + 6), f"{i + 1}. {caption}", font=font(14), fill=BLACK)
d.text((GAP, sheet.height - 52), "1-11: STREAM unfolding. Nothing is written to your log.",
       font=font(17), fill=BLACK)
d.text((GAP, sheet.height - 28), "12-16: each appears only when its entry is written.",
       font=font(17), fill=BLACK)
sheet.save(sys.argv[1])
