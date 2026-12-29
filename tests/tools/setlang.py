#!/usr/bin/env python3
"""setlang.py PREFIX LANG: language of the game in one of MY test prefixes (ru pl cs de ...; "" = none, English): HKCU\\Software\\Activision\\Madagascar 2, value Language, which the installer writes on Windows"""
import re, sys
p, l = sys.argv[1:3]; f = p + "/pfx/user.reg"; assert "test-prefix" in p; s = open(f, encoding="latin-1", newline="").read()
KEY = r"[Software\\Activision\\Madagascar 2]"      # as written in the file, with two backslashes
at = s.find(KEY)
if at >= 0:      # take the section out
    end = s.find("\n\n", at); s = s[:at] + (s[end + 2:] if end >= 0 else "")
s = s.rstrip("\n") + "\n\n" + KEY + " 1798291413\n#time=1dd953c4e3eb026\n" + (f'"Language"="{l}"\n' if l else "")      # Wine drops a key without values now and then
open(f, "w", encoding="latin-1", newline="").write(s); print(p, "language:", l or "none")
