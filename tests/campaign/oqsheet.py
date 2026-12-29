"""oqsheet.py NAME "SECONDS": the pictures of one optquit.sh run on one sheet -> logs/oq_NAME_all.png"""
from PIL import Image, ImageDraw
import os, sys
L = os.path.join(os.environ.get('MAD2TESTS','.'),'logs/')
n, t = sys.argv[1], sys.argv[2].split(); o = Image.new('RGB', (5 * 322, (len(t) + 4) // 5 * 196), 'red'); d = ImageDraw.Draw(o)
for i, s in enumerate(t):
    f = f"{L}oq_{n}{'' if i == 0 else '-%d' % (i + 1)}.png"
    if os.path.exists(f): im = Image.open(f).convert('RGB'); im.thumbnail((320, 180)); o.paste(im, (i % 5 * 322, i // 5 * 196 + 12))
    d.text((i % 5 * 322 + 2, i // 5 * 196), s + ' s', fill='yellow')
o.save(f'{L}oq_{n}_all.png')
