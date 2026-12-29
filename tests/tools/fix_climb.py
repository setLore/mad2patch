#!/usr/bin/env python3
"""fix_climb.py [SAVE]: for a save that ends in empty space at the plane (Prepare to Launch, after the briefcases). There the save says "Alex's climb is done" (Alex_Platforming_Pt = 4) but also
"start of the plane part" (Save_Point_P2L = 5), and the game puts nobody into the level. Sets the climb back to 0. Makes a backup next to the save, changes nothing else. Close the game first."""
import os, shutil, struct, subprocess, sys, time, zlib
D = os.path.expanduser("~/.local/share/Steam/steamapps/compatdata/YOUR_ID/pfx/drive_c/users/steamuser/Documents/Activision/Madagascar 2/save_game0")
f = sys.argv[1] if len(sys.argv) > 1 else D; CLIMB, POINT = 0x24, 0x28
if f == D and subprocess.run(["pgrep", "-f", r"game-original.Mad2\.exe"], capture_output=True).returncode == 0: sys.exit("The game is still running. Close it first, then run this again. Nothing was changed.")
if not os.path.exists(f): sys.exit(f"There is no save at {f}. Nothing was changed.")
b = bytearray(open(f, "rb").read()); crc = lambda: zlib.crc32(b[:-4]) ^ 0xffffffff
if len(b) != 13568 or struct.unpack_from("<I", b, 13564)[0] != crc(): sys.exit("This does not look like a good save. Nothing was changed.")
climb, point = struct.unpack_from("<2i", b, CLIMB)
if climb == 0: sys.exit("The climb is already at 0, there is nothing to fix. Nothing was changed.")
k = f + time.strftime(".backup-%Y%m%d-%H%M%S"); shutil.copy2(f, k)
struct.pack_into("<i", b, CLIMB, 0); struct.pack_into("<I", b, 13564, crc()); t = f + ".new"; open(t, "wb").write(b); shutil.copymode(f, t); os.replace(t, f)
print(f"Fixed: climb {climb} -> 0 (checkpoint {point} stays). Backup: {k}")
