import os, sys
from PIL import Image
for g in sys.argv[1:]:
    for k in range(1, 12):
        r = [int(sum(Image.open(f).convert('L').resize((32, 18)).tobytes()) / 576) if os.path.exists(f) else None for f in (f'logs/{g}_{k}.png', f'logs/{g}_{k}-2.png')]
        if any(x is not None for x in r):
            print(g, k, 'brightness:', r)
            t = f'logs/{g}_{k}.threads'
            if r[0] is not None and r[0] < 5 and os.path.exists(t): print(open(t).read())
