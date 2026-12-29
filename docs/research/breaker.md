# breaker: what broke and what did not (2026-12-28, PC time 10:35)

PROVEN = made to happen or measured; SHOWN = read in the instructions, not forced; GUESS. Everything in Proton, nothing on Windows.
Builds: t0570/r0570 and test builds of my own from the same source (`src/`, options explained at the head of `src/brk.h`). With the pin of finding 1 (brk4, brk5): real full screen, odd set-ups, pictures between steps, everything at once, pause menu, and the lockstep runs with unplugging, 3 pads and keyboard. Without it (brk1 to brk3): the rest.

## Findings

### 1. The game crashes at its end, with every build that has word_of() (t0030 to t0570). Fixed, merged by main as t0580/r0580
- **Again:** r0570 in rtplugins, start a level, close the window. Traced once with the release build (`WINEDEBUG=+seh,+loaddll`, case exitrel in `c2b.txt`): PROVEN. No condition on the way, so at every normal end: SHOWN.
- **Seen:** "Unloaded module mad2patch.dll", then "Unhandled page fault on read access to 788D4B50" = our DLL + 0x4b50 = word_of(). `out/exit-proof.txt`, whole traces `logs/brk_exit*.log`.
- **Cause:** Mad2.exe 0x40370a unregisterAllPlugins unloads every plugin (FreeLibrary), 0x403725 then makes one more igStringRef -> igCore setString (0x42eb0), hooked by word_of(), whose code is gone.
- **For the player:** the game is over by then, nothing is lost. On Windows perhaps "has stopped working" or an error report at every quit (GUESS).
- **Not in the 20:53 release** (nothing hooked in igCore): unloaded too, no crash (exitold). No DLL: no crash (exitno).
- **Fix:** `change.diff` (also under its first name change-pin.diff): GetModuleHandleExA(PIN | FROM_ADDRESS) in DllMain, the DLL is never unloaded.
- **Proof:** the same run with it (exitpin): never unloaded, no page fault. That file is byte for byte r0580 (md5 f5f659e1).
- **Step by step against the original, with the pin:** "same" at 240 in 10 levels, at 30 in 3 (Waterhole, IslandFever, RoP_MusicalChairs), mixed in 2 (Waterhole, RoP_MusicalChairs).

### 2. GUESS, about 1 in a million: a process that stays behind
claim() waits for ever if the thread that holds the lock is killed at the end of the process in just those microseconds. Never seen; I would leave it.

## Limits of the game itself (the same without the DLL)
- Folder with letters outside the PC's code page (Cyrillic, Chinese; here an English system): no window, no log, with the DLL (2 runs) and without it (2 runs). `Spiele für Männer` works.
- Started from another working directory (shortcut without "Start in"): does not start, with (1 run) and without the DLL (1 run).
- Closed while the graphics device is lost: 5.8 s until the process is gone; 8.1 s with MAD2TICK=0 (our DLL, but stepping as shipped).
- The first two pictures after a level load are black (pictures, not steps; like the known water after a cut). Title after a level: original at 60 black at steps 28 and 29, ours at 240 black at the start of step 28 only, at 30 black at 28 and 30.

## Tried, did not break
- **Several players, step by step against the original ("same" in every step):** 4 pads RoP_MusicalChairs 30/240/mixed; 2 pads Minigame_HotDurian and VolcanoRave 30/mixed; first pad unplugged at random Waterhole 30/240/mixed; 3 pads coming and going RoP_MusicalChairs 30/mixed; keyboard and pad in turns Waterhole 30/240/mixed. The few pictures that differ all lie at the title after leaving the level: steps 28 to 30 (see above), 209/210 (two runs of the original differ there too), and at 30 step 148 or 155: even dark grey in the original, black in ours, probably the first picture of the next logo clip (GUESS; clips run on the real clock).
- **Several players in real time at 240:** 2 pads HotDurian, 4 pads MusicalChairs, unplugging and keyboard/pad in Waterhole: 60 steps/s, pictures right.
- **Pause menu at random with DEBUG_CHEATS_ENABLED=2**, Waterhole and IslandFever, 30/240: "same" (36 events). Whether the debug menu itself came up was not checked.
- **Device made anew at bad moments, in a window, DXVK** (120 resets: quick changes, while loading, video clip, screen effect, busy card, minimized and restored, device lost, video quality 2): no crash, 60 steps/s apart from loading and lost times, corner line stays.
- **The same with Wine's own Direct3D** (67 resets): the same.
- **Real full screen with Alt+Tab, DXVK with device loss** (57 resets; also while loading, in a clip, in the screen effect, busy card): the same.
- **Closing** in the intro clip, 0.15 and 0.9 s into the first load, right after it, before and after a change of resolution, in pause, minimized, while saving: process gone after 0.2 to 1.4 s, nothing stays behind.
- **Pictures between two steps** (every one compared with both neighbours, 1500 steps at 240): Prepare2Launch, Prepare2Launch_Plane, ConvoyChase, MartyRace, IslandFever, Morts_Adventure, RitesOfPassage, penguins, Wooing_Gloria. The worst ones looked at (`out/garbtop.png`, `out/garb2top.png`): quick camera turns and gestures, no garbage.
- **Slow PC:** all on one core: 60 steps/s, 146 to 241 pictures/s. One core and a busy program beside it: start takes 60 s, 28 to 94 pictures/s, still 60 steps/s. Random stutters of 0.2 to 5 s, also over a level change: no crash, right speed in between.
- **Everything at once** (`chaos.sh`, 4 x 90 s of random play, up to 4 pads, 17 level loads, 60 changes of resolution, 55 lost devices, 14 times minimized, 10 saves, 32 stutters): no crash, no hang.
- **Odd set-ups:** game folder read-only; mad2patch.ini as a folder (defaults used); ini of 1 MB (its Fps=120 was read; only the first 4000 bytes count); the DLL three times in rtplugins; in the wrong folder (game as shipped); in the right and a wrong one; path of 230 letters; no sound device: all fine.

## Only read, not run
- Game started twice: nothing shared between two games (no named objects); the mouse is held only by the window in front.
- The game's clock wraps after 4 h 33 min; no worse than the original at 60.

## Not tried
- Windows; Wine's Direct3D in real full screen; too little memory.
- The debug menu opened for certain (Change Level, Save Editor, fly camera).
- Credits, bonus and shop menus by hand; a save at the very moment of a level change; closing during a later level change (only during the first load).
- Costumes changed in the shop.
