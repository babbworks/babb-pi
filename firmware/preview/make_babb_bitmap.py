"""Convert the owner's Babb PNG into a 1-bit firmware bitmap."""
import argparse
from pathlib import Path

from PIL import Image

parser = argparse.ArgumentParser()
parser.add_argument("image")
args = parser.parse_args()

image = Image.open(args.image).convert("RGBA")
image = image.resize((52, 62), Image.Resampling.LANCZOS)
canvas = Image.new("RGBA", image.size, (0, 0, 0, 255))
canvas.alpha_composite(image)
mono = canvas.convert("L").point(lambda value: 255 if value >= 128 else 0, mode="1")
raw = mono.tobytes()
lines = [", ".join(f"0x{value:02x}" for value in raw[i:i + 14])
         for i in range(0, len(raw), 14)]
header = "#pragma once\n#include <Arduino.h>\n\n"
header += "// One-bit adaptation of the owner's Babb reference, 52 x 62.\n"
header += "const uint8_t babbBitmap[] PROGMEM = {\n  " + ",\n  ".join(lines) + "\n};\n"
Path(__file__).with_name("src").joinpath("babb_bitmap.h").write_text(header)
