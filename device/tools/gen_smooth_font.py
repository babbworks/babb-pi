#!/usr/bin/env python3
"""Regenerate port/font_smooth.h from DejaVu Sans 11px (4-bit alpha)."""
from PIL import Image, ImageDraw, ImageFont
import pathlib
font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 11)
glyphs, data = [], bytearray()
for code in range(32, 127):
    ch = chr(code); bbox = font.getbbox(ch)
    adv = int(round(font.getlength(ch)))
    w, h = max(0, bbox[2]-bbox[0]), max(0, bbox[3]-bbox[1])
    img = Image.new("L", (max(w, 1), max(h, 1)), 0)
    ImageDraw.Draw(img).text((-bbox[0], -bbox[1]), ch, font=font, fill=255)
    off = len(data); px = list(img.getdata()) if w and h else []
    for i in range(0, len(px), 2):
        data.append(((px[i] >> 4) << 4) | ((px[i+1] >> 4) if i+1 < len(px) else 0))
    glyphs.append((off, w, h, bbox[0], bbox[1], adv))
out = ["/* Smooth anti-aliased font for dense rows: DejaVu Sans 11px",
       " * rendered to 4-bit alpha glyphs (DejaVu licence: free use,",
       " * see dejavu-fonts.org). Generated asset; regenerate with",
       " * tools/gen_smooth_font.py. Baseline offset in y0. */",
       "#ifndef FONT_SMOOTH_H", "#define FONT_SMOOTH_H", "#include <stdint.h>",
       "typedef struct{uint16_t off;uint8_t w,h;int8_t x0,y0,adv;} smooth_glyph;",
       "static const smooth_glyph SMOOTH_GLYPHS[95]={"]
out += [" {%d,%d,%d,%d,%d,%d}," % g for g in glyphs]
out += ["};", "static const uint8_t SMOOTH_DATA[]={"]
out += [" " + ",".join(str(b) for b in data[i:i+16]) + ","
        for i in range(0, len(data), 16)]
out += ["};", "#endif"]
pathlib.Path(__file__).parent.parent.joinpath(
    "port/font_smooth.h").write_text("\n".join(out) + "\n")
print(len(data), "bytes alpha,", len(glyphs), "glyphs")
