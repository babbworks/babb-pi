#!/usr/bin/env python3
"""Render the T-QT Pro screens from the real sources into a PDF + JPEGs.

Usage: render.py BUILD_DIR   (needs Pillow, gcc, g++; BABB_VENDOR optional)
Writes the sheets into the parent of this tool/ folder.
"""
import os
import subprocess
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

tool = Path(__file__).resolve().parent
out = tool.parent
device = out.parent.parent / "device"
vendor = Path(os.environ.get("BABB_VENDOR", Path.home() / "vendor/vendor-lilygo-t-qt"))
build = Path(sys.argv[1]).resolve()
build.mkdir(parents=True, exist_ok=True)

# 1. Lift the drawing code out of the firmware, unmodified.
src = (device / "firmware/src/main.cpp").read_text()
block = src[src.index("static const uint8_t b_mark[]"):src.index("void setup(){")]
paint = block[block.index("    /* Colour roles:"):block.rindex("}")]
(build / "fw_draw.inc").write_text(
    block + "static void render_model(ui_model m,ui_face face){\n" + paint + "}\n")

# 2. Compile with the product C sources and run.
objs = []
for name in ["core/babb", "port/gesture", "port/view", "port/app", "port/grid",
             "port/journal", "port/ui", "port/bonjour"]:
    obj = build / (name.split("/")[1] + ".o")
    subprocess.run(["gcc", "-std=c99", "-O1", "-c", device / f"{name}.c", "-o", obj], check=True)
    objs.append(obj)
subprocess.run(["g++", "-O1", "-w", f"-I{device}", f"-I{vendor}/lib/TFT_eSPI", f"-I{build}",
                tool / "harness.cpp", *objs, "-o", build / "harness"], check=True)
subprocess.run([build / "harness", build], check=True)

rows = [line.rstrip("\n").split("\t") for line in (build / "manifest.tsv").read_text().splitlines()]
head = subprocess.run(["git", "-C", device, "rev-parse", "--short", "HEAD"],
                      capture_output=True, text=True, check=True).stdout.strip()


def font(size, bold=False):
    return ImageFont.truetype(
        f"/usr/share/fonts/truetype/dejavu/DejaVuSans{'-Bold' if bold else ''}.ttf", size)


def screen(n, size):
    return Image.open(build / f"f{n:03d}.ppm").resize((size, size), Image.NEAREST)


def page(title, subtitle, height, width=2480):
    img = Image.new("RGB", (width, height), "#e9e7e2")
    d = ImageDraw.Draw(img)
    d.text((80, 50), title, font=font(56, True), fill="#111")
    d.text((80, 130), subtitle, font=font(30), fill="#444")
    return img, d


def wrap(d, text, f, width):
    lines, cur = [], ""
    for word in text.split():
        if cur and d.textlength(f"{cur} {word}", font=f) > width:
            lines.append(cur)
            cur = word
        else:
            cur = f"{cur} {word}".strip()
    return lines + [cur] if cur else lines


SUB = f"Firmware draw() at {head}, real TFT_eSPI fonts, 128x128. Rendered on host, not photographed."

# Catalog pages: 5 columns x 4 rows of 3x screens.
catalog = [r for r in rows if r[0] == "catalog"]
pages = []
for p in range(0, len(catalog), 20):
    img, d = page(f"Babb T-QT: face catalog {p // 20 + 1}/3", SUB, 2560)
    for i, (_, n, title, note, issues) in enumerate(catalog[p:p + 20]):
        x, y = 100 + (i % 5) * 470, 210 + (i // 4 * 0 + i // 5) * 580
        img.paste(screen(int(n), 384), (x, y))
        d.text((x, y + 394), title, font=font(30, True), fill="#111")
        ty = y + 434
        if note:
            d.text((x, ty), note, font=font(22), fill="#8a5a00")
            ty += 30
        for line in wrap(d, issues.rstrip("; "), font(20), 420)[:4]:
            d.text((x, ty), line, font=font(20), fill="#b00020")
            ty += 25
    pages.append(img)

# Flow pages: one row per step sequence, wrapping at 7.
flows = {}
for r in rows:
    if r[0] != "catalog":
        flows.setdefault(r[0], []).append(r)
groups = list(flows.items())
for p in range(0, len(groups), 5):
    chunk = groups[p:p + 5]
    height = 220 + sum(70 + ((len(s) + 6) // 7) * 440 for _, s in chunk)
    img, d = page(f"Babb T-QT: how screens join {p // 5 + 1}/2",
                  "Each frame follows real gestures through app_gesture(). L/R = short press; hold; both.", height)
    y = 210
    for name, steps in chunk:
        d.text((80, y), name, font=font(38, True), fill="#111")
        y += 60
        for i, (_, n, act, _note, issues) in enumerate(steps):
            x, yy = 80 + (i % 7) * 340, y + (i // 7) * 440
            img.paste(screen(int(n), 300), (x, yy))
            if issues:
                d.rectangle([x - 6, yy - 6, x + 305, yy + 305], outline="#b00020", width=5)
            for j, line in enumerate(wrap(d, act, font(24), 300)[:3]):
                d.text((x, yy + 312 + j * 30), line, font=font(24), fill="#222")
        y += ((len(steps) + 6) // 7) * 440 + 10
    pages.append(img)

# True-size page: A4 at 4x the panel density, so print at 100% = 15.2 mm.
dpi = 128 * 4 / (15.2064 / 25.4)
a4 = (round(210 / 25.4 * dpi), round(297 / 25.4 * dpi))
true = Image.new("RGB", a4, "white")
d = ImageDraw.Draw(true)
d.text((300, 250), "True size: print at 100%. Each screen is 15.2 mm.", font=font(110, True), fill="#111")
for i, (_, n, *_rest) in enumerate(catalog):
    true.paste(screen(int(n), 512), (300 + (i % 8) * 830, 550 + (i // 8) * 740))

for i, img in enumerate(pages, 1):
    img.save(out / f"babb-faces-p{i}.jpg", quality=92)
# Screen pages are laid out at A4 width (2480 px = 300 dpi).
true.resize((true.width // 2, true.height // 2), Image.NEAREST).save(build / "true.png")
pages_pdf = out / "babb-faces.pdf"
pages[0].save(pages_pdf, save_all=True, append_images=pages[1:], resolution=300.0)
true.save(out / "babb-faces-true-size.pdf", resolution=dpi)

flagged = [r for r in rows if len(r) > 4 and r[4]]
print(f"{len(rows)} frames, {len(flagged)} with overlap/clipping")
for r in flagged:
    print(f"  {r[0]} | {r[2]} | {r[4]}")
