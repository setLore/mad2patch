#!/usr/bin/env python3
"""brk.py FILE [ONLY...]: runs the cases of FILE one after the other in the place slot.py gave (never start it any other way). A line of FILE: name | LEVEL | seconds | pad | NAME=VALUE ; NAME=VALUE ... (SHOT="8 14" pictures, TICK=0 the game as shipped, SAVE=file, WATCH=1: ends when the game has ended)
Per case one line: steps a second (least..most while no level was loading), pictures, crash, hang, how the game ended. Everything also in out/FILE.txt; the pictures of all cases in out/FILE-N.png"""
import os, shutil, struct, subprocess, sys, time, glob
sys.dont_write_bytecode = True
H = "."; B = H + "/swarm/breaker"; E = os.environ; P = E["PREFIX"]; D = P + "/pfx/drive_c/users/steamuser/Documents/Activision/Madagascar 2/"; base = os.path.basename(sys.argv[1]).split(".")[0]
def run(line):
    n, level, secs, pad, more = [x.strip() for x in (line + "||||").split("|")[:5]]; env = dict(x.strip().split("=", 1) for x in more.split(" ; ") if "=" in x); name = "brk_" + n; b = f"{H}/logs/{name}.bin"; tick = env.pop("TICK", "1"); save = env.pop("SAVE", H + "/fps/test-save")
    for f in glob.glob(f"{H}/logs/{name}.*") + glob.glob(f"{H}/logs/{name}-*.png"): os.remove(f)
    for f in os.listdir(D): os.remove(D + f)
    if save != "none": shutil.copy(save, D + "save_game0")
    cfg = open(H + "/fps/test-Config.xml").read().replace('VideoQuality">1<', f'VideoQuality">{env.pop("Q", "1")}<')      # Q=0..2 video quality, RES=1920x1080 the size saved
    if "RES" in env: w, h = env.pop("RES").split("x"); cfg = cfg.replace(">1280<", f">{w}<").replace(">720<", f">{h}<")
    open(P + "/pfx/drive_c/users/steamuser/AppData/Local/Activision/Madagascar 2/Config.xml", "w").write(cfg)
    if pad.startswith("@"): pad = open(pad[1:]).read().strip()
    e = dict(E, HUD="0", DXVK="d3d9.maxFrameRate = 0; d3d9.presentInterval = -1"); e.pop("LEVEL", None)
    if level: e["LEVEL"] = level
    if env.pop("WATCH", ""): env["EXTRA"] = f"python3 {B}/endwatch.py {b}"
    wrap = env.pop("WRAP", "").split(); bg = env.pop("BG", ""); odd = env.pop("DIR", ""); setup = env.pop("SETUP", "")      # WRAP="taskset -c 3 nice -n 15" around everything; BG=a command beside it; DIR=name (SETUP=commands in it): a copy of the game of its own in games/
    if odd:
        G = f"{B}/games/{odd}"; subprocess.run(["rm", "-rf", G]); os.makedirs(os.path.dirname(G), exist_ok=True); subprocess.run(["cp", "-a", "--reflink=auto", E["GAME"], G], check=True); import re
        x = open(G + "/alchemy.xml").read(); open(G + "/alchemy.xml", "w").write(re.sub(r'startLevel *= *"[^"]*"', f'startLevel ="{level}"', x)); subprocess.run(setup or "true", shell=True, cwd=G); e.pop("LEVEL", None); env["GAME"] = G; env["RT"] = "1"
    side = subprocess.Popen(bg, shell=True, start_new_session=True) if bg else None
    e.update(env); t0 = time.time(); r = subprocess.run(wrap + ["timeout", str(int(secs) + 25), sys.executable, (B + "/rt.py" if env.pop("RT", "") else H + "/fps/run_test.py"), name, "0", secs, tick, pad or "0:0:0:0"], env=e, capture_output=True, text=True); subprocess.run(["rm", "-rf", f"{H}/test-lv/{name}"])
    if side:
        try: os.killpg(side.pid, 9)
        except OSError: pass
    if odd: subprocess.run(f"chmod -R u+w '{G}'; rm -rf '{G}'", shell=True)
    if r.returncode and r.stderr: print(r.stderr[-300:])
    o = f"{n:14} {level[:18]:18} {time.time() - t0:3.0f}s"
    try:
        d = open(b + ".sec", "rb").read(); R = [struct.unpack_from("<18i", d, i) for i in range(0, len(d) - 71, 72)]; bk = open(b + ".brk", errors="replace").read().split("\n") if os.path.exists(b + ".brk") else []
        A = [int(x.split()[0]) for x in bk if "asked for" in x]; L = [int(x.split()[0]) for x in bk if "level loaded" in x]; load = lambda ms: any(a - 1500 < ms < next((l for l in L if l > a), 1 << 30) + 2500 for a in A)
        S = [(x[1] * 1000 / (x[0] - y[0]), x[2] * 1000 / (x[0] - y[0]), x[0]) for y, x in zip(R, R[1:]) if x[0] - y[0] < 3000 and x[0] > 9000 and not load(x[0])]
        if S: st = sorted(x[0] for x in S); pi = sorted(x[1] for x in S); o += f" | {len(S)} s, steps/s {st[0]:.0f}..{st[len(st) // 2]:.1f}..{st[-1]:.0f} ({sum(1 for x in st if x < 57)} s < 57, {sum(1 for x in st if x > 63)} s > 63), pictures/s {pi[0]:.0f}..{pi[len(pi) // 2]:.0f}..{pi[-1]:.0f}"
        o += f" | log ends {R[-1][0] / 1000:.1f} s" if R else " | NO LOG"
        ev = [x for x in bk if x and "stutter" not in x and "level" not in x and "screen effect" not in x]; o += f" | {len(ev)} events" + (f", {sum(' reset ' in x and 'refused' not in x for x in bk)} resets ok-ish" if any("reset" in x for x in bk) else "") + (f", {sum('stutter' in x for x in bk)} stutters" if any("stutter" in x for x in bk) else "") + (f", effect {sum('screen effect' in x for x in bk)}x" if any("screen effect" in x for x in bk) else "") + f", {len(L)} loads"
    except (OSError, ValueError, IndexError) as x: o += f" | {x!r}"
    if "CRASHED" in r.stdout: o += " | CRASH " + " ".join(r.stdout.split("CRASHED:")[1].split("\n")[0:5])[:260]
    if os.path.exists(b + ".hang"): o += " | HANG " + open(b + ".hang", errors="replace").read()[:150].replace("\n", " ")
    if os.path.exists(b + ".end"): o += " | " + open(b + ".end").read().strip()
    print(o, flush=True); open(f"{B}/out/{base}.txt", "a").write(time.strftime("%H:%M ") + o + "\n")
    return sorted(glob.glob(f"{H}/logs/{name}*.png"), key=lambda f: (len(f), f))
if __name__ == "__main__":
    pics = []
    for l in open(sys.argv[1]):
        if l.strip() and l[0] != "#" and (len(sys.argv) < 3 or l.split("|")[0].strip() in sys.argv[2:]): pics += run(l)
    if pics:
        try:
            from PIL import Image, ImageDraw
            W = 426; k = 0
            for i in range(0, len(pics), 12):
                T = pics[i:i + 12]; S = Image.new("RGB", (W * 3, 252 * ((len(T) + 2) // 3)))
                for j, f in enumerate(T):
                    im = Image.open(f).convert("RGB"); im.thumbnail((W, 240)); S.paste(im, (j % 3 * W, j // 3 * 252 + 12)); ImageDraw.Draw(S).text((j % 3 * W + 2, j // 3 * 252), os.path.basename(f)[4:-4], fill=(255, 255, 0))
                k += 1; S.save(f"{B}/out/{base}-{k}.png"); print(f"{B}/out/{base}-{k}.png", len(T))
        except Exception as x: print("no sheet:", repr(x))
