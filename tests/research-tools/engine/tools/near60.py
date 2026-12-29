#!/usr/bin/env python3
"""near60.py: the DLL's pace rule (tick() in mad2patch.c, copied by hand) against the original (one step per picture, 1/120..1/20 s) on made-up picture times. No game.
Prints game time per real time of both, how often the rule changed, longest and shortest step, steps of the same picture."""
import random, sys
TICK = 1 / 60
def dll(times, MOST=4, keep=0, carry=0):
    """times: moments of the calls. Returns list of (time, [steps])"""
    last = times[0]; avg = 1 / 60; fast = 0; base = last - TICK; core = last; out = []; sw = 0; gt = 0
    for t in times[1:]:
        f = t - last; last = t
        if 0 < f < .25: avg += (min(f, .035) - avg) * .05
        fit = avg < (.0158 if fast else .0148) or avg > (.0172 if fast else .0178)
        if fast != fit:
            if carry and not fit: core = base      # the step after the change also gets the time that was not played yet
            fast = fit; base = t - TICK; sw += 1
        due = t - base; n = int(due / TICK + (0 if fast else .5) + 1e-9)
        if due > .25 or (not fast and n < 2):
            base = t; out.append((t, [min(max(t - core, 1 / 120), .05)])); core = t; continue
        if n < 1: out.append((t, [])); continue
        if n > MOST:
            if keep: base += (n - MOST) * TICK; n = MOST; base = base + n * TICK if fast else t
            else: n = MOST; base = t
        else: base = base + n * TICK if fast else t
        out.append((t, [TICK] * n)); core = t
    return out, sw
def orig(times): return [(b, [min(max(b - a, 1 / 120), .05)]) for a, b in zip(times, times[1:])], 0
def show(name, times, **k):
    real = times[-1] - times[0]
    for who, (o, sw) in (("original", orig(times)), ("DLL", dll(times)), ("DLL most=3 keep", dll(times, 3, 1)), ("DLL 3 keep+carry", dll(times, 3, 1, 1))):
        st = [s for _, x in o for s in x]; n2 = sum(len(x) > 1 for _, x in o)
        print(f"{name:34} {who:18} game time {sum(st) / real:7.4f}  lost {1000 * (real - sum(st)):8.1f} ms of {real:.0f} s  steps/s {len(st) / real:6.2f}  changes {sw:4}  step {1000 * min(st):.2f}..{1000 * max(st):.2f} ms  pictures with 2+ steps {n2}")
        name = ""
def run(per, secs, seed=1):
    r = random.Random(seed); t = 0; T = [0]
    while t < secs: t += max(.0005, per(t, r)); T.append(t)
    return T
if __name__ == "__main__":
    import math
    for fps in (55, 56, 57, 58, 60, 63, 66, 68): show(f"even {fps}", run(lambda t, r: 1 / fps, 120))
    show("60, +-2 ms jitter", run(lambda t, r: 1 / 60 + r.uniform(-.002, .002), 120))
    show("wanders 52..64 in 4 s", run(lambda t, r: 1 / (58 + 6 * math.sin(t * 2 * math.pi / 4)), 120))
    show("wanders 58..75 in 2 s", run(lambda t, r: 1 / (66.5 + 8.5 * math.sin(t * math.pi)), 120))
    show("wanders 40..80 in 6 s, jitter", run(lambda t, r: 1 / (60 + 20 * math.sin(t * math.pi / 3)) * r.uniform(.8, 1.2), 120))
    show("240, stutter 100 ms each s", run(lambda t, r: .1 if r.random() < 1 / 240 else 1 / 240, 120))
    show("60, stutter 100 ms each s", run(lambda t, r: .1 if r.random() < 1 / 60 else 1 / 60, 120))
    show("240, stutter 60 ms each s", run(lambda t, r: .06 if r.random() < 1 / 240 else 1 / 240, 120))
    show("30, stutter 100 ms each s", run(lambda t, r: .1 if r.random() < 1 / 30 else 1 / 30, 120))
    show("even 22", run(lambda t, r: 1 / 22, 120)); show("even 20", run(lambda t, r: 1 / 20, 120)); show("even 17", run(lambda t, r: 1 / 17, 120)); show("45 +-3 ms", run(lambda t, r: 1 / 45 + r.uniform(-.003, .003), 120))
