#!/usr/bin/env python3
"""locksteps.py A B [MAX=12]: compares two runs of the test build with MAD2LOCK (logs/A.bin.lock ...) step by step: every script value, reference, state of actors and sprites, place of the actors (all of them in a hash, every step). Says from which step on they
differ and in what. Both must have had the same pad, seed and level"""
import bisect, collections, os, struct, sys; import numpy as np
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); KIND = "value ref actor sprite".split()
def load(n):
    w = np.fromfile(f"{H}/logs/{n}.bin.lock", "<u4"); i = 0; S = []; T = {}; O = None
    while i < len(w):
        t = int(w[i]) >> 24; k = int(w[i]) & 0xffffff
        if t == 0x53: O = Objects(); S.append((int(w[i + 1]), int(w[i + 2]), int(w[i + 3]))); i += 8
        elif t == 0x4f:
            if i + 15 > len(w): break
            O.add(KIND[k], w[i + 3:i + 15].tobytes().split(b"\0")[0].decode("latin1"), int(w[i + 2])); i += 15
        elif t == 0x54:
            if i + 6 + 2 * k > len(w): break
            T[int(w[i + 1])] = (int(w[i + 2]), int(w[i + 3]), int(w[i + 4]), w[i + 6:i + 6 + 2 * k].reshape(-1, 2), O, int(w[i + 5])); i += 6 + 2 * k
        else: raise SystemExit(f"{n}: broken record at {i}: {w[i]:08x}")
    return S, T
class Objects:
    """what a scan found; key = kind, name, which one of that name (in the order of the addresses, which are others in every run)"""
    def __init__(s): s.l = []; s.keys = None
    def add(s, *x): s.l.append(x)
    def done(s):
        if s.keys is None:
            n = collections.Counter(); s.keys = [None] * len(s.l); s.at = sorted((a, i) for i, (k, nm, a) in enumerate(s.l) if nm and nm.isascii() and nm.isprintable())
            for a, i in s.at: k = s.l[i][:2]; s.keys[i] = (*k, n[k]); n[k] += 1
            s.addr = [a for a, i in s.at]
        return s
    def where(s, v):      # an address, as the nearest object before it and the distance
        i = bisect.bisect_right(s.addr, v) - 1
        return v if v < 0x10000 else s.keys[s.at[i][1]] if i >= 0 and s.addr[i] == v else "something else"
    def value(s, k, v):
        key = s.keys[k & 0xffffff]; return key and ((key, k >> 24), s.where(v) if key[0] == "ref" else v)
def text(kind, v):
    if kind == "ref": return "nothing" if v == 0 else hex(v) if isinstance(v, int) else v if isinstance(v, str) else v[1] + (f"[{v[2]}]" if v[2] else "")
    f = struct.unpack("<f", struct.pack("<I", v))[0]; return str(round(f, 5)) if 1e-6 < abs(f) < 1e9 else str(v if v < 1 << 31 else v - (1 << 32))
def compare(a, b, most=12, out=print):
    (sa, ta), (sb, tb) = load(a), load(b); compare.uneven = False; rnd0 = None; out(f"{a}: {len(ta)} steps, scans {sa}; {b}: {len(tb)} steps, scans {[x[:2] for x in sb]}")
    ca, cb = {}, {}; bad = place = rnd = O = None; shown = 0; diff = set(); ever = {}; since = {}; lasted = collections.Counter(); apart = views = 0; view = None; first = {}; clones = set()
    def parts(T):      # the steps of each level (= of each scan), one after the other
        o = []; was = None
        for t in sorted(T):
            if T[t][4] is None: continue
            if T[t][4] is not was: was = T[t][4]; o.append([])
            o[-1].append(t)
        return o
    Pa, Pb = parts(ta), parts(tb); pairs = [(x, y, i) for i, (p, q) in enumerate(zip(Pa, Pb)) for x, y in zip(p, q)]; n = len(pairs); names = [(len(p), len(q)) for p, q in zip(Pa, Pb)]
    if len(Pa) > 1 or len(Pb) > 1: out(f"levels: {len(Pa)}, {len(Pb)}, steps in each {names}")
    for t, t2, level in pairs:
        A, B = ta[t], tb[t2]; Oa, Ob = A[4], B[4]
        if level and len(Pa[level - 1]) != len(Pb[level - 1]) and t == Pa[level][0]: out(f"step {t}: the level before lasted {names[level - 1]} steps"); compare.uneven = True
        if Oa is O and level and rnd0 is not None and rnd is None and A[1] - B[1] != rnd0: rnd = t; out(f"step {t}: not as many random numbers used in this level")
        if Oa is not O: rnd0 = A[1] - B[1] if level else 0
        if Oa is not O:
            O = Oa; ca, cb = {}, {}; diff = set(); x, y = set(Oa.done().keys), set(Ob.done().keys); cx, cy = (collections.Counter(k[:2] for k in z if k) for z in (x, y)); odd = {k for k in cx.keys() | cy.keys() if cx[k] != cy[k]}      # leftovers of the level before: which is which cannot be told
            if x != y and not level: out(f"step {t}: not the same objects: only in {a} {sorted(k for k in x - y if k)[:4]}, only in {b} {sorted(k for k in y - x if k)[:4]}")
        if rnd is None and not level and A[1] != B[1]: rnd = t; out(f"step {t}: not as many random numbers used: {A[1]}, {B[1]}")
        if place is None and A[0] != B[0]: place = t; out(f"step {t}: an actor is somewhere else")
        apart += A[0] != B[0]
        if A[5] != B[5]: views += 1; view = view or t
        ks = set()
        for c, X in ((ca, A), (cb, B)):
            for k, v in X[3]:
                r = X[4].done().value(int(k), int(v))
                if r: c[r[0]] = r[1]; ks.add(r[0])
        done = set()
        for k in sorted(ks):
            kind, nm, i = k[0]
            if k[0][:2] in odd: continue
            many = cx[k[0][:2]]
            if many > 1:      # several of that name: which is which cannot be told (their order in memory differs), so all together
                k = ((kind, nm, 0), k[1]); clones.add(k)
                if k in done: continue
                done.add(k); K = [((kind, nm, j), k[1]) for j in range(many)]; va, vb = sorted((str(ca.get(x)) for x in K)), sorted((str(cb.get(x)) for x in K)); wrong = va != vb and 'None' not in va + vb and not (kind == 'ref' and ('something else' in va or 'something else' in vb))
                if wrong: va, vb = next((x, y) for x, y in zip(va, vb) if x != y)
            else: va, vb = ca.get(k), cb.get(k); wrong = k in ca and k in cb and va != vb and not (kind == 'ref' and 'something else' in (va, vb))      # made while running, or its place in use again
            if wrong:
                if k not in diff:
                    diff.add(k); since[k] = t; first.setdefault(k, t); bad = bad or t; ever[k] = ever.get(k, 0) + 1
                    if shown < most and ever[k] == 1: shown += 1; out(f"step {t}: {kind} {nm!r}{['', ' x', ' y', ' z'][k[1]]}{f' (one of {many})' if many > 1 else ''} = {va if many > 1 else text(kind, va)}  |  {vb if many > 1 else text(kind, vb)}")
            elif k in diff: diff.discard(k); lasted[k] += t - since[k]
    out(f"=> {n} steps compared: " + ("ALL THE SAME" if not bad and not place and not rnd and not view else f"first difference at step {min(x for x in (bad, place, rnd, view) if x)}; {len(ever)} things ever differed, {len(diff)} at the end {[f'{k[0][1]}{'.xyz'[k[1]] if k[1] else ''} since {since[k]}' for k in sorted(diff, key=lambda k: since[k])[:6]]}; for how long: {[(k[0][1], v) for k, v in lasted.most_common(6)]}; actors elsewhere in {apart} steps, camera in {views} from {view}")); compare.clones = clones; compare.ever, compare.apart, compare.views, compare.first = ever, apart, (views, view), {k: v for k, v in first.items()}; return bad, place, rnd, n
if __name__ == "__main__": compare(sys.argv[1], sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 12)
