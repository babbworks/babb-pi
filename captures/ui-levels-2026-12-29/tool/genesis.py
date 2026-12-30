#!/usr/bin/env python3
"""Sheet: starting, keeping and folding the log. Concept only.

Usage: python3 genesis.py OUT.png   (needs Pillow and DejaVu)
"""
import pathlib, sys
from PIL import Image, ImageDraw, ImageFont

exec((pathlib.Path(__file__).parent / "extension.py").read_text().split("ROLES =")[0])
INK, PAPER, SOFT = (0, 0, 0), (232, 232, 228), (105, 105, 105)
LETTERS.update({"G": "01110 10001 10000 10111 10001 10001 01111",
                "V": "10001 10001 10001 10001 10001 01010 00100"})

sheet = Image.new("RGB", (1500, 1420), PAPER)
d = ImageDraw.Draw(sheet)


def font(n):
    return ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", n)


def say(x, y, text, n=18, colour=INK, centre=False):
    if centre:
        x -= d.textlength(text, font=font(n)) / 2
    d.text((x, y), text, font=font(n), fill=colour)


def dot(x, y, r, kind):
    """punched, told (ring with core), pause, resume."""
    d.ellipse([x - r, y - r, x + r, y + r], fill=INK)
    if kind != "punched":
        d.ellipse([x - r + 4, y - r + 4, x + r - 4, y + r - 4], fill=PAPER)
    if kind == "told":
        d.ellipse([x - 5, y - 5, x + 5, y + 5], fill=INK)
    if kind == "pause":
        for bx in (x - 6, x + 2):
            d.rectangle([bx, y - 8, bx + 3, y + 8], fill=INK)
    if kind == "resume":
        d.polygon([(x - 4, y - 8), (x - 4, y + 8), (x + 8, y)], fill=INK)


def frame(x, y, r):
    d.rectangle([x - r, y - r, x + r, y + r], outline=INK, width=5)
    d.ellipse([x - 4, y - 4, x + 4, y + 4], fill=INK)


def anchor(x, y):
    d.polygon([(x, y - 14), (x + 14, y), (x, y + 14), (x - 14, y)], outline=INK, width=4)


def screen(title, lines=(), a=None, b=None, art=None):
    im, sd = base()

    def word(y, t):
        x = 64 - (len(t) * 12 - 2) // 2
        for i, ch in enumerate(t):
            if ch != " ":
                bitmap(sd, x + i * 12, y, LETTERS[ch], 2, WHITE)
    word(6, title)
    if art == "frame":
        sd.rectangle([34, 30, 94, 90], outline=WHITE, width=7)
        sd.ellipse([59, 55, 69, 65], fill=WHITE)
    elif art == "kinds":
        sd.ellipse([8, 46, 40, 78], outline=WHITE, width=5)
        sd.polygon([(64, 46), (80, 78), (48, 78)], fill=PURPLE)
        sd.polygon([(88, 46), (120, 46), (104, 78)], fill=BLUE)
    elif art == "pair":
        for x in (0, 64):
            sd.ellipse([x, 30, x + 63, 93], outline=WHITE, width=7)
    for i, t in enumerate(lines):
        word(36 + i * 22, t)
    if a:
        tab(sd, a)
    if b:
        tab(sd, b, True)
    return im


say(30, 20, "1. Starting the log happens once, and nothing is filled in silently", 24)
steps = [
    ("an unstarted device", screen("NEW", art="frame", a="START")),
    ("whose log", screen("OWNER", ["MP"], "OK", "BACK")),
    ("what can be punched", screen("KINDS", art="kinds", a="OK", b="BACK")),
    ("when to look again", screen("REVIEW", ["ONE", "YEAR"], "OK", "MORE")),
    ("hold both: sign it", screen("BEGIN", ["HOLD", "BOTH"])),
    ("started, nothing in it", screen("", art="pair", a="IN", b="WORK")),
]
for i, (caption, im) in enumerate(steps):
    x = 30 + i * 244
    sheet.paste(im.resize((224, 224), Image.NEAREST), (x, 62))
    say(x + 112, 292, caption, 16, centre=True)

say(30, 346, "2. The log is one line of single moments. Entries are added, never changed", 24)
Y = 460
d.line([60, Y, 1440, Y], fill=INK, width=3)
entries = [(80, "frame", "genesis"), (200, "anchor", "clock set"), (330, "punched", "in"),
           (450, "pause", "pause"), (570, "resume", "resume"), (690, "punched", "out"),
           (850, "punched", "in"), (1010, "told", "out, told"), (1170, "told", "fix: started\nearlier"),
           (1330, "punched", "in")]
for x, kind, label in entries:
    if kind == "frame":
        d.rectangle([x - 22, Y - 22, x + 22, Y + 22], fill=PAPER)
        frame(x, Y, 22)
    elif kind == "anchor":
        d.rectangle([x - 18, Y - 18, x + 18, Y + 18], fill=PAPER)
        anchor(x, Y)
    else:
        dot(x, Y, 20, kind)
    for n, part in enumerate(label.split("\n")):
        say(x, Y + 30 + n * 20, part, 16, centre=True)
d.arc([850, Y - 62, 1170, Y + 22], 190, 350, fill=SOFT, width=2)
say(1010, Y - 82, "points back; the first entry stays", 15, SOFT, True)

say(30, 556, "3. The fold reads the line and pairs the dots. It is worked out, never stored as truth", 24)
folds = [(510, ("punched", "punched"), "first stretch, one pause"),
         (930, ("told", "told"), "second: start fixed, end told"),
         (1330, ("punched", None), "open now")]
for x, (left, right), label in folds:
    for k, cx in ((left, x - 26), (right, x + 26)):
        if k:
            dot(cx, 640, 26, k)
        else:
            d.ellipse([cx - 26, 614, cx + 26, 666], outline=INK, width=5)
    say(x, 676, label, 16, centre=True)
say(60, 626, "today: 2 done, 1 open", 22)

say(30, 736, "4. A seal fixes everything before it. A saved fold makes restart quick", 24)
Y = 850
d.line([60, Y, 1440, Y], fill=INK, width=3)
for x in range(90, 660, 62):
    dot(x, Y, 15, "punched")
d.rectangle([700, Y - 44, 716, Y + 44], fill=INK)
for x in range(770, 1400, 62):
    dot(x, Y, 15, "punched")
say(708, Y - 72, "seal: a fingerprint of all before", 17, centre=True)
d.rectangle([590, Y + 80, 826, Y + 150], outline=INK, width=3)
say(708, Y + 92, "saved fold", 18, centre=True)
say(708, Y + 118, "totals, what is open", 15, SOFT, True)
d.line([708, Y + 46, 708, Y + 80], fill=INK, width=2)
say(330, Y + 40, "may be moved off the device once the", 16, centre=True)
say(330, Y + 62, "seal and saved fold are both kept", 16, centre=True)
say(1085, Y + 40, "restart reads the saved fold,", 16, centre=True)
say(1085, Y + 62, "then only these", 16, centre=True)
say(30, 1040, "If the saved fold and the full line ever disagree, the full line wins.", 18)

say(30, 1100, "5. Two different chains, kept apart", 24)
for x, head, body in (
        (30, "On the device", ["Each record carries a check value chained to the one before,",
                               "in the order written. It catches damage and torn writes.",
                               "It already exists in the current firmware."]),
        (760, "On a computer", ["STREAM's history digest is worked out in STREAM's own",
                                "order after checking each act is legal. Only this one",
                                "lets two parties show they hold the same log."])):
    say(x, 1150, head, 21)
    for n, line in enumerate(body):
        say(x, 1184 + n * 27, line, 17)

say(30, 1300, "Marks", 21)
frame(60, 1360, 16); say(88, 1348, "genesis", 17)
anchor(230, 1360); say(254, 1348, "clock set", 17)
for x, k, t in ((420, "punched", "punched"), (580, "told", "told later"),
                (760, "pause", "pause"), (900, "resume", "resume")):
    dot(x, 1360, 17, k); say(x + 28, 1348, t, 17)
d.rectangle([1060, 1338, 1072, 1382], fill=INK); say(1084, 1348, "seal", 17)

sheet.crop((0, 0, 1500, 1420)).save(sys.argv[1])
