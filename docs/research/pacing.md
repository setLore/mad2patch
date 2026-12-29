# pacing: when a picture is made, which moment it shows, how long a button press takes to be seen

Game here: Proton/DXVK, an older quad-core desktop PC, hidden 60 Hz screen, quiet machine (`--both`). "First sign" / "all" = from the press to the moment the graphics card has finished the first picture showing any / all of it. Windows cannot be run here: what is said about it comes from the model and Microsoft's texts.

## Changes, by what a player would notice

1. **change-queue.diff: the graphics card is never more than one finished picture behind (PROVEN).** Direct3D 9 lets the processor run up to 3 pictures ahead ("typically 3", Microsoft; DXVK here 2). When the card sets the pace (weak or integrated graphics, 4K), a press is seen only after all of them.
   Now no picture is begun before the card has finished the one before the last (an event query, asked every 0.3 ms). Real game, MartyRace, extra work for the card, same scene, cap 240:

   | card needs | queue | pictures/s before -> after | first sign of a press, ms | all of it, ms | model, first sign |
   |---|---|---|---|---|---|
   | 6.6 ms | 3, as on Windows | 151.8 -> 151.7 | 35.1 -> 22.1 | 49.7 -> 36.6 | 33.3 -> 21.3 (6 ms) |
   | 6.6 ms | 2, DXVK as shipped | 152.6 -> 151.8 | 28.5 -> 21.9 | 43.0 -> 36.5 | |
   | 12.5 ms | 3 | 80.0 -> 80.3 | 59.7 -> 34.3 | 73.7 -> 48.4 | |
   | 2.7 ms, no cap | 3 | 367.7 -> 368.7 | 19.4 -> 13.9 | 34.3 -> 28.9 | |

   Where the card is not the limit nothing is waited for. Waiting for the last picture instead would save up to one more card time (model) but costs pictures: 240.0 -> 209.4 (run g1) and 152.9 -> 123.0 a second (g61): no.
   **Cost (PROVEN, with and without by turns, a second each, within one run; ± = standard error, n = 10; tools/ab.sh):** nothing when the card is clearly the limit or the cap is reached. Without a cap and with the processor as the limit 1-3 % of the pictures, barely above scatter (IslandFever 658 -> 641 a second, +0.039 ± 0.023 ms each; Waterhole 440 -> 431, +0.032 ± 0.027).
   Without a cap and both just equally fast 5.8 ± 1.6 % (550 -> 520), and there each picture is done 1.3 ms sooner. Setting the mark after Present instead of before is no cheaper. A weak PC in the model (processor 8 ms, card 9 ms): 110.7 -> 110.3 pictures/s, first sign 43.9 -> 26.3 ms.
   Safe side: no query, a lost device or a card that never answers (20 times 0.1 s) = as shipped; released in release() before every reset, like the state blocks. PROVEN with the card busy at the reset (MAD2LOAD=60): real changes of size in the window and in real full screen, nine refused resets at the start in a window: 60 steps/s, no crash (work/reset2.out).
   A reset refused during a change of size in REAL full screen crashed (igGfx 0x129ae), also without these changes (work/control.out, c1): cured by change-again.diff (once more with rate 0; work/again.out: n0 crash, n1 fine, n2 normal change fine), merged by main 28 Dec 09:30 (t0560).
   With VSync=1 the model says 75 -> 57 ms at 60 Hz with a queue of 3; under DXVK there is no gain: 15.4 -> 16.9 ms until the card is done, one run each (v0, v2); when a picture reaches the screen cannot be seen here. So for VSync on Windows this is a GUESS.
2. **change-phase.diff: the ticks fall just after a picture instead of anywhere (PROVEN).** At caps like 240, 120, 30 the 60 steps a second always fall at the same place between two pictures; after loading and after every hitch over 83 ms that is a bad one, and it stays. Everything is then seen up to a whole picture later than necessary.
   wait() now moves the pictures there, at most 2.5 % of a picture's length at a time; the steps are not touched. A player notices: at 120 fps (cap or 120 Hz screens) presses are complete on the screen 1/100 s earlier.
3. **change-aim.diff (needs queue): the moment shown is the one the picture is seen at, not the one it was begun at (PROVEN).** A picture with a step in it is ready 1 ms later than one without; the DLL showed both as if that were not so. Not with VSync or when the card sets the pace: there pictures are seen as evenly as they are begun. Small: without it nothing is wrong, only a little less even.

   Both together, all changes off -> on, IslandFever, real game:

   | cap | evenness against the card, rms ms | first sign, ms | all of a press, ms | age of the state shown, ms |
   |---|---|---|---|---|
   | 240 | 0.72 -> 0.25 | 11.1 -> 11.1 | 27.7 -> 22.7 | 15.4 -> 14.6 |
   | 120 | 1.13 -> 0.33 | 11.5 -> 11.2 | 28.2 -> 18.5 | 16.9 -> 11.0 |
   | 60 | 0.28 -> 0.31 | 12.1 -> 12.1 | 12.1 -> 12.1 | as shipped, untouched |

   Phase alone, all of a press: 120 28.0 -> 17.4 ms (runs a120, b120); 30: state 10.4 -> 5.0 ms old (a30, b30). 240 in Waterhole 27.3 and 28.6 -> 21.8 (c240, w240; d240, there with the queue change on too, which had nothing to wait for). By luck 240 can be good without it (run a240). Model, 6 seeds, a hitch every 20 s: all of a press 26.8 -> 23.1 at 240, 26.0 -> 20.1 at 120; nothing changes without a cap; steps a second the same.
   Note: fps/even.py measures against an even row of pictures, not against the moment they are seen, and calls "aim" worse.
4. **change-rate.diff: real full screen (Windowed=0) takes the refresh rate nearest to the desktop's (SHOWN).** The game takes the first mode of the chosen size (igGfx 0x5fa80, loop at 0x5fc35) from a list sorted by width only (0x54140): that can be 24, 50 or 60 Hz on a 144 Hz screen. rate() chooses in setup() and in restart(), only among modes the screen has at that size.
   Tested with a made-up list outside the game (work/rate_test.c: 144 of 24/50/60/120/144, 75 of 56/60/75 for 800x600). The test screen has only 60 Hz, so nobody has seen it work. Take it if you accept that; it does nothing in the default window mode.
5. **change-ini.diff: words** (Windows line ends kept). Today's "smooth picture above 60 fps" is not true (it also smooths below 56), and VSync does not say what it costs. New: Fps "The game plays the same at any fps, more only looks smoother"; VSync "no torn picture, but you see what you press later"; Smooth "0 = looks like 60 fps, but you see what you press up to 1/100 s sooner"
   (model at 240 with phase: first sign the same, all of a press 23.1 -> 11.2 ms, state on average 6 ms newer).

## Checked, leave as it is
- **Speed of the game** (PROVEN, game and model): 60.00-60.04 steps a second at 30, 60, 120, 144, 240 and without a cap; model 10 min: 59.99-60.01 at every cap outside 56-67.
- **Near-60 rule** (model, tools/near60.py, 3 seeds, 10 min): 56-67 as shipped is steady, 0-1 changes of mode at every cap 54-70 on a quiet machine; on a restless one 15 in 10 min at 60, 95 at 59, 126 at 58, 38 at 68. Narrower (59-61.5) with today's average: far worse, up to 456 (restless) and 3273 (weak PC). Narrower with a slower average
  (58.8-61.7) is steady too, but costs 2 ms (first sign) and 16 ms (all) at 63-67. For pictures and delay: leave it. What it costs: at 63-67 fps the game runs at 63-67 steps a second, like the original there. "engine" came to the same (its report, no. 5) and offers `if (cap > 60 && cap < 68) cap = 60;` for who wants it closed: for pictures and delay that is fine too.
- **wait()** (PROVEN): pictures begin within 0.04-0.13 ms of their time, the next one begins 0.02-0.07 ms after wait() ends and reads the pad right there: the best place. Load in Waterhole: 19 / 29 / 47 % of one core at 60 / 144 / 240. Model with Windows' timers: late by 0.5 ms 6 % of the time spinning, 1 ms 10 %.
  Only if both the fine timer and timeBeginPeriod fail (15.6 ms): 147 pictures/s at 240, and at 60 the game 6 % fast (pictures under 8.33 ms count as 8.33, in the original too).
- **VSync=1 with a cap near the screen's rate** (model): the two do not fight. 60 on 59.94 Hz: VSync wins; on 60.05 Hz: the cap wins, one picture shown twice every ~20 s. A cap 1 below the rate is the fast way: 144 Hz with 143: 37 -> 15 ms, one picture shown twice a second.
- **Hitches** (PROVEN, 100 ms every 2 s, tools/hitch.py): the picture after one takes 4.5 instead of 4.17 ms at 240 (four steps = 3.6 ms), 16.65 at 60: no second hitch. Game time lost per hitch of 101.5 ms: 40 ms at 240 (34.8-54.9, n = 10; model 41.6). The original: 52 in the model, 39 measured by "engine" in the game.
  So nobody gains by stuttering. Leave MOST = 4 ("engine" measured MOST = 3: worse).

## Open
- **Windows itself.** Everything measured ran on DXVK. The queue of 3 was made there with one more back buffer; that Windows' own Direct3D 9 and its drivers behave like that is Microsoft's text plus the model. What asking the query costs with a Windows driver is not known (here: see 1).
- **rate** on a screen with several refresh rates: never seen working.
- **When a picture really reaches the screen** (light, not "the card is done") cannot be measured here, so all delays are without the screen's own part, and VSync numbers are the model's.
