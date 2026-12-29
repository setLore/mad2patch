#!/usr/bin/env python3
"""cold.py GAMEDIR: takes the start files of that copy of the game out of the memory cache, so that the next start reads them from the disk"""
import glob, os, sys
for f in glob.glob(sys.argv[1] + "/**/*", recursive=True):
    if os.path.isfile(f) and (os.path.getsize(f) < 5e7 or "global" in f or "itle" in f):
        d = os.open(f, os.O_RDONLY); os.fdatasync(d); os.posix_fadvise(d, 0, 0, os.POSIX_FADV_DONTNEED); os.close(d)
