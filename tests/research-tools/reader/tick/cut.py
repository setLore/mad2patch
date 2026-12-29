import sys
for src,out in (("../../main/src/mad2patch.c","new.inc"),("../../cand/mad2patch.c","old.inc")):
    t=open(src).read(); a=t.index("static void __fastcall tick(u8 *core, void *edx) {"); b=t.index("\n}\n",a)+3; open(out,"w").write(t[a:b])
t=open("../../main/src/mad2patch.c").read()
import re
for w in (r"^.*double base.*$",r"^#define TICK.*$",r"^.*\bavg\b *=.*$"): 
    m=re.search(w,t,re.M); print((m.group(0)[:230]) if m else "-")
