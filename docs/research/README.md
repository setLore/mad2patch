# Research notes

The raw notes behind the fix, kept so nothing gets lost. They are dense, and some conclusions were overtaken later. If something here contradicts [bugs.md](../bugs.md) or the source, the source is right.

Words used in them:
- **PROVEN** = made to happen or measured. **SHOWN** = read in the code. **GUESS** = neither.
- **main** = the final version, where everything was put together. **step** or **tick** = one logic step.
- `r0590`, `t0590`: numbered builds, release and test.
- Diffs, folders like `swarm/...` and some of the scripts they mention were the workspace and don't exist here.
- Addresses are offsets in the game's DLLs.

| File | Subject | What happened later |
|---|---|---|
| [threads](threads.md) | crashes and freezes from two threads using FMOD | the loading crash it wanted to leave (part 1B) was fixed too |
| [freeze](freeze.md) | random freezes, cutscene skips | the freeze in part 2 was forced afterwards and is fixed. The animation buffer (part 1) was never proven and not changed |
| [loader](loader.md) | what threads share while loading | change 1 is in, change 2 is not |
| [edges](edges.md) | falling forever, the clock, quitting, cars and balls outside the world | the car and ball crash was fixed in 1.1 and is left in again since 1.2. The change for quitting was left out |
| [saves](saves.md) | saving, photos | everything marked "not run" was run later and works |
| [windows](windows.md) | what is different on real Windows, fullscreen, Alt+Tab | in |
| [pacing](pacing.md) | when a picture is shown, input delay | in |
| [motion](motion.md) | what you see between two steps | in |
| [engine](engine.md) | differences the step by step test can't see: mouse, loading, stutters | the mouse is in. Loading is now as fast as possible instead of as slow as at 60 fps |
| [speed](speed.md) | where the time of a picture goes | in |
| [cull](cull.md) | the rest of the drawing time | in |
| [moderator](moderator.md) | can you gain anything with the DLL? | loading is faster now. See also [speedrunning.md](../speedrunning.md) |
| [breaker](breaker.md) | trying to break it | the crash when quitting was fixed |
| [reader](reader.md) | review of the source, line by line | in |
| [early notes](early-notes.md) | the first tries, sprites, the window, intro clips, single levels | |

## Found after these notes
**Sliders.** One of the 90 minute runs crashed at igCore 0x56772 after 57 minutes. At a level's end the game calls `processSliders(-FLT_MAX)` to finish all sliders, but ones without an end survive. They now end when `igObjectDirectory::reset` gives the level's memory back. What such a slider holds (+0x30, +0x34, +0x38, +0x40) is forgotten, not released, because a script may keep the slider and return it much later. A first version released it and had a fault.

**Loading.** Timeline of a load in the original at 60 fps, about 1.0 s: 0.2 s for 12 pictures while the old level is cleared, 0.65 to 0.9 s reading and unpacking 32 KB pieces one by one with the file cache off, the rest linking objects. With 8 threads and the cache: 0.35 to 0.4 s. With one helper thread 0.42 s, with none 0.59 s. The zlib unpacker is our own: 83549 pieces from all archives, 12000 made-up ones and 2066 broken ones were checked outside the game.

**Gamepads.** With 1 ms for each empty pad slot, the pictures at 240 fps lasted 1.92 to 7.69 ms. Asking only every 2 s: 4.00 to 4.32 ms.

**Memory.** Three rounds through the same levels: 270 MB each time, no growth. A test heap that closes every freed block found nothing in a tour through all 43 levels.

**A stuck audio output** can make the game hang for 30 s or more at the start in Wine, because Wine asks every output. That isn't the game or the DLL.

## Tried and thrown out
- Only changing the limits of the time step, or only running the scripts at 60: physics and pushes go wrong.
- Saving to another folder when Documents is blocked: can bring back old saves.
- A narrower range than 56 to 67 fps for "one step per picture": switches back and forth all the time.
- At most 3 steps per picture instead of 4: loses time where the original doesn't.
- Waiting for the last picture instead of the one before: less delay, but 13 to 20 % fewer fps.
- Sorting, sampler states, kernel locks in the game's drawing: 1 to 3 % each, not worth the risk.
