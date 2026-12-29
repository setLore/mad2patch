# engine: what still differs from the original at 60 fps and the lockstep tests cannot see

Base: campaign/src of 28.12. 04:25. All measurements in Proton in the hidden test game; "original" = the same test build with MAD2TICK=0 (the game's own timing) and DXVK's limit of 60.
PROVEN = made it happen or measured, SHOWN = read in the code, GUESS = neither. Tools and raw notes: NOTES.md, tools/.

## Changed (two topics, change.diff = both + the test build's additions)

### 1. Mouse: the camera turned wrongly at every fps that is not a multiple of 60 (change-1-mouse.diff)
**Cause (SHOWN)**: igDisplay 0xa720 reads keyboard and mouse once per step; the mouse tells what it moved since it was last asked (numbers 6 and 7 of the list at +0x18c). ViewportRTLib 0x9a5b..0x9e30 turns the camera by 0.0010472 x pi per count of that step, and only if there
were more than 5 (else the camera follows the player as if nobody touched the mouse). The DLL's steps do not come evenly: with two to a picture the first got all of the movement, the second none; above 60 fps a step comes after 2 or 3 pictures and got the movement of 2 or 3.
**Before/after (PROVEN**: test mouse moving evenly, Waterhole, tools/turn.py**)**, turn of the camera in degrees a second:

| | 240 counts/s (4 a step) | 330 (5 or 6) | 400 (6 or 7) | 600 (10), running |
|---|---|---|---|---|
| **original at 60** | **0.0** | **33.7** | **75.5** | **113.1** |
| DLL before, 240 | 0.0 | 33.7 | 74.8 | 113.1 |
| DLL before, 144 | 1.7 | 31.9 | 59.6 | 113.0 |
| DLL before, 75 | 17.1 | 22.3 | 47.9 | 113.4 |
| DLL before, 45 | - | - | 74.2 | 101.3 |
| DLL before, 30 | 43.8 | 61.8 | 72.8 | 93.1 |
| **DLL after, 240 / 144 / 75 / 45 / 30** | 0.0 | 33.7-34.2 | 75.3-75.5 | 113.1-113.2 |

At 600 counts/s the turn also differed from step to step: by 16 % at 144, 30 % at 75, 67 % at 45, 113 % at 30; original 0, after 0-8 %. After the fix the run ends within 0.5 m of the original's place at every fps.
("Running", before, at 30-144: from the runs of work/last.sh, where the camera looked the same way when the run began.) A model of the rule (tools/mousemodel.py) gives the same picture and adds: wrong before at 100 and 165 too, right after at every fps from 20 to 1000.
**A runner notices** (only with the mouse; pad and keys: no change): whoever does not hold 240, 120 or 60: the camera jerked while turning, and a slow hand turned it up to 37 % less (75 fps); at 30 fps small movements turned it that do nothing in the original, and while running it turned 18 % less.
**Change**: mouse(), a hook on that function: each step gets the movement of its own 1/60 s in whole counts, the rest waits for the next step (at 240 at most a quarter of a step's movement). Near 60 fps (as shipped) the numbers go through untouched.
Older versions of mine, not to be used: shared among the steps of a picture only (left 75 and 144 as they were); fractions of counts (by the model up to 83 % too much at 330 counts/s, at 240 too; that speed was not run with it).

### 2. Loading: with the DLL at 240 every level was there 0.08 s sooner than in the original at 60 (change-2-loading.diff)
**Cause**: loading a level takes about 12 pictures, whatever they take. **Before (PROVEN)**, 8 levels, two rounds, nothing else running: original at 60 0.988 s per level, DLL at 240 0.905 s, DLL at 30 1.216 s. With 20-40 loads in a run (GUESS) that is 2-3 s for whoever plays at 240: small, but everybody could measure it.
**After (PROVEN**, final code, two rounds, work/loads2.log**)**: original at 60 1.042 s per level, DLL at 240 1.025, without cap 1.018: 0.02 s (under 2 %) left; two runs of the same setting differ by up to 0.08, but 6 of the 8 levels lean that way, so a rest of the difference is possible.
In the lockstep tests this limit must stay off (their clock stands still inside wait()): my first version made lockrun hang at 240 and mixed for that reason (work/lock.log), in real time it never did. The line `if (lock_on) most = 0;` is in the test build only.
**A runner notices** nothing; the loading picture runs at 60 as it always did. **Change**: finish() caps at 60 pictures a second while a level is asked for and not there yet (level()).
With my diff loading at 30 fps stays 0.23 s slower per level, as in the original at 30; main's form should lift that where the PC can (not measured by me; main's own loads.py run was waiting in the queue).

## Looked at, a difference, left as it is

3. **Stutters (PROVEN)**: a picture that takes 100 ms costs the original at 60 39 ms of game time (one step of 50 ms, then a few short pictures that count as 8.3 ms each), the DLL 36 (at 240) or 38 (at 30). 60 ms: -1 against 0. I first thought (by reading) that the DLL is 11-17 ms ahead each time and that MOST = 3 would make it equal;
   measured it is the other way round: with 3 it loses 46-51 ms, and 15 ms where the original loses nothing. **MOST = 4 is right.** Pictures above 50 ms in play on this PC: none in 127 s of running and jumping, 125 s with wandering fps and 86 s of three other levels.
4. **Minimized (PROVEN in Proton, in a window, 4 s; Windows not checked)**: the original's loop then runs ~250 times a second and each step counts at least 1/120 s: the game runs about twice as fast. With the DLL it goes on at 60 steps/s. Worth a word to the moderators once somebody has seen it on Windows: minimizing would be a fast-forward in the untouched game, not with the DLL.
5. **56-67 fps (PROVEN/SHOWN)**: one step per picture as in the original at that fps, so up to 67 steps/s at 67 fps: everything counted per step (golf ball stop, blinking) 11 % faster, as in the original at 67. Only somebody who writes Fps=61..67 into the ini gets that on purpose. If you want to close it: `if (cap > 60 && cap < 68) cap = 60;` after the settings. Not in the diff.
   Fps that cross the limits all the time (52..68, every 0.3 s, 2 minutes): 60.5 steps/s, game time 0.17 % slower than real time, longest step 19.4 ms. Input and sounds are read and started by the steps, which the change does not repeat or leave out (by reading, not measured). The step at the change forgets up to 1/60 s. Making that exact gave +0.17 % in other cases (tools/near60.py): not worth it. Narrower limits switch far more often (see pacing).
6. **Jungle Chess (SHOWN)**: the computer thinks up to 30 ms of real time in every step (animalChessRTLib 0x1ad0 -> 0x1590, limit at 0x438c). Two to four steps in a picture would then take 60-120 ms: ~8 pictures/s while it thinks, ~30 in the original. Not seen: three tries never got to a turn of the computer. How long it thinks on a PC of today (2 to 5 moves deep) is not known; probably too short to notice (GUESS).

## Checked and fine
- Steps against the clock (PROVEN): 7298 steps in 121.632 s at 240 = 60.0007 a second. No drift.
- Scenes that wait for sound (PROVEN): intro of Prepare2Launch 36.84/36.85 s (original, twice), 36.87 (240), 36.85 (30); penguins 32.10/32.08, 32.10, 32.06; Morts_Adventure 11.82/11.84, 11.82, 11.82. Differences = those between two runs of the original.
- Keyboard (PROVEN): W held and the mouse turning for 4 s: 31.43 m in the original at 60, 31.43 at 60, 31.59 at 240, ending within 0.2 m. Keys are read as "held or not" once a step.
- Script timers, waiting times, the title's demo after 30 s, hold and double-press times, rumble (SHOWN): count steps, not real time. `_lastInputTime`, "mouse delta", "frame ... load", "starving": used by no script of the 45 levels (all decompiled: scripts/*.txt).
- Pause layers (ScriptInfoLib 0x197c0): real time, but only to tell which came later.
- The game's clock (u32, 262144 a second, kept as a 32-bit float) starts anew after 4.55 h. The DLL sets the start of each step itself, so its steps stay 1/60 s there; the original makes one of 1/120. Coarseness after hours: 1 ms, the same in both. The DLL's own counters last for years.
- Random numbers (SHOWN): drawing uses only C's rand() (grass), never the generator of scripts, particles and actors: more pictures do not change the game's luck.
- Drawing (SHOWN/PROVEN): scrolling textures and water run on real time and change nothing in the logic; the lockstep runs with 1, 4 and wildly mixed pictures per step compare every script value, actor and the camera after each step.
- Mouse pointer in menus (SHOWN, igDisplay 0xad3c in 0xa720): the place on the screen, read once a step: no speed that could depend on fps. Videos (SHOWN): run on real time and are brought up to date right before each step, as at 60; not measured.
- Losing the focus does not pause the game: 0x40a020 in Mad2.exe belongs to three debug keys.

## Open
- Mouse fix not seen on Windows and not with a real mouse: the test feeds it at DirectInput's GetDeviceState, which is what the game asks there too. Russian/Polish/Czech not run: igDisplay is the same code there, the hook goes by the exported name and checks the bytes (else it stays out).
- Jungle Chess while the computer thinks (6): not seen.
- Not run, only read (nothing found that counts pictures or real time): two players, the debug menu, saving while something else happens, the credits, the message for an unplugged pad, the title's demo after 30 s.
- Minimized in real full screen (device lost) not looked at, only in a window.

## Tests of my source (src/)
- Final build (05:04, whole counts): lockrun, original against 30, 240 and mixed fps, 1500 steps: Waterhole, MartyRace, FixThePlane, RitesOfPassage: "same" in every step and picture; 10 mouse runs (work/last2.log).
- Build before (04:28, only the whole counts missing): lockrun the same in 6 levels (Waterhole, MartyRace, Morts_Adventure, IslandFever, DrMelman, Prepare2Launch; work/last.log), 10 mouse runs, 6 tours through 9 levels (work/loads2.log). No crash, no hang in any of them.
- New test options: feed.h (keyboard, mouse, changing cap, stutters), MAD2MIN=ms:length, MAD2SND in real time. The raw logs are deleted; work/last.sh and last2.sh make them again.
