# edges: crashes of the original game that had been put aside (28 Dec 2026)
PROVEN = fault forced, seen before and after. SHOWN = read in the code.

## First: cars and balls outside the world (fixed in 1.1, taken out again in 1.2)
**A car, golf ball or other thing with a rigid body that leaves the box of the level's physics crashes the game in the next step.**
- Crash PROVEN: ball (golf_maze) and car (ConvoyChase) moved to -6000 m with the library's own setPosition: c0000005, TfbHavokLibrary 0x6ebb0 reading address 8, from 0x2cb1c; at 240 and 30, 3 of 3 runs. The ball also crashed when put 9000 km away. The player's own figure (MartyRace at -6000 m, Waterhole 9000 km away) does not crash.
- Why, SHOWN: the border callback 0x25250 takes a body with property 0x2005 out of the physics (0x2b6c0, 0x70090); the step of such figures (0x2c8d0) then asks the body for its world, which is 0. The box = largest coordinate of the level + 256 m.
- Not known: whether anything gets there by itself in play. I only moved things there; I did not let one fall the whole way.
- Idea, neither built nor tested: let that callback do nothing, as for the player's figure. It has no exported name (bytes 8B 4C 24 04 83 EC 08 68 05 20 00 00); not looked up in the Russian, Polish and Czech build.

## 1. Falling out of a level: change-1-fall.diff
- Chain (SHOWN, first bad instruction traced step by step): with nothing below, a figure reports the ground at -1.7e38 (ActorRTLib 0x2e89). While it falls the camera uses the height of the jump instead. At the end of the physics (IslandFever 2890 m down) the figure stands in the air, the camera takes the -1.7e38, and ViewportRTLib 0x21d3 makes infinite minus infinite. The listener gets that, FMOD divides by 0 at 0x7d20.
- Fix: a hook on ViewportRTManager::jumpTargetCorrection takes the figure's own height when the ground's is below -1e30 and the figure is not in the air; FMOD's two 3D inputs refuse numbers that are none (NaN, infinite) and keep the last good ones. No warp, no death zone.
- Before (PROVEN, 240): crash c0000094 in FMOD 0x7d20 in the step in which the fall ends (also in the reference, same step). With FMOD's guard alone: no crash, but the camera is no number for 1780 steps, also in the next level.
- After: (PROVEN, 240, 30, reference; fall3.txt, i7 i8 i9 against ib without the camera's part) no crash, the camera is a number in every step, stays 6.4 m from the player hanging there, and follows normally after the player is put back in the same level and in the next one (without: 1764 steps none, through both). Started 20 m above the end, not from the island. The sound was not listened to; shown is only that FMOD gets proper numbers or none.
- Normal play: PROVEN for the fall: the player's place and speed are the same bit for bit in all 2058 steps with and without the fix, the camera too until the step in which it broke (row 310). 240, 30 and reference agree in every step. Otherwise nothing is touched: a height below -1e30 only comes from "no ground at all", and FMOD's guard passes every real number on.
- Two earlier versions are gone: e6.dll had two arguments the wrong way round and did nothing (fall2.txt); in the first one (camera() put everything back afterwards) the drawn camera stayed broken while the player hung there.

## 2. The game's clock after 4 h 33 min: change-2-clock.diff
- The 32-bit clock starts again from 0; the game's own correction is wrong by a second (igInsight 0x5ef7: 16383 for 16384).
- Before (PROVEN): a step of -998.92 ms wherever we step as shipped (loading, pictures longer than 250 ms). After: +0.47 ms.
- The normal way was right already (PROVEN, clock put to its end): 16.54 ms, the player runs on evenly; 16.67 at 30, 16.39 at 60.
- Normal play: new_hour() acts only when the clock went back by more than 8192 s.

## 3. Closing the game after its video or controller menu: change-3-quit.diff
- ScriptInfoLib releases nine names (controllers 1-8, resolution) while the game unloads it; their memory is gone. unload() forgets them right before.
- Before (PROVEN, r0590): 7 exceptions, the last at igCore 0x5d0ea. After: 6, that one gone; the 6 are Wine's own services and come in every run.
- A player notices nothing either way: the loader swallows it. Take it for cleanliness only. The four places are the same in the Russian, Polish and Czech version (checked in the files, also those of change 1).
- Normal play: runs once, after the main loop has ended.

## 4. claim(): change-4-claim.diff
- Before (PROVEN, lock held by nobody at the end of the process): the game was still there after 8 s. After: goes on after 0 ms.
- Normal play: asked only after 20 failed tries, and Windows' answer (RtlDllShutdownInProgress) is no while the game runs. That a thread really dies with the lock was never seen.

## Disproved
- **TfbHavokLibrary 0x2327f is our own test's fault** (PROVEN): the test player wrote the place over the body's table of functions (right for a figure, wrong for a ball or car). Old way: crash; with setPosition: none. `put_there()` in test-options.diff corrects it.
- Letters: one the font does not have is left out by all callers (SHOWN, igGui 0x135a0): Cyrillic names of controllers are blank, no crash.
- Pads: the list is made once at the start and never shortened, names point into it; unplugging leaves nothing dangling, more than eight are ignored (SHOWN, not played).
- Odd settings (untouched game, 8 runs: words, -5, 0, 7x5, 99999999, quality 99 and -3, nan): each started, had a window and closed normally. Only the start screen was tried.
- Other clocks: apart from the C runtime's start only FMOD (its own handling of the 49.7 days is right), Havok's stopwatch and Bink ask Windows; Bink's was not read. After the wrap "time since the last key" is negative until the next key, and the pause still works (SHOWN).

## Open
- The PC's uptime: waves, moving textures and sequences count from the PC's start and jump back to 0 every 4.55 h of uptime, so they may skip once; no test run (option MAD2UP is there).
- For `saves` (black screen after start): without a usable size in Config.xml the game writes the screen's size the wrong way round, ScreenWidth 720 and ScreenHeight 1280 on the 1280x720 test screen, PROVEN in two runs (Mad2.exe 0x402799-0x4027d4).
- Other sources of numbers that are none: 353 old logs show none, but those hold only player and camera; the round over all levels was cancelled.
- Saves with nonsense values: left to `saves`, not tested by me.

