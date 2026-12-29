#!/usr/bin/env python3
"""sheet.py OUT.png WIDTH PICTURE ...: small copies side by side with their names (4 a row)."""
import sys, os
from PIL import Image, ImageDraw
out, w = sys.argv[1], int(sys.argv[2]); ps = [p for p in sys.argv[3:] if os.path.exists(p)]; h = w * 9 // 16
s = Image.new('RGB', (min(len(ps), 4) * w, (len(ps) + 3) // 4 * (h + 14)), 'gray'); d = ImageDraw.Draw(s)
for i, p in enumerate(ps):
    x, y = i % 4 * w, i // 4 * (h + 14); im = Image.open(p).convert('RGB'); s.paste(im.resize((w, h)), (x, y + 14)); d.text((x + 3, y + 1), f'{os.path.basename(p)} {im.size[0]}x{im.size[1]}', 'white')
s.save(out)
