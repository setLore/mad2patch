# reader: line-by-line review (2026-12-28, 09:30)

Reviewed: `swarm/cand/mad2patch.c` (md5 b52eb7f9), and from `campaign/src/mad2patch.c` what is newer: `edges()`/`box()`, `tick()` of 05:37, the second try in `restart()` of 09:22. Line numbers are those of main/src at 09:22.
PROVEN = run or measured, SHOWN = read in the machine code or in Microsoft's documentation, GUESS = neither.

**Result: nothing found that a player would notice.** Four small changes, all optional: `change.diff` (against main/src of 09:22; built without warnings as release and test, 45568 / 119808 bytes; NOT run in a game).

## Findings, by importance

1. **Lines 397/398, stop(): two lines in the wrong order** (SHOWN, harmless). While `main_thread` is still 0 (before the first tick; for ever if DllMain gave up on an unknown version after the sound hooks were in), a stop from inside silence() goes to main_stop(), and main_in() waits 50 ms for the very thread that is asking, once per channel. Ask for `alone_by` first:
   ```c
   if (GetCurrentThreadId() == alone_by) return stop_here(ch);
   if (GetCurrentThreadId() == main_thread || !main_thread) return main_stop(ch);
   ```
2. **Line 898, end of DllMain: draw() without tick() is worse than nothing** (SHOWN; only if VirtualProtect fails, so practically never). `ticks` then stays 0, `again` is always 1, and flush() never lets a hidden sprite be closed. The other way round (tick without draw) every step is as shipped. So:
   ```c
   if ((run_tick = hook(t, T, 6, (void *)tick))) run_draw = hook(d, D, 6, (void *)draw);
   ```
3. **Line 656, set_mark(): one refused query switches the shorter input delay off for the whole session** (GUESS that it ever happens: Microsoft names only NOTAVAILABLE and OUTOFMEMORY as answers, not "device lost"). `slow++` instead of `slow = 99` gives up after 21 refusals.
4. **Comments.** Line 75: level() is not 0 after a load but -1 until the next step (see "Refuted"). Lines 226/227: pushBlendMatrixPalette does not copy "at once", it only keeps the pointer; igSg 0x26b80 copies while the parts of the figure are drawn. The code is right (`mid` stays unchanged until the next draw()).
5. Trivial, leave it: `mouse_fix` and `nap_with` are variables in the release although only test code sets them.

## The newer pieces

**tick() of 05:37: right (PROVEN in a model).** `tick/cut.py` cuts the real text out of the source, `tick/sim.c` runs it with the game's clock arithmetic (igInsight 0x5eb0) and its lower limit of 1/120 s. Not a run of the game.
| 60000 pictures each | time, before | time, now | steps/s now |
|---|---|---|---|
| 60 even / jitter 3 ms | 1.0000 / 1.0000 | 1.0001 / 1.0001 | 60.00 / 60.04 |
| 60, 5 % stutters, limiter catches up | 1.0213 | 1.0001 | 59.87 |
| 56.5 and 67.5 (rule changes) | 0.9964 / 1.0001 | 1.0001 / 1.0002 | 59.29 / 60.09 |
| 60 with stutters after 9000 s; over the clock's wrap at 16384 s | 1.0047 | 1.0001 | 59.99 |
- **The x1.0182 in new.txt is the edge of a short window** (600 pictures of 1.2 ms = 0.72 s, one step = 2.3 %). The same pattern over 240 s: x1.0002. A second search with 300000 patterns, the 526 odd ones measured again over 30000 pictures: at most x1.0004.
- Real, but no gain: on purpose the NUMBER of steps can be 1.35 times what is due (15.0 8.5 9.0 10.5 43.7 ms: 80.7 steps/s, time x1.0001). The original makes 120 a second at 120 fps.
- `base` ahead of `t`: at most half a tick, never adding up. draw(): `a` is 1 near 60; after a change to the fast rule it is clamped at 0. wait(): only used in the fast rule, any sign is fine. Mouse: every count is handed out (1.0000 in all cases).
- `go < 0`, a load with the average frozen, `kept = 0`: time right. At 30 fps with one step in five put off x0.992 (both versions: more than 4 steps due, the rest is dropped).
- Price: at jitter of 3 ms the pictures are a little less even than before (1.55 against 1.11 ms rms), with stutters the same or better.

**restart(), second try with rate 0: right (SHOWN).** A second release (0x5dd40) finds only empty pointers. No danger of landing on a poor rate after Alt+Tab: getLastError (0x5f5fa) does not try at all while the device is lost, and rate() finds the best rate anew before every reset. In a window there is no second try. If both are refused, the crash at 0x129ae is still there.

**edges() + box(): right (PROVEN).** 49 million boxes, margins 1/1.1, 1, 0.5, 2, 1.1: 0 answers differ from the original's (`boxtest/`).

## Refuted (no need to look again)
- *level() stays set for ever after the first load (Mad2.exe 0x4033ad writes -1), so 60 fps for good*: PlacementRTLib 0x2222 makes it 0 in the next step; engine's log shows 240 pictures/s again after five loads.
- *The game's clock after hours*: unsigned in both, the wrap at 4.55 h is right, rounding does not add up (table).
- *menu() makes screen() call itself*: only setVideoSettings has the call at +0x28.
- *movaps on a crooked stack*: all functions of the release DLL that need it align the stack. *Sprite byte +0x51 is used by the game*: no access in ViewerCommonLib, SpriteRTLib, SpriteInfoLib.
- *Hooks point into a DLL that was unloaded*: Mad2.exe never unloads one. *A device ends without release()*: all three ways go through 0x5dd40.
- *The test build behaves differently*: compared after the preprocessor, only switches, counters and the lock clock. But in lockrun wait() is off, so wait(), set_mark(), follow() and `aim` are only tested by real-time runs.

## Checked and right, function by function
Compared with the game's machine code: all 26 hook places (whole instructions, `ret N`, no jump into them, no caller that needs a volatile register), hook, level, pass, cast_update, poses, mouse, tick, fades, palette, update, stop, stop_here, silence, asked, turn, play, playing, walk, sys_update, events_update, rate, setup, release, restart, finish, copy_screen, bones, edges, box, box_in, word_of, menu, mode, event, client, fit.
Read only (bounds, signs, failure paths, order): real, dot, root, find, copy, same, far, axes, between, eye, between_view, jumped, claim, unclaim, main_in, main_out, alone_in, alone_out, main_stop, sounds, clips, sym, letters, put_text, width, write_line, rectangles, record, overlay, corner, forget, unmark, picture, screen, watch, hold, screen_only, window, setting, settings, DllMain.
With Microsoft's pages: set_mark, follow (GetData, lost device), nap (timer from Windows 10 1803 on, 0 before), wait.

## Not checked
- Anything on Windows. No test game was started for this review.
- Against machine code: the offsets in remember() and draw(), the chain in speed()/step(), what +8 of a sprite's state means (flush), the inside of traverse's original. All as in the last release.
- Direct3D's method and state numbers, window styles, CURSORINFO/DEVMODE sizes: from memory of the headers, not looked up.
- Above 60 fps the first picture after a level is cleared away can come without a step before it, which the original never does. I found no code that makes this safe, only runs with level changes at 240 that did not crash.
- hooks.py was run on the international DLLs only, not on the Czech, Polish and Russian ones.
