# Bugs found in the original game

All of these are in the game itself and happen without the DLL. "Forced" means: made to happen on purpose without the fix, and gone with it. Addresses are offsets in the game's DLLs. If you have a crash report with one of them, you know what it was.

## Crashes and freezes

### Random crash, sound (`fmod.dll 0x15b78` reading 0x5c, also `0x4e337`)
The game stops sounds on a second thread (SoundRTLib 0x16e0) while the main thread runs FMOD's update. If both have the same channel, one uses what the other just emptied.
**Fix:** the second thread hands the stop to the main thread. Around everything in FMOD that uses the list of playing channels there's a gate, so only one of them is in there. **Forced:** 5 of 5 crashed without the gate, 0 of 7 with it.

### Random freeze, music keeps playing (FMOD 0x4e390)
FMOD's update walks the list of playing channels and notes the next one. If the sound thread stops exactly that one, it moves to the list of free channels, and the walk never finds the end. More likely with many cores, which fits players' advice to limit the cores.
**Fix:** the gate, and the walk ends if the noted channel isn't playing anymore. **Forced:** the original froze the first time.

### Rare complete freeze when music or speech ends (FMOD 0x50420)
The same kind of hole in `Sound::release`, and it holds the mixer's lock. **Forced:** frozen after 5 to 6 s, 3 of 3.

### Crash while loading (`igCore 0x40923` reading 0x14)
`igObjectList::append` (0x5fd57) first counts an entry, then writes it. Another thread can find it empty in between.
**Fix:** two instructions swapped. **Forced.**

### Crash right after a level change (`igCore 0x56772` or `0x56777`, from ScriptInfoLib 0x20c26)
Scripts can move a value over time ("slider"). At the end of a level the game finishes them, but ones that last forever, like those of cameras, have no end. They kept writing into memory where the next level was loading. Showed up once in 137 level changes.
**Fix:** they end before that memory is given back, and forget what they pointed to. **Forced.**

### Crash at start without a sound device (`igAudio 0x2273`)
Headphones pulled out, or a monitor with speakers turned off. FMOD doesn't start and nobody checks.
**Fix:** tries stereo, then no output. The game plays silently. **Forced.**

### Falling forever (`fmod.dll 0x7d20`, division by zero)
Without ground below, a character reports the ground at -1.7e38. At the end of the level's physics (IslandFever: after 95 s, 2890 m down) the camera calculates infinite minus infinite. From then on its position isn't a number, in the next level too, and FMOD crashes.
**Fix:** the camera uses the character's own height, and FMOD never gets such numbers. **Forced.**

### Changing resolution or losing the graphics device (`igGfx 0x5316f`, `0x129ae`)
If the device refuses to restart, the game keeps drawing with textures it already threw away.
**Fix:** a refusal counts as "device lost", and the game tries again. **Forced.**

### Stuck at "Saving..."
If a save fails, the scripts wait for a state that never comes, and one failed file blocks all file work behind it (igCore 0x72e30). Happens when Documents can't be written or is on a network drive, or when the disk is full. An empty save file (0 bytes) means no menu at every start.
**Fix:** two more tries, then the game's own "continue without saving?" question. **Forced.**

### Saves with a foreign user name
The game opens files with one byte per letter. A Windows user name with letters the system's language doesn't have (Cyrillic on an English Windows) becomes question marks, and saving never works.
**Fix:** the same file is opened by its Unicode name. **Forced.**

### No text, endless loading after playing another version (`igCore 0x5c280`)
The language is in the registry, and all copies of the game on a PC share it. Each level file only has the texts of its own version, and the game never checks whether the language it wants is there. So after installing the Russian version, the normal one has no text in the menu, the next loading never ends, and closing it crashes. Other mixes crash right at the start.
**Fix:** a language the copy doesn't have is never used. First comes `Language=` in the ini, which is English unless you change it. If that's empty or not in this copy, the registry, and then English. The registry isn't changed. **Forced.**

### The clock after 4 h 33 min
The 32-bit clock starts over. The game knows, but its correction is off by one second (igInsight 0x5ef7: 16383 instead of 16384), so one step goes 0.98 s backwards.

## Picture and window
- **First start in a sideways window:** with no settings saved, `Mad2.exe` (0x402799) mixes up width and height of the screen (1080x1920) and saves that.
- **Windows scaling of 125 or 150 %:** the window gets too big. In real fullscreen, after Alt+Tab, the picture sits small in a corner or the game crashes.
- **Refresh rate in real fullscreen:** takes the first one in the list, which can be 24 or 60 Hz on a 144 Hz screen (igGfx 0x5fc35). Now the one closest to the desktop's. Only tested with a made-up list.
- **Photos:** the game shows the picture first and then copies it (ViewerCommonLib 0x1cca0). What's in the buffer then is undefined, so photos can be black. The Russian/Polish/Czech build copies first.

## Because of the fps
Game too fast above 120 fps, slow below 20, more landing boosts at high fps, soccer balls flying off sideways, Mort and Julien not being pushed, moles and Marty's briefcases too fast, blinking too often, Melman's clinic too fast. All of it comes from one logic step per picture, see [how it works](how-it-works.md).

## Known, not fixed
- **Car or golf ball far outside the level (`TfbHavokLibrary 0x6ebb0` reading 8):** the game crashes, and the DLL leaves that as it is. Every level's physics has a box around it, about 256 m larger than the level. A car or ball that leaves it is taken out of the physics (0x25250), but its own step (0x2c8d0) still asks for the physics world, which is gone by then. It only happened when a ball (golf_maze) and a car (ConvoyChase) were moved 6000 m down on purpose, never in normal play. The character on foot isn't affected. Version 1.1 skipped that step, so there was no crash. 1.2 doesn't anymore, so that going out of bounds works like in the original.
- **Quitting after the video or controller menu was open:** the game reads freed memory (igCore 0x5d0ea). Windows swallows it, nobody notices.
- **Empty space at the plane in Prepare to Launch:** if a save says both "climb done" and "start of the plane part", the game puts nobody in the level. `tests/tools/fix_climb.py` repairs it.
- **Closing a level's archive** gives back its name before taking it off the list (igCore 0x39a30). Only seen in the code.
