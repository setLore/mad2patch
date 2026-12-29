# motion: what the player sees between two logic steps

Pictures: test build on its own clock at exactly 240 (four pictures per step, part `a` = 0.25 .5 .75 1), Smooth on, 1280x720, full size.
"Before" = swarm/base, "after" = swarm/motion/src. The code: `change.diff` (all), the same in three parts to be applied in this order:
`change-1-axes.diff`, `change-2-cut.diff`, `change-3-poses.diff`.

## Findings, by how much a player notices them

### 1. The poses jump 60 times a second while body and camera glide - SHOWN, fixed (change-3-poses.diff)
- All four pictures of a step show exactly the same pose, also drawn where the *last* step put it, on a body that is up to one step behind
  (`pictures/run-before-after.png`: above before, below after; four pictures of step 1051 and the first of 1052, running Alex).
- How much the figure changes from picture to picture, inside a step against from one step to the next (same picture part, Waterhole):
  running 8.3 / 16.4 = **2.0 times** before, 11.1 / 11.2 = **1.0** after; double jump 2.2 -> 1.07.
- With a still camera (start of MartyRace, `pictures/still-camera.png`; red = changes only at a step, yellow = in every picture; above before, below after): before 0.77 % of the points change at a step and
  **0.000 %** inside one; after 0.11 % and 0.07 %.
- So hands, feet and everything held in them shook against the gliding body by the bone's own movement: half way between two steps the
  worst bone of a figure was off by up to 78 mm in one step of ten and 66-206 mm in one of a hundred (7 levels, 63,000 figure-steps, `errs.py`).
  With the poses blended too: 0 and 0-16 mm. Held things are matrix = bone x owner, made by the logic and blended by draw() already, so they fit the hand now.
- Player: legs, arms, tail and mane move at 240 as the body does; before, a running figure looked like a 60 fps figure slid over a 240 fps ground.

How it works (PROVEN from the code, igAnim/igSg/ModelInfoLib of the game):
- A figure's matrices (one per bone, inverse joint x bone) are made when it is first drawn in a step (combiner +0x1c / +0x28). igAnim 0xd166 hands them to
  igSg `pushBlendMatrixPalette`; igSg 0x26b80 copies the chosen ones into its own buffer at once; the skinning is done by the card (vertex shader).
- No other DLL uses that palette. The logic (feet, held things, hit tests) reads another array, combiner +0x14. So `palette()` just hands the drawing an array of ours. **Nothing of the game is written, nothing has to be put back.**
- Straight blend of the matrices: every point of the skin moves on the straight line between its two places, so nothing can explode. Shrinking: 1.5 % at 20 degrees per step, 13 % at 60.
- Not blended (shown as the last step left it, as shipped): a figure not drawn in the step before; any bone put more than 3 m away; a quarter or more of the bones turned by more than 60 degrees.
  The limit comes from 87,422 figure-steps in 11 levels (`turns.py`): 0.6 % have a bone over 60 degrees, and a share of 15-25 % such bones is the rarest (below: fast arms and tails, above: jumps from one animation to another).
- Entries live for one step only, so no pointer to a figure that is gone is ever used. More than 256 figures or 4096 bones in a picture (most seen: 48 and 603): the rest as shipped.
- If the six bytes at igSg 0xc130 are others, the hook is not set and everything is as before.

### 2. After a cut of the camera, some things are shown part of the way from the old scene - SHOWN, small, fixed (change-2-cut.diff)
- When the camera is put somewhere else, draw() showed the new view at once, but figures and things that moved less than 3 m in that step part of the way from their old place: they slid for three pictures.
  Also in a shot whose camera flies faster than 3 m per step (IslandFever starts with 14 m) everything would shake against the unblended camera.
- Now the camera comes first in draw(), and if it is not blended nothing is. Hardly to be seen: 1.1 % of the points in the first picture after a cut (Waterhole step 1104, `pictures/cut-rule.png`: rows 1 and 3 without, 2 and 4 with the rule),
  15 such steps in 1500 in Waterhole and IslandFever. It costs no code (moved lines) and the poses rely on it, so I would take it with them.

### 3. Objects that turn very fast get a sheared matrix - PROVEN, fixed (change-1-axes.diff)
- `axes()` writes axis by axis into the live matrix and gives up at the first one that turned by more than 60 degrees; `between()` does not look at the answer. If the first axis turned less than
  the second, it stays blended while the others do not: the object is askew in three of four pictures. Counted (first axis blended, another not): 6 pictures in 1500 steps of Waterhole, 24 in penguins, none in IslandFever,
  801 in a run through five levels (hungryhippo, minigame_hotdurian, Morts_Adventure, Penguins2). Not looked at in a picture.
- Now the axes go into a matrix of our own first, and are taken over only if all three could be blended.

### 4. What is left at 60 a second (SHOWN, `pictures/60hz-map-rest.png`; bright = changes more from step to step than inside a step). Not changed
- Trail and glow particles of a moving player (`pictures/doublejump-before-after.png`): they stay where the step put them, the body comes after them within the step, up to 13-17 cm at running speed. Soft and see-through, no edge shakes.
- Alex's roar: a wave that grows once per step. Blending the size (+0x2c of the object) was built and tried: 15.2 -> 12.7 % of the picture still jumping, the bright part stays (texture and tint). Not worth 10 more lines.
- Sprites: flying titles, leaves of the choice menus, notes and arrows of the dance (VolcanoRave), torch flames, black bars, fades; moving textures (lava). They belong to nothing that glides.

## Checked and found fine
- **Logic the same** (`lockrun.py`, test player, "same" in every script value, place, camera and save file; lock1-3.log): with the final code Waterhole, MartyRace, Watercaves (swimming), Morts_Adventure at 30, 240
  and mixed fps, Soccer, VolcanoRave, IslandFever (starts with a cutscene), penguins at 240 and mixed; with the same code plus counters Waterhole, MartyRace, Watercaves, DivingLocation_Waterhole at 240 and mixed (29,000-74,000 blended figures counted per run at 240).
  1500 steps each. Done with Smooth on (`PICS=` empty): with its pictures lockrun turns Smooth off and would not have tested this.
- **No wrong figure**: films of every picture with and without blended poses, high video quality: Waterhole 5676, IslandFever 5997, penguins 5925 pictures (level start, cutscenes, cuts), and 8792 pictures through five levels with four level changes.
  Compared picture by picture; the 24 that differ most of each film looked at (`pictures/worst24-*.png`): no exploded, flat or displaced figure. In the last picture of each step (a = 1) both films are the same, so the pose is the game's own.
  (penguins 202-214 in that sheet: the two films are one picture apart after a step with five pictures while loading; checked with four more runs, not the poses.)
- **Cost** (240 pictures/s, high quality, quiet machine): 10.2 -> 21.6 us of our own per picture in RoP_MusicalChairs, 10.3 -> 25.6 us in Waterhole, with 20 figures / 730-860 matrices drawn per picture: +0.3-0.4 % of a picture's 4.2 ms. Memory +0.8 MB. DLL 36864 -> 37888 bytes.
- Handing over by another thread: never (counted in all runs). A pose changed within a step: never.
- Shadow of a figure (seen only with VideoQuality 2): the shadow pass runs inside draw(), through the same list with the blended matrices and through palette() (code); the player's figure is drawn twice in every picture, both times
  with our matrices (MAD2WHO). So it goes with its figure. Not isolated in a picture: one map (Waterhole 726-729) has a faint trace along the long shadow; GUESS: the shadow map snaps to its own grid (floor() in updateMatrices, ViewerCommonLib 0x1abc0), as shipped.
- Rigid parts on bones (igSg 0x24600, would use the unblended bone palette): none drawn in Waterhole and MartyRace.
- Movement handed over from the bones to the model matrix (would jump if the two are blended each on its own): none in 63,000 figure-steps.
- Goal display and race display: their figures are blended as well, their sprites stand still. No function found that ties a sprite to a place in the world.
- Below 63 fps, Smooth=0: palette() passes the game's own matrices on.
- Czech, Polish and Russian igSg.dll: the same function at the same place, the same bytes. Not run there.
- Release build run once in MartyRace and Waterhole (240 fps, no crash, figures right).

## Open
- No scene with a held or thrown thing came up, so that part rests on the numbers above and the code (its matrix is a bone times the owner), not on a picture.
- Not run in all levels: only the 13 named here. Windows, and cards that skin on the processor: not testable here. The change sits before both ways.
- Particles: they could be blended for drawing in `gameGenerator::populateParticleData` (ParticleRTLib 0x2220): place +0x20, speed +0x2c, age +0x74 of each particle, list at generator +0x10;
  place - speed x 1/60 x (1 - a) is right to 3 mm (0x3c10-0x3c48 adds speed x time first, then changes the speed). New ones would still be born one step ahead of the shown player. I would leave it.
- Below 63 fps nothing is blended (as before): there every picture shows the last step.

## Tools
- `probe-src/lock.h`: MAD2FULL="from:to;..." = every picture of these steps in full size with Smooth on, MAD2PICS=1 = every picture in small, MAD2SMOOTH=1 with it. `probe.h`: MAD2MID=0 = poses as shipped, MAD2TURN, MAD2ERR (statistics), NAME.bin.mid (how much was blended).
- `jumpmap.py` = where a picture still moves only 60 times a second, `film.py` = the pictures in which two films differ most, `strips.py`, `pair.py`, `errs.py`, `turns.py`, `mid.py`, `still.py`; `qual.sh` = VideoQuality 2 for one run (**figures cast shadows only there; the test copies stand at 1**) and back.
