"""relsheet.py CASE ... : the pictures of rel.sh as one sheet, logs/camp/release.png"""
import sys; from PIL import Image
H=(lambda q:__import__('os').path.join(__import__('os').environ.get('MAD2TESTS','.'),q))(''); V=sys.argv[1:]; o=Image.new('RGB',(4*330,len(V)*190),'red')
for r,v in enumerate(V):
    for k,s in enumerate(('','-2','-3','-4')):
        try: i=Image.open(f'{H}logs/rel_{v}{s}.png').convert('RGB')
        except OSError: print(v,s,'none'); continue
        i.thumbnail((325,185)); o.paste(i,(k*330,r*190))
o.save(H+'logs/camp/release.png')
