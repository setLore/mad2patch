#!/usr/bin/env python3
"""hang.py NAME: the first list of NAME.bin.hang, short: only threads in fmod, SoundRTLib, mad2patch or the main one"""
import re,sys
t=open(f'./logs/{sys.argv[1]}.bin.hang',errors='replace').read().splitlines(); print('ms, step, beat:',[int(x,16) for x in t[0].split()[:3]]); cur=None; out=[]; heads=0
for l in t[1:]:
    if l.startswith(' '): cur and cur.append(l.strip())
    elif len(l.split())==3 and re.match(r'[0-9a-f]{8} [0-9a-f]{8} [0-9a-f]{8} ?$',l): break
    else: cur=[l]; out.append(cur)
for c in out:
    s=[x for x in c[1:] if re.match(r'(fmod|SoundRTLib|mad2patch|igAudio|SoundInfo)',x)]
    if s or c[0].startswith('*'): print(c[0][:60],'|',' '.join(c[1:3]),'|',' '.join(s)[:420])
