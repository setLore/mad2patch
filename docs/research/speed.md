# speed: where the time of a picture goes inside the game

All numbers: an older quad-core desktop PC, Proton/DXVK, no cap, player standing still, both places of the queue held (no other game running), 1280x720 unless said. Nothing here was run on real Windows.
Bookings differ by up to 18 % among themselves (other work on the PC), so before/after was always run in turn inside one booking.

## 1. The screen effect copies every picture through main memory.

**PROVEN.** While the screen effect is on (`dxScreenFX`, the blur), the game makes a copy of the picture in every picture: `igDxVisualContext::copyD3DSurfaces` (igGfx 0x55700) allocates a surface in main memory,
reads the picture back from the card (waits until the card has finished everything) and sends it up again. That was 62-92 % of the drawing in these scenes, and it grows with the size of the picture.
Both ends are render targets on the card with the same size and format, so `StretchRect` does the same copy on the card.

| scene | as shipped, pictures/s (drawing, ms) | with the change |
|---|---|---|
| DrMelman, start (~7 s), 1280x720 | 287, 254 (3.2, 3.6) | 2133, 2117 (0.42, 0.42) |
| the same, 1920x1080 | 121, 122 (7.6, 7.5) | 1338, 1328 (0.68, 0.69) |
| the same, 640x480 | 639 (1.4) | 2285 (0.39) |
| Credits, start | 274, 284 (3.3, 3.1) | 3084, 3107 (0.28, 0.28) |
| RoP_MusicalChairs, seconds 11-14 | 230, 215 (4.0, 4.3) | 1597, 1606 (0.57, 0.57) |

**What a player notices:** at the default cap of 240 this PC now holds 240 in these scenes (before: 121 at 1920x1080). On a weak laptop these are the scenes that fall below 60 (GUESS, no such PC here). Also no more
allocating 4-8 MB per picture. In normal play the effect is off and nothing changes.

**Same pixels, PROVEN:** test mode `MAD2COPY=2` makes each copy both ways and compares all bytes, alpha too: more than 2500 copies, 15 levels, 1280x720 and 1920x1080: 0 bytes different.
(About 1000 of them, those of Credits, were of an all-black picture and prove little.)
**Same logic, PROVEN:** see 3.

**When it steps aside (then exactly as shipped):** not the whole picture, other format, other size, anti-aliasing, not a render target (depth), or the card refuses.
One such case is real: the game makes the effect's texture once and never looks at its size again (`validateTextures`, ViewerCommonLib 0xce80). If the resolution is changed in the running game, the sizes no longer match and the copy
goes the shipped, slow way. PROVEN in window and in full-screen mode, so it is the original's behaviour, not the DLL's. Whether the next level makes a new texture was not checked. About a dozen switches in five runs, most with the effect on: no crash.

## 2. Names are looked up under a system lock in every draw call.

**PROVEN** (cost), exact by construction. `setBlendingMatrices` (igGfx 0x59e10) and a few others turn a constant text into the game's one copy of it for every single draw call: igCore 0x6d970 = kernel semaphore, hash,
comparison, kernel semaphore. The change remembers the answer by the place of the text, only on the main thread and only while drawing, compares the text again every time and holds a reference so that it stays.

| scene | drawing before, us | after, us | |
|---|---|---|---|
| Waterhole | 2126, 2165 | 1998, 1983 | -7 % |
| MartyRace | 577, 601 | 533, 534 | -9 % |
| IslandFever | 1437 | 1280 | -11 % |
| IslandFever, 1920x1080 | 1358 | 1262 | -7 % |

All six pairs agree. The profile alone had said 3-8 %; I did not look for where the rest comes from. `MAD2NAMES=2` asks the game as well and compares: 9.9 million names in 43 levels, 0 wrong.
**What a player notices:** nothing on a fast PC; a little more room in every normal scene on a slow one.

## 3. Tests of both changes together

- **PROVEN** logic: Waterhole, MartyRace, DrMelman, IslandFever (`::3:79`, 1500 steps), reference = 60 with both changes *off* against 30, 240 and mixed fps with both *on*: "same" everywhere, no picture looks different.
- **PROVEN** pictures: 60 with both off against 60 with both on: 891 pictures (256x144) equal to the last bit (DrMelman's start with the effect on is among them).
- All 43 levels, 14 s each, running and jumping, both check modes on: no crash, no hang.
- Release build in the game (DrMelman, Waterhole, RoP_MusicalChairs): runs at the cap of 240; the pictures of the last two are right, of the first none was saved.
- All five copies here (original, test copy, Czech, Polish, Russian) have both functions with the wanted first bytes (`tools/hookable.py`). Only the test copy was run.

## 4. The rest of the drawing: flat. Left alone

The limit is the processor (main thread), not the card: Waterhole 602 pictures/s at 640x480 and 503 at 1920x1080, IslandFever 802 and 731, MartyRace 1781 and 1451 (only there, above 1400, the card starts to count).
Logic is 0.3-1.2 ms a step = 2-7 % of the time without a cap.

| what | share of drawing | why left |
|---|---|---|
| box against view, igSg 0x1a750 (8 corners, x87) | 8-9 % (Waterhole, MartyRace, IslandFever) | The only candidate left. Could be about 6 % less with SSE2 (GUESS), but it has a calling convention of its own (matrix in esi, box in edi) and must round exactly alike. About 40 lines for 6 %. |
| `igMatrix44f::invert` for every draw call | 4-5 % | needs a cache of matrices or an exact rewrite |
| other uses of the semaphores as locks | 1-2 % | touches threads |
| sampler states set again (95-98 % of 440-6200 calls for nothing) | at most 3 % | about 2 % to gain |
| visibility, sorting, shadows | 25-45 % | depend on the camera, which our DLL moves in every picture: nothing to keep from one picture to the next |

Checked and fine: vertex buffers are locked with DISCARD or NOOVERWRITE; no state is read back from the card in normal scenes; no Sleep while drawing.

## 5. Open

- Real Windows, for both changes. To look at: start of DrMelman (blur looks as before, fps stays up).
- Being put back from a forbidden zone: I did not get the player put back in my runs. SHOWN only from the code: the effect has this one way to get its picture, so it should gain the same.
- Anti-aliasing: not tried, goes the shipped way.
- How the effect looks after the resolution was changed in the running game (same with and without the DLL's change): not looked at.

## 6. The profiler and the other tools (`tools.diff`, on top of 1 and 2; test build only)

- `MAD2SAMPLE=FROM:LENGTH[:EVERY us[:1]]`: ms after the player appears (last 1: after the start of the game). Stops the main thread, notes where it is and who called, writes `NAME.bin.samples`. Nothing is allocated or locked while it is stopped.
- `samples.py NAME` adds up by DLL and function (`PHASE=draw|step`, `TOP=30`, `UNDER=regex`), `tree.py NAME` shows who calls what (`CUT=2 DEPTH=14`). In the list "with everything called" of samples.py ignore TfbHavokLibrary, igUtils and fmod: old values on the stack.
- `MAD2D3D=1` counts all calls of the Direct3D device and those that set what is set already; `d3d.py NAME [FROM TO]`. `secs.py NAME ...`: pictures/s and us, second by second.
- `MAD2COPY=0|2`, `MAD2NAMES=0|2`: as shipped | both ways and compare (`NAME.bin.copy`, `NAME.bin.names`).
- `tools/lockrun.py` = fps/lockrun.py plus `MORE_REF="NAME=VALUE ..."`, settings for the reference only; `tools/samepics.py A B`: pictures equal to the last bit?
- `survey.sh PART OF`: every level once with both check modes on.
- `MAD2RES` works only together with `MAD2WIN`, and the game keeps the size for the next run of the same booking.
