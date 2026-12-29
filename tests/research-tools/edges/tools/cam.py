#!/usr/bin/env python3
"""cam.py FILE.bin.cam [OFFSETS]: the camera manager's floats per step (after its update), by offset"""
import sys, struct
b=open(sys.argv[1],'rb').read(); n=8+0x200; off=[int(x,16) for x in sys.argv[2].split(',')] if len(sys.argv)>2 else list(range(0x30,0x1b0,4)); name=lambda o:f'{o:x}'
print('step k '+' '.join(f'{name(o):>10}' for o in off))
for i in range(0,len(b)//n):
    r=b[i*n:(i+1)*n]; s,k=struct.unpack_from('<II',r); v=[struct.unpack_from('<f',r,8+o)[0] for o in off]; print(s,k,' '.join(f'{x:10.4g}' for x in v))
