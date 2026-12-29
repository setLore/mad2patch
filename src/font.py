#!/usr/bin/env python3
"""font.py: makes font.h, the letters of the line in the corner, from Noto Sans Bold (SIL Open Font License): black and white, digits 48 dots high, 68 rows (row 51 = below the digits), 48 columns"""
from PIL import Image, ImageDraw, ImageFont
import os
T = "0123456789bfnopst"; size = 10; path = "/usr/share/fonts/noto/NotoSans-Bold.ttf"
while (lambda b: b[3] - b[1])(ImageFont.truetype(path, size).getbbox("1")) < 48: size += 1
f = ImageFont.truetype(path, size); base = f.getbbox("1", anchor="ls"); out, adv = [], []
for c in T:
    i = Image.new("1", (48, 68)); d = ImageDraw.Draw(i); d.fontmode = "1"; d.text((0, 51), c, 1, font=f, anchor="ls"); adv.append(round(f.getlength(c)))
    b = f.getbbox(c, anchor="ls"); assert b[0] >= 0 and b[2] <= 48 and 51 + b[1] >= 0 and 51 + b[3] <= 68, (c, b); out.append(i.tobytes())
h = f"/* made by font.py from Noto Sans Bold, SIL Open Font License */\nstatic const char glyphs[] = \"{T}\"; static const u8 advance[] = {{ {', '.join(map(str, adv))} }}, font[][408] = {{\n"
h += "".join("{" + ",".join(map(str, g)) + "},\n" for g in out) + "};\n"
open(os.path.dirname(os.path.abspath(__file__)) + "/font.h", "w").write(h); print("size", size, "digit box", base, "advance", dict(zip(T, adv)))
