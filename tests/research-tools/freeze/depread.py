#!/usr/bin/env python3
"""depread.py FILE.dep [FILE.dep ...]: names the locks by the place that takes them (fmlocks.txt), merges, says which orders occurred in which threads, circles, waits"""
import re, sys, collections
C = {}; f = ""
for l in open("./swarm/freeze/fmlocks.txt"):
    m = re.match(r"\s+([0-9a-f]+) (ENTER|SWAIT) (.*)", l)
    if not m: f = l.split()[0]; continue
    op = m[3]; q = re.search(r"\+0x([0-9a-f]+)\]", op) or re.search(r"ds:0x100?([0-9a-f]+)", op); C["fmod:%08x" % (int(m[1], 16) + 5)] = (("cs." if m[2] == "ENTER" else "sem.") + (q[1] if q else "?") , f)
C.update({"fmod:000186b5": ("cs.9864", ""), "fmod:00018706": ("cs.9864", ""), "fmod:000481db": ("mem", ""), "fmod:00047f91": ("mem", ""), "fmod:0004832c": ("mem", ""), "fmod:000516d6": ("cs.516d6", ""), "fmod:000516df": ("cs.516df", ""), "fmod:0005a3a8": ("cs.5a3a8", ""), "igCore:000746e1": ("pool", ""), "igCore:00043816": ("MASTER", ""), "igCore:0004ba17": ("MASTER", ""), "SoundRTLib:0000189a": ("MASTER", ""), "SoundRTLib:00001a5c": ("MASTER", ""), "SoundRTLib:00001c38": ("MASTER", ""), "SoundRTLib:00001b98": ("MASTER", "")})
def cls(p): return C[p][0] if p in C else p
S = collections.defaultdict(lambda: [0, 0, 0, 0, 0]); P = collections.defaultdict(collections.Counter); ex = {}; K = []
for n in sys.argv[1:]:
    main = ""
    for l in open(n):
        w = l.split()
        if w[0] == "M": main = w[1]; print(n.split("/")[-1], "lost", w[-1])
        elif w[0] == "S": s = S[cls(w[1]), w[2]]; s[0] += int(w[3]); s[1] = max(s[1], int(w[4])); s[2] = max(s[2], int(w[5])); s[3] = max(s[3], int(w[6]))
        elif w[0] == "P": a, b = cls(w[1]), cls(w[2]); t = "T1" if w[3] == main else w[3]; P[a, b][t] += int(w[4]); ex.setdefault((a, b), (w[1], w[2]))
        elif w[0] == "K": K.append(w[1:])
print("-- places/locks: times, longest wait main us, others us, longest held us")
for (c, k), s in sorted(S.items(), key=lambda q: -max(q[1][1:4])): print(f"  {c:28} kind {k} {s[0]:8} {s[1]:8} {s[2]:8} {s[3]:8}")
print("-- held -> wanted: threads")
for (a, b), t in sorted(P.items()): print(f"  {a} -> {b}: " + " ".join(f"{k}x{v}" for k, v in t.most_common(5)), "  e.g.", *ex[a, b])
G = collections.defaultdict(set); [G[a].add(b) for a, b in P if a != b]
def path(a, b, seen=()): 
    for x in G[a]:
        if x == b: return [a, b]
        if x not in seen:
            r = path(x, b, seen + (x,))
            if r: return [a] + r
print("-- circles:"); done = set()
for a in list(G):
    r = path(a, a)
    if r and frozenset(r) not in done: done.add(frozenset(r)); print("  ", " -> ".join(r), "|", "; ".join(",".join(P[x, y]) for x, y in zip(r, r[1:])))
print("-- semaphores with 2+ waiters, or taken and given by different threads:"); [print("  ", *k, cls(k[4]) if len(k) > 4 else "") for k in K if int(k[2]) > 1]
