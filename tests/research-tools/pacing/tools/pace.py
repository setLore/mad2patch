#!/usr/bin/env python3
"""pace.py NAME ... [FROM=s TO=s LAST=s]: from NAME.bin.pace (test build, MAD2PACE=1): how even the shown time is against the moment the card has finished, how far the card is behind, how old the picture is, and the delay from a button press to the pictures
that show any and all of it (the step that reads the pad is the one of the picture begun after the press)."""
import os, sys, numpy as np
H = "."; D = np.dtype([("begin", "<f8"), ("ticked", "<f8"), ("drawn", "<f8"), ("given", "<f8"), ("back", "<f8"), ("next", "<f8"), ("card", "<i8"), ("a", "<f4"), ("ticks", "<u4"), ("fast", "<i4"), ("n", "<i4")]); TICK = 1 / 60
o = dict(x.split("=") for x in sys.argv[1:] if "=" in x)
def load(n):
    b = open(f"{H}/logs/{n}.bin.pace", "rb").read(); r = np.frombuffer(b[:len(b) // D.itemsize * D.itemsize], D); hz = r["card"][0] if r["n"][0] == -1 else 0; r = r[r["n"] >= 0]
    return r[np.argsort(r["n"], kind="stable")], hz
def card_time(r, hz):      # the card's clock as ours: it cannot be done before the commands were given; the lowest line under (card - drawn) is zero delay
    c = r["card"].astype(float) / (hz or 1e9); ok = r["card"] != 0; off = c - r["drawn"]; t = r["drawn"]; w = np.linspace(t[0], t[-1] + 1e-9, 13); lo = [(t[(t >= x) & (t < y) & ok][np.argmin(off[(t >= x) & (t < y) & ok])], off[(t >= x) & (t < y) & ok].min()) for x, y in zip(w, w[1:]) if ((t >= x) & (t < y) & ok).sum() > 5]
    x, y = np.array(lo).T; best = min(((np.sum(y - (y[i] + (y[j] - y[i]) / (x[j] - x[i]) * (x - x[i]))), i, j) for i in range(len(x)) for j in range(i + 1, len(x)) if np.all(y >= y[i] + (y[j] - y[i]) / (x[j] - x[i]) * (x - x[i]) - 2e-6)), default=(0, 0, len(x) - 1)); _, i, j = best
    d = c - (y[i] + (y[j] - y[i]) / (x[j] - x[i]) * (t - x[i])); d[~ok] = np.nan; return d
def measure(r, done, name):
    k = r["ticks"].astype(np.int64); a = r["a"].astype(float); b = r["begin"]; tick_pic = np.flatnonzero(np.diff(np.r_[k[0] - 1, k]) > 0); read = dict(); first = {}
    n0, n1 = k[0], k[-1]; step_at = np.full(n1 - n0 + 2, np.nan)
    for i in tick_pic: step_at[(k[i - 1] if i else k[i] - 1) - n0 + 1:k[i] - n0 + 1] = b[i]
    game = (k - 1 + a) * TICK if r["fast"].mean() > .5 else None
    x = np.arange(b[5], b[-12], .00097); st = np.sort(step_at[~np.isnan(step_at)]); K = np.searchsorted(st, x)      # index of the step that reads the press
    K = K + n0; any_at = np.full(n1 - n0 + 3, np.inf); all_at = np.full(n1 - n0 + 3, np.inf); vis = np.where(a > .05, k, k - 1) - n0; ful = np.where(a > .95, k, k - 1) - n0
    for at, v in ((any_at, vis), (all_at, ful)):
        m = np.maximum.accumulate(v); up = np.flatnonzero(np.diff(np.r_[-1, m]) > 0)
        for i in up: at[(m[i - 1] if i else -1) + 1:m[i] + 1] = done[i]
    d1 = (any_at[K - n0] - x) * 1e3; d2 = (all_at[K - n0] - x) * 1e3; g = np.isfinite(d1) & np.isfinite(d2); d1, d2 = d1[g], d2[g]; dt = np.diff(done) * 1e3
    if game is None: L = np.diff(b, prepend=b[0]); un = np.zeros(1)      # as shipped: a step as long as the picture
    s = np.diff(game) * 1e3 if game is not None else np.diff(b) * 1e3; un = s - dt; un = un[np.abs(un) < 100]
    if game is not None:      # the same pictures if the part of the way were taken elsewhere: from the time after the ticks, and with the usual time for drawing (the average of the last ones) added
        e = {"begin": 0 * b, "after ticks": r["ticked"] - b}; q = ""
        for m, x in e.items(): u = np.diff(game + x) * 1e3 - dt; v = np.diff(game + x) * 1e3 - np.diff(b) * 1e3; u = u[np.abs(u) < 100]; q += f" {m}: against the card {np.sqrt(np.mean(u ** 2)):.2f}, against an even row {np.sqrt(np.mean(v[np.abs(v) < 100] ** 2)):.2f};"
        print(f"{'':20} evenness, rms ms, if a is taken at the{q} ticks take {np.mean((r['ticked'] - b)[tick_pic]) * 1e3:.2f} ms, drawing {np.mean(r['drawn'] - r['ticked']) * 1e3:.2f}, begin to begin {np.diff(b).std() * 1e3:.3f} ms around {np.diff(b).mean() * 1e3:.3f}")
    behind = np.array([np.sum(done[max(0, i - 6):i] > b[i]) for i in range(6, len(b))])
    age = np.nan
    if game is not None: age = np.mean((done - (b[tick_pic][np.searchsorted(tick_pic, np.arange(len(b)), "right") - 1] - (1 - a) * TICK))) * 1e3
    print(f"{name:20} {1 / np.mean(np.diff(b)):6.1f} pict/s {(k[-1] - k[0]) / (b[-1] - b[0]):6.2f} steps/s fast {r['fast'].mean():.2f} a {a.mean():.3f} | uneven rms {np.sqrt(np.mean(un ** 2)):5.2f} 99% {np.percentile(np.abs(un), 99):5.2f} | begin>given {np.median(r['given'] - b) * 1e3:5.2f} given>card {np.median(done - r['given']) * 1e3:6.2f} show {np.median(r['back'] - r['given']) * 1e3:5.2f} next>begin {np.median(b[1:] - r['next'][:-1]) * 1e3:5.3f} | begin>card done {np.mean(done - b) * 1e3:6.2f} (95% {np.percentile(done - b, 95) * 1e3:6.2f}) unfinished at begin {behind.mean():4.2f} | press>any {d1.mean():5.1f} (95% {np.percentile(d1, 95):5.1f}) all {d2.mean():5.1f} (95% {np.percentile(d2, 95):5.1f}) shown state's age {age:5.1f} ms")
if __name__ == "__main__":
    for n in [x for x in sys.argv[1:] if "=" not in x]:
        r, hz = load(n); done = card_time(r, hz); t = r["begin"] - r["begin"][0]; m = (t >= max(float(o.get("FROM", 3)), t[-1] - float(o.get("LAST", 12)))) & (t < float(o.get("TO", 1e9))) & ~np.isnan(done)
        if m.sum() < 100: print(n, "short", len(r), hz); continue
        measure(r[m], done[m], n)
