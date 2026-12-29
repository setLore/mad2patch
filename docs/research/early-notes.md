# Early notes

What came out of the first days, before the notes by subject. Only what may still be useful.

## Why the simple fixes failed
- **Only the limit of the time step changed** (AlchemyCommonLib 0xc9d8 float, 0xc9d0 double, 0xc9cc float): the scripts get the right time, but Havok then runs in steps of 1/240 s and jumps are different. Blinking and other things that count steps stay wrong.
- **Only the scripts at 60 times a second:** pushes between characters get lost. Mort and Julien stood still.

Speed after the second jump of a double jump, how often it shot up to ~19 m/s: original at 60 fps 1 of 23, time step patch at 240 fps 9 of 23, one step every 1/60 s at 240 fps 1 of 46. Height of that jump: 1.33 / 1.55 / 1.33 m.

## Time step the scripts get
ScriptInfoLib 0xa2760, 0 except while scripts run: original at 60 fps 16.67 ms (right), at 240 fps 8.33 ms (twice too fast).

## Sprites below 60 fps
- "Changed in this step" is a note at +0x50 of a sprite's state (from SpriteInfo +0x154). It lasts one step, and only drawing builds the text or shape from it.
- Writing the note again in the next step isn't enough: for a sprite with a figure in it (the penguins of the goal display) "changed" also means "make the figure anew", and the display ended 1 to 3 steps late. So the note is kept in an unused byte (+0x51) and only handed to the drawing.
- When another input device is used, "hints need updating" (igWin32ControllerManager +0x14) makes the next picture mark every sprite as changed (ViewerCommonLib 0x22340).

## The Exit Story crash below 60 fps
Not in the original, a trap for anyone who runs several steps per picture. A script asks for a level in SwitchLevelMessage +8 (AlchemyCommonLib 0x535e4), and the main loop clears the old level before the next step (Mad2.exe 0x4033b5 -> 0x401b10). With one more step before that, the global Music Controller keeps a sequence of the old level and uses it in the new one: igCore 0x56777 or 0x56772, from ScriptInfoLib 0x1a5d1. `_gameState` doesn't help, it only means "window closed".

Tests that start each level fresh never find this. You need to change levels inside one session.

## Particles
Particle meshes are only built if flag 4 of the node state (+0x28) is set. Each step sets it and drawing clears it. For pictures in between it has to be set again, otherwise the game crashes.

## White flashes
A fade is only drawn if its strength differs from the last one drawn (ViewerCommonLib 0xcae3, variable 0xb1f44). With 4 pictures per step the goal flash was there in 1 of 4 pictures.

## Intro clips
Drawing a clip that isn't ready hides its sprite until the next step (ViewerCommonLib 0x1db20), and drawing a hidden sprite closes its clip (flushSprite 0x1d760, called at 0x1f3de). With several pictures per step it was opened and closed forever, 31 times in 8 s.

## The landing boost
A step that ends exactly at the ground makes the next one turn the whole fall (~18 m/s) into forward speed. 9 m/s become 17 to 20, the length of the speed stays the same, then it drops by 0.6 m/s per step. `Boost=0` puts the sideways speed back.

Per landing of a double jump: original at 60 fps 11 %, original at 240 fps 26 %, with the DLL 12 to 13 %, with `Boost=0` none.

## The window
- `<Aspyr window="true"/>` in `alchemy.xml` only gives 640x480 and kills the video menu. `Insight/@fullScreen` and `@width` are ignored.
- The list of resolutions is only filled in full screen (igDxDevice::setDeviceParameters). Without it the menu crashes (ScriptInfoLib 0x1ef5a). Two exits for "not full screen" are at ScriptInfoLib 0x1e83f and 0x1ef2e.
- After a change of the picture's shape (16:9 to 4:3), the first WM_SIZE lays out the menus with the old shape. Full screen gets a second message by itself, a window doesn't.
- Some window managers and GE-Proton 10 give the window another size a moment later. The game has to be told the chosen size anyway.

## The corner line
Reading the whole Direct3D state in every picture (`CreateStateBlock(D3DSBT_ALL)`) cost 0.5 to 1 ms. Two recorded state blocks with only what's needed cost nothing measurable. They must be released before a device reset (igGfx 0x5dd40).

## Levels
- The level Soccer started directly, or with 2 players, gives a match where nobody moves. Start it from the menu.
- Being put back from a forbidden zone: the character stands still for 0.40 s first, or 1.98 s after falling off the plane level. Same with and without the DLL.
- Prepare2Launch, checkpoint 4, loads Prepare2Launch_Plane. Its master script (`_P2L_Level_MasterUpper.ai`) only places Alex while `Alex_Platforming_Pt` is low. With 4 and `Save_Point_P2L` 5 nobody is placed.

## Differences between the two builds
flushSprite is at ViewerCommonLib 0x1d720 instead of 0x1d760 in the Russian, Polish and Czech build, its call at 0x1f39e. Everything else the DLL touches is at the same place. A language the copy doesn't have, set in the registry, means the game doesn't start.
