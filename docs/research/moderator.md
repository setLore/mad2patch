# moderator: can anybody win something with the DLL, or lose something?

State looked at: campaign/src of 28.12. 09:30 (with the "honest base" of t0550). "Original" = the same test build with MAD2TICK=0 (the game's own timing) and DXVK's limit of 60, in Proton.
PROVEN = measured or made to happen, SHOWN = read in the code, GUESS = neither. Tools: `tools/`, raw notes: NOTES.md. Real speed = what the player runs in a real second: 8.83 m in the original at a steady 60.

**Short answer: with the current build I found no setting, frame rate, limiter or stutter that makes the game faster than the original at 60, and none that makes it slower down to 15 fps.** A tiny unevenness after an hour is cured too (2). What is left is advice on proof (4).

## Findings, by size

### 1. Stutters on purpose near 60 fps made the game up to 20 % faster. CLOSED by main (t0550), checked. PROVEN
Limit 60, every second picture ~26 ms late / five such stutters a second / none; game time per real time and way run per real second (work/batch1.txt and batch2.txt, tools/speed.py):

| | every 2nd picture late | 5 stutters a second | steady |
|---|---|---|---|
| original at 60 | x1.075, 9.59 m | x1.014, 9.00 m | x1.000, 8.83 m |
| DLL before (t0540) | **x1.206, 10.72 m** | **x1.038, 9.18 m** | - |
| DLL now (t0550) | x1.000, 8.83 m | x1.000, 8.83 m | x1.000, 8.83 m (cap 60 and VSync, one step per picture) |

Cause: near 60 fps a picture of 25-33 ms counted as two whole steps, and the short one after it as at least 1/120 s. Now `base` is the moment the game has been played up to, always.
Read as an opponent: handed-out time can be ahead of the clock by 8.3 ms at most, once, not again and again; the only way round it is a loop of the game that draws nothing (loading, being put back after a fall), as in the original. No step is lost up to ~75 ms per picture (near 60 fps; 83 otherwise).
**Left over (reader's question)**: made-up patterns near 60 give up to 81 shorter steps a second at the right speed. The only thing that goes by the length of a step and is worth something is the landing boost: 15.6 % of the landings (35 of 225) instead of 12-13 %. One boost = 0.165 s, so that is 0.005 s per landing, for whoever can feed the game a pattern like 17-10-9-9-42 ms. **Leave it.** No script waits for a number of steps (all 1197 looked through, tools/counters.py), so 61-67 fps shortens nothing either.

### 2. The DLL's steps were a hair uneven, more so after an hour of playing. CLOSED (change-owed.diff, merged by main 10:04)
The game's clock is a 32-bit float: 0.5 ms coarse after 68 minutes in the same session, 1 ms after 2.3 hours. In the original the end of one step is the start of the next, so the errors cancel out. The DLL measures every step by itself, so they add up.
PROVEN with the game's clock put 5000 s ahead (tools/repeat.py, over.py; original at 60 / DLL 240 / DLL 240 with the change): game time of 40 steps in a row scatters by 0.23 / **0.89** / 0.28 ms.
Its size: 0.9 ms are ~1.1 cm of fall, the boost window (3) is 3-5 cm wide. Calculated: a jump timed perfectly into its middle gets the boost 80-97 % of the time instead of ~100, after 2.3 h 50-75 % (GUESS). **In the game I could not see it**: 10 of 39 / 15 of 38 / 12 of 38 boosts, height 15 steps after the top scatters by 4.6 / 4.9 / 4.8 cm.
So at worst a runner with perfect timing would have lost a little after hours in one session.
The same thing in the long run (PROVEN, 83-109 s each, quiet machine): game time against real time, original at 60 +0.0000 %, DLL at 240 with a fresh clock **+0.0079 %** (0.28 s an hour too fast: every step also contains the 1.2 us between the DLL's look at the clock and the game's own), with the old clock **-0.0116 %** (0.4 s an hour too slow), with the change -0.0000 %. Steps a second: 60.000 in all of them.
Remedy for both: two lines in tick(): what a step was too short or too long goes into the next one. Main's version read: the same as mine. Lockstep test (work/lock.log): Waterhole, IslandFever, Prepare2Launch_Plane, MartyRace, VolcanoRave at 240, 30 and mixed fps: the same as the original in every one of 1259-1424 steps. In real time I ran it at 240 only; 30 and no limit use the same lines.

### 3. The landing boost is a skill, not luck, and the same skill in both. PROVEN, nothing to change
It comes if the step that touches the ground would have ended a few cm below it: 0.7-3.6 cm over 838 landings in Waterhole and 142 on the plane (tools/phase.py), 0.2-5.0 cm on one level spot (tools/over.py). That is 12-13 % of all landings at 60 steps a second, but the same jump on level ground gives the same result every time (glide in MartyRace 276 of 288, Wooing_Gloria 0 of 247).
So whoever learns the gap between the two presses gets it far more often than one time in eight. Same presses, level spot, original at 60 against DLL at 240 (tools/over.py): last step ends 21.4/21.4, 17.2/17.2, 11.0/11.1, 23.5/23.5, 11.8/11.8 cm too deep, and the gap of 19 steps boosts 2 of 2 in both; all gaps together 7 of 42 against 8 of 43.
One boost = +1.5 m in 0.4 s = **0.165 s** (measured at full speed: 24 landings with, 95 without).
Does low fps help the hand (presses are then rounded to pictures)? No: a hand that misses by about 12 ms, aiming at a good gap (24 steps): 104 of 223 = 47 % with the pad read in every step, 46 of 226 = 20 % with every third one, as at 20 fps; at a bad gap (27-28) 9 against 14 % (PROVEN, on the test clock).
mad2patch.ini calls the boost "random"; "depends on the exact moment of the two presses" would be true.

### 4. What a video proves
The line shows pictures per second and the Boost setting, and always the ones in effect (nonsense like Boost=7 counts as on in both places, SHOWN). It does not show Smooth, VSync, Windowed (no effect on time, so not needed) nor the version. Like any text in a video it can be faked, and a changed DLL can write what it likes; no change to the DLL cures that. What helps, smallest first:
- publish the file's SHA-256 with the post, and ask for it at the end of a run in doubt (`certutil -hashfile mad2patch.dll SHA256`). No code.
- a version in the line ("boost on  1.0"): few bytes, stops only honest mistakes such as an old DLL.
- comparing the DLL's clock with the one Windows keeps for every program (InterruptTime, 0x7FFE0008) and showing "speed 110 %": tried, 1.0000-1.0002 normally, 7.95-8.05 with the clock at x8, so it would see it (that speed tools leave that clock alone is a GUESS). **Not worth building**: who cheats with a speed tool simply plays without the DLL, where nothing shows it.
- without code: minigames with a clock on the screen count in game time (SHOWN), so their seconds must be the video's seconds. That exposes every tool that changes the speed, also in runs without the DLL.

### 5. Low fps: slow motion, less than in the original. PROVEN, leave it
Held at 10 pictures a second: original x0.500 (4.32 m/s), DLL x0.667 (5.73 m/s). It starts below 20 fps in the original, below 15 with the DLL. It costs time on the leaderboard but could make a hard spot easier; the number in the corner shows it. Fps=1..19 in the ini counts as 20.
Presses: at 60 fps and more a press waits half a step on average, as in the original (by reading). Below 60 all steps of a picture see the same buttons: mashing is limited to half the pictures per second, short presses can be lost. Low fps is a handicap, not a trick.

## Tried without success
| tried | result |
|---|---|
| gaining by the limiter (56-67, 61-67, just above/below the two limits, switching all the time) | right speed everywhere since t0550; Fps=61..67 in the ini counts as 60; model: x0.999-1.002 |
| odd values in the ini | text, empty = default; Fps < 0 = no limit, > 99999 = as good as none; Fps=1..19 = 20; "on"/"off" understood; the first line of a name counts, so a second "Boost=" does nothing (SHOWN) |
| faster loading than the original | 5 levels, two rounds: original 4.93 s, DLL at 240 4.88, at 30 4.92 (PROVEN; engine's loads.py with main's build) |
| faster loading with a finer system timer | the loader has no timed Sleep, and fmod already asks for the finest timer (SHOWN) |
| time in the first second after a load | against real time: original +6.5 ms, DLL -14.6 (240) and -30.7 (30): nothing gained, 0.02-0.04 s lost per load with the DLL at most (PROVEN, 1 level x 2) |
| staying in loading mode (60 pictures/s) after a load | refuted by reader: reset one tick later |
| scripts that wait for a number of steps | none in 1197 scripts (SHOWN) |
| minimizing | engine measured it: original in a window ~2x too fast, DLL normal. Real full screen: the original sleeps 0.2 s per picture = 1/4 speed, the DLL 1/3 (SHOWN) |
| Alt+Tab, sleep mode, dragging the window, debugger: long gaps | one step of at most 50 ms afterwards, as in the original (SHOWN); real time runs on |
| Alt or F10 freezing a window with a title bar (hotkeys!) | REFUTED: the game keeps both keys from Windows' menu mode (igDisplay 0xba85); in Proton the steps go on. Alt+Space (the game calls TranslateMessage, igDisplay 0x977c) and holding the title bar should stop it, with and without the DLL (GUESS), while real time runs on: worth no more than the pause menu |
| a busy processor | same as stutters: never faster, below 15 fps slower |
| second copy of the DLL in rtplugins | finds the code already changed and stays out (SHOWN) |
| seeing presses earlier than in the original | pacing measured it: first sign of a press 11 ms at 240, 12 at 60; all of it 23 (240, Smooth=1) against 12 ms: no advantage |
| Jungle Chess, computer thinking | main: same moves at the same time |
| hitting the boost without moving the stick | 0 of 149 (PROVEN) |

## Open
- Everything here ran in Proton. On Windows the DLL has been played, not measured. Real speed tools were not tried (nothing may be installed).
- Not tested by me: unplugging the pad, keyboard and pad at once, change of language or resolution between runs, sleep mode, two players (breaker's list; by reading nothing there counts pictures or real time).
