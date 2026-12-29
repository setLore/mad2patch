import sys,os
from PIL import Image
H=(lambda q:__import__('os').path.join(__import__('os').environ.get('MAD2TESTS','.'),q))('logs/'); o=Image.new('RGB',(8*230,2*175),'red')
for r,n in enumerate(('wA','wB')):
    for k in range(8):
        f=f"{H}{n}{'' if not k else '-%d'%(k+1)}.png"
        try: i=Image.open(f).convert('RGB')
        except Exception: continue
        i.thumbnail((225,170)); o.paste(i,(k*230,r*175))
o.save(H+'cmp.png')
