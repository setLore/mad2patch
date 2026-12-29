# cull: what is left to save in the processor time of drawing a picture

Result: two changes, together **about 11-16 % less time in drawFrame** in all four scenes measured (Waterhole, IslandFever, MartyRace, Dam_Busters), same answers, same pictures, same steps. 28 lines.
Everything else I found is below 3 % each in most scenes: not worth code (list below).

## What to take over
1. `change-palette.diff` (+5 lines): work for nothing. For every part of a figure that is drawn the engine inverts and transposes all its bones (igGfx `updateMatrixPalette` 0x5ced0). The result is only read by
   blending on the processor (`blendVertexArray`), which the game's alchemy.xml has switched off; no DLL or EXE of the game can switch it on or names one of the readers. The hook leaves the work out as long as that switch (+0x68) is off.
2. `change-box.diff` (+23 lines): the test "does the camera see this box" (igSg 0x1a750) is asked for every node, every part and every shadow in every pass. As shipped: 8 corners, one number after the other.
   Now: middle and reach of the box, four numbers at a time, with a bound for the rounding errors of both ways. Only certain answers are given; if a corner is nearer to an edge than the bound (or anything is no number) the original is asked.
   So the answers are the original's in every case, and with them "was drawn" (poses, footsteps).

## Before / after (PROVEN)
In the running game the changes were switched off and on again every 0.3 s (`MAD2TURN`), player standing still, no cap, both places booked (no other game). Time in drawFrame per picture, pairs next to each other:
| scene | as shipped | changed | less |
|---|---|---|---|
| Waterhole | 2089 us | 1743 us | 16.1 % (+-1.2, 44 pairs) |
| IslandFever | 1369 us | 1174 us | 14.1 % (+-1.2) |
| MartyRace | 537 us | 474 us | 10.7 % (+-1.3) |
| Dam_Busters | 1872 us | 1603 us | 14.4 % (+-0.7) |
Box test alone: 7.7 / 10.0 / 5.2 / 7.4 %.

## Proof that nothing else changes
- MAD2BOX=2, both asked in the running game, final code: 42 million questions in five levels, 0 different (logs/cull_b*.bin.box); outside the game 57 million made-up boxes (reader: 49 million more), 0 different.
- logs/cull_same_C.txt: Waterhole, IslandFever, MartyRace, Dam_Busters at 240 / 30 / mixed: every step the same as the original; pictures as shipped against pictures with the changes at the same fps: all equal to the last bit (Dam_Busters step 326-328 differs between 60 and other fps with and without the changes: water after a cut).

## Where the time goes (PROVEN by profile, share of drawing before the changes: Waterhole / IslandFever / MartyRace / Dam_Busters)
| what | share | verdict |
|---|---|---|
| box test igSg 0x1a750 | 10.2 / 11.9 / 9.2 / 8.5 % | change 2 |
| inverting bones nobody reads, igGfx 0x5ced0 | 5.7 / 3.1 / 7.5 / 6.5 % | change 1 |
| locks taken in the kernel (igWin32Semaphore, igCore 0x6fbc0 / 0x6fb80) | 1.8 / 2.4 / 6.4 / 4.4 % | leave: see 4 |
| sorting the parts, igSg 0x27b50 | 7.0 / 2.0 / 0.4 / 0.4 % | leave: a plain insertion sort (same order always) would save 2.3 % in Waterhole, nothing elsewhere |
| sin/cos for moving textures, for every part drawn, ViewerCommonLib 0x25e40 | 1.2 / 5.7 / 0.1 / 1.6 % | leave: only one of four scenes |
| all setTextureWrap/setTextureFilter calls with Direct3D | 1.7 / 1.4 / 1.0 / 1.5 % | leave: see 2 |
| Direct3D's draw call itself (DXVK) | ~9 / 10 / 5 / 8 % | needed |

## The four questions
1. **Work done twice or for nothing.** The bones (above). Not wasted, though they look it: the water passes (13 % in Waterhole; the game leaves them out by itself when its main pass saw no water, ViewerCommonLib 0x15853), particle meshes
   (made anew for every picture because the quads face the camera), shadow map. SHOWN by reading the code.
2. **Direct3D calls that change nothing.** 98 % of SetSamplerState (Waterhole 6109 of 6235 a picture, IslandFever 3103 of 3133, MartyRace 777 of 811), all from one place: every texture bind sets wrap and filter again (igAttrs 0x1bdd0 -> igGfx 0x593e0, 0x59460).
   All of it together is 1.0-1.7 % of drawing here, so a comparison there cannot reach 3 %. On Windows with Microsoft's runtime it is certainly more per call, but how much is not known: Microsoft's own table (2500-3100 cycles for SetTexture, 1070-2500 for SetSamplerState,
   runtime and driver together, https://learn.microsoft.com/en-us/windows/win32/direct3d9/accurately-profiling-direct3d-api-calls) is from the time of Direct3D 9's beginnings and "driver-dependent"; 6100 such calls would take about as long as the whole picture does here, so it cannot simply be carried over to today's PCs.
   If somebody measures on Windows and it matters: the two functions are the place (last values per unit, forgotten at a device reset and after the state blocks of overlay()).
3. **The box test**: change 2.
4. **Kernel locks.** One class does all of them, but callers are spread (igLod::select, particles, vertex arrays, name table), its objects have no spare field and exist before our hooks: a counter in front of the kernel object is possible, one mistake in it is a frozen game. 2-6 %: not worth it.

## Not checked
Windows (all measured with DXVK in Proton).

## Tools left here
`boxtest/` (original against ours outside the game: `make.sh`, `boxtest MILLIONS SEED [KIND]`), `src/` (test build with profiler, `MAD2TURN`, `MAD2BONES=0`, `MAD2BOX=0/2`), `who.py NAME REGEX` (callers in a profile), `under.py`, `passes.py`, `turns.py`, `put.py` + `diffs.py` (make the trees and diffs from change1.txt, change2.txt), `NOTES.md` (log).
