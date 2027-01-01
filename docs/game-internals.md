# Notes on the game

For anyone who wants to mod the game or look into it. Offsets are from the international version. All engine DLLs have the base address 0x10000000, `Mad2.exe` 0x400000.

## Engine
The game uses Intrinsic Alchemy (all `ig*.dll`), Havok for physics, FMOD Ex for sound and Bink for videos. The DLLs export their C++ functions by name, so `GetProcAddress` finds most of them, for example `?handleEvents@igInsightCore@Insight@Gap@@QAEXXZ`.

| DLL | What's in it |
|---|---|
| igCore | memory, strings, files, archives, threads |
| igInsight | main loop, clock |
| igGfx | Direct3D 9 |
| igSg | scene, culling, drawing order |
| igAnim, ModelInfoLib | animation, models |
| igDisplay | window, keyboard, mouse, pads |
| AWL | small Windows helpers, folders |
| AlchemyCommonLib | game loop messages, level switch |
| ScriptInfoLib | the script system: variables, timers, sliders |
| ActorInfoLib, ActorRTLib | characters |
| ViewportRTLib | camera |
| ViewerCommonLib, SpriteInfoLib, SpriteRTLib | sprites, menus, fades |
| SoundRTLib, fmod | sound |
| TfbHavokLibrary, havokLinkCommonLib | physics, streamed animations |
| PlacementRTLib | placing things, clearing levels |

## Plugins
The game loads every DLL from `rtplugins` (and `commonplugins`) at the start, in the order the folder lists them (alphabetical on normal Windows drives). That's enough to run your own code: put a DLL in there and do your work in `DllMain`. No injector or mod loader needed. The mod loader project [mad2projects](https://github.com/unix-supremacist/mad2projects/) goes another way, with a proxy `version.dll`.

- At the end the game unloads its plugins and calls more engine code after that. Pin your DLL if you hook anything (`GetModuleHandleEx` with `GET_MODULE_HANDLE_EX_FLAG_PIN`).
- Eight worker threads of igCore already exist when your `DllMain` runs. Write hooks in one go.
- The game is a 32-bit program and may call you with a stack aligned to 4 bytes only.

## Main loop
| Place | What |
|---|---|
| Mad2.exe 0x4012f0, copies at 0x401cc4 and 0x403472 | main loop |
| igInsight 0x5eb0 | handleEvents. Clock at core +0x38/+0x3c, 262144 ticks a second, 32 bits |
| igInsight 0x5f90 | drawFrame |
| AlchemyCommonLib 0x1f10 | time step, limited to 1/120 .. 1/20 s (constants at 0xc9cc, 0xc9d0, 0xc9d8) |
| Mad2.exe 0x4034e2 | advanceTraverseState, advanceDrawState, advanceLogicState after each step |
| ScriptInfoLib 0xa2760 | the time step the scripts get, 0 outside of them |

## Changing levels
A script writes the level's name into `SwitchLevelMessage` +8 (AlchemyCommonLib). Before the next step the main loop clears the old level (Mad2.exe 0x401b10), then a thread loads the new one (0x4015f0). The main loop looks once per picture whether it's done. If you ask for a level directly through SwitchLevelMessage, the game crashes, because the scripts want to clean up first. Set the script variable `Change Level` instead.

There are 43 story levels and minigames, plus the title and the credits.

## Archives (.bld, .arc)
IGA version 2. `tests/tools/iga.py ARCHIVE [PART [OUTDIR]]` lists and unpacks them.

- Header of 48 bytes: twelve 4-byte values, number of files at 0xc, place and size of the name table at 0x18 and 0x1c, then the sizes of the piece tables.
- After it 4 bytes per file (a hash), then 12 bytes per file: offset, size, mode. Mode 0xffffffff = not packed.
- Packed files are cut into pieces of 32 KB, aligned to 2048 bytes, each packed with zlib, with a 2-byte length (big-endian) in front. There are three tables of piece offsets with 4, 2 or 1 bytes per entry, depending on the file's size. The top bit says whether that piece is packed.
- Only `level.bld` and `LANG.pak` are packed. Music is in loose files.

## Scripts
Scripts are in the archives as compiled objects. Useful to know:
- They count steps, not time.
- Global variables are in `global.bld`. They're also what a save file is made of.
- There's a script variable `DEBUG_CHEATS_ENABLED`, and saves exist that show a DEBUG menu.

## Save files
`Documents\Activision\Madagascar 2\save_game0` to `save_game3`, 13568 bytes each. A plain list of 4-byte values in the order of the variables in `global.bld`.

| Offset | What |
|---|---|
| 0x4 | last level: hash (`igs.ihash`) of a name like `filename_PrepareToLaunch_Plane` |
| 0x24 | Alex_Platforming_Pt |
| 0x28 | Save_Point_P2L |
| last 4 bytes | CRC32 of everything before, without the final inversion: `zlib.crc32(data) ^ 0xffffffff` |

With a wrong checksum the game treats the slot as empty. "Continue Story" loads the level at 0x4.

## Settings
- `AppData\Local\Activision\Madagascar 2\Config.xml`: ScreenWidth, ScreenHeight, VideoQuality. Characters only cast shadows at VideoQuality 2.
- `alchemy.xml` next to `Mad2.exe`: engine settings. `presentationInterval = "0"` turns VSync off without the DLL.
- Language: registry, `Software\Activision\Madagascar 2`, value `Language` (`ru`, `pl`, `cs`, `de` ...), first under HKCU, then HKLM. Without it: English. Everything asks `GetLanguage` in AWL.dll for it. The texts are in `ENGLISH.pak`, `RUSSIAN.pak` and so on in each `.bld` file.

## Versions
There are two builds. The international one has 7 languages. Russian, Polish and Czech are a second one (DLLs from 3 October 2008 instead of 24 September). The code only differs in ActorInfoLib, ScriptInfoLib, ViewerCommonLib and AWL. In ViewerCommonLib some functions are 0x40 lower, so find them by name. The DLL doesn't use any fixed addresses in `Mad2.exe`.

## Characters and movement
| Place | What |
|---|---|
| ActorInfo +0x160, then +0x58 | the player's velocity |
| ActorRTLib 0x3b60 | character update, compares the feet for footsteps |
| ActorRTLib 0x44a8 | blinking: random > 0.992, every step |
| ActorRTLib 0x2e89 | "no ground" is reported as height -1.7e38 |
| ViewportRTLib 0x9a5b..0x9e30 | camera by mouse: 0.0010472 x pi per count and step, only above 5 counts |
| TFBTransform +0x24 | an object's matrix |
| viewport +0x13c | the view matrix |

Running speed is about 9 m/s. The landing boost: a step that ends almost exactly at the ground makes the next one turn all of the falling speed into forward speed.

## Sound
Two threads use FMOD: the main thread and SoundRTLib's own (0x16e0), which only calls `Channel::stop` and `Sound::release`. The game uses no FMOD events, reverb or groups. It's FMOD Ex 4.16.10.

| fmod.dll | What |
|---|---|
| 0x1ea00 | Channel::stop |
| 0x1bc20 | end of a finished sound |
| 0x4e390 | the walk through the playing channels in update |
| 0x50420 | "stop everything that plays this sound" in release |
| 0x5c1c0 | playSound |
| 0x61ca0, 0x863a0 | System::update, EventSystem::update |

## Graphics
| igGfx | What |
|---|---|
| 0x5f6c0 | endDraw, shows the picture |
| 0x5f510 | resetDevice |
| 0x5f5d0 | getLastError, tries again every 0.2 s while the device is lost |
| 0x5dd40 | releaseVolatileResources |
| 0x541c0, 0x5fbe0 | presentation interval, choosing the display mode |

After a camera cut the first picture has black water and the second blue water. That's the original.

## Useful places in the source
`src/lock.h` and `src/test.h` show how to read script variables, move the player, press buttons from code, read all actors and start at a checkpoint. A good start for mods.
