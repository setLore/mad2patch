# How it works

Addresses like `igCore 0x40923` are offsets in that DLL of the game (they load at 0x10000000).

## The game loop
The game loads every DLL in `rtplugins`. The main loop in `Mad2.exe` does two things over and over:

1. `igInsightCore::handleEvents` (igInsight 0x5eb0): the clock, input, and then all managers: scripts, characters, physics, camera, sprites.
2. `drawFrame` (0x5f90): the picture.

So there's one logic step per picture. The time a step may last is limited to 1/120 to 1/20 s (`GameLogicScaleMessage::getTimeStepAndScale`, AlchemyCommonLib 0x1f10). That's why the game is too fast above 120 fps and slow below 20.

Changing that limit is not enough. Many things count steps instead of time (blinking, the golf ball stopping, random numbers), and the physics behave differently with short steps. Two earlier versions of this patch tried it and both failed: pushes got lost, jumps had other heights.

## One step every 1/60 s
`tick()` hooks handleEvents and lets it run exactly 60 times a second, always with a step of 1/60 s. `base` is the moment up to which the game has been played. Nothing is lost and nothing given away, so stutters don't make the game faster or slower.

- **Above 60 fps:** most pictures have no step.
- **Below 60 fps:** up to 4 steps per picture. Below 15 fps the game gets slower.
- **56 to 67 fps:** one step per picture that lasts as long as the picture, like the original. This is steadier near 60 Hz.

### Several steps per picture
The game expects a picture after every step. Without one, all of these go wrong:

- Things to add to and remove from the scene wait in lists. They have to be processed between the steps (`pass()`), removals first.
- After a script asks for another level, there must not be another step in that picture. The music script would keep something from the old level and the game crashes in the new one.
- Sprites remember for one step only that they changed, and only drawing uses that. Without a fix, buttons are empty and scores are old (`update()`, `traverse()`).
- Files read in the background are handed out by `igFileContext::update`. Without it, scenes start 1 or 2 steps late.
- A character's pose is made when it's drawn, and the next step compares the feet before and after for footsteps. Without a pose you get extra footsteps, and with them different random numbers (`poses()`).
- "Button hints need updating" and "take a photo" need the picture first.

### Pictures between the steps
`draw()` shows moving objects and the camera partway between the last two steps and puts everything back afterwards. `palette()` does the same for the bones of the figures. Nothing in the game is changed for that. Jumps of more than 3 m and camera cuts are not blended.

Other things that only worked with one picture per step:
- White flashes were only drawn if their strength had changed, so they flickered (`fades()`).
- Intro clips were closed before they could load, so they stayed black (`flush()`).

### The mouse
The game asks how far the mouse moved since the last step. With uneven steps the camera turned up to 37 % less (at 75 fps) and jerked. `mouse()` gives each step the movement of its own 1/60 s.

## Frame limit and delay
- `wait()` sleeps with a high resolution timer until shortly before the next picture and spins for the rest.
- Pictures are slowly shifted so that a step falls just after a picture. At 120 fps, button presses are fully on screen 1/100 s earlier.
- Direct3D 9 lets the processor run up to 3 pictures ahead of the graphics card. `set_mark()`/`follow()` keep it at one finished picture at most. With a slow card that saves 13 to 25 ms of delay.

## Loading
A level is one packed file of up to 130 MB (`level.bld`), in pieces of 32 KB. The original reads them one after the other without Windows' file cache and unpacks them one at a time. That was about two thirds of a load.

`loads()` hooks `igArchive::addWork` (igCore 0x40d10). For big reads, up to 8 threads take 8 pieces each, read them at once and unpack them directly to where they belong (`big_read()`, `unzip()`). If anything is odd, the game's own code does the read as if nothing had happened.

The other part: while the old level is cleared away, the game needs about 12 pictures, however long they take. They have no frame limit now, but each still has its step.

Nine levels together: 9.2 s in the original at 60 fps, 3.4 s with the DLL.

## Speed
The game is limited by the processor, not the graphics card. These parts give exactly the same results as the original, only faster:

| Part | What |
|---|---|
| `box()` (igSg 0x1a750) | "does the camera see this box?", asked for every object. With SSE2. If it's too close to call, the original decides |
| `bones()` (igGfx 0x5ced0) | inverted every bone for every part drawn, for nobody |
| `word_of()` (igCore 0x42eb0) | looked up shader names under a system lock in every draw call |
| `copy_screen()` (igGfx 0x55700) | the blur in cutscenes copied each picture to main memory and back. Now it stays on the card: 121 to 1330 fps at 1920x1080 in the test scene |
| `pad_ask()` | empty Xbox pad slots were asked 60 times a second, which can take milliseconds on Windows. Now every 2 s |

## The window
`Windowed=1` hooks `igWin32Window::setVideoMode`. The game's own window mode (`alchemy.xml`, `Aspyr/@window`) can only do 640x480 and breaks the video menu. The DLL fills in the list of resolutions, tells the menu the window's size, keeps the mouse inside while you play and handles Windows' scaling.

## Names of the parts
| In the source | What for |
|---|---|
| tick, pass, poses, update, traverse, file_update | the steps |
| draw, remember, palette, axes | pictures between the steps |
| mouse, pad_ask | input |
| step, speed | `Boost=0` |
| flush, clips, fades | intro clips, sprites, flashes |
| stop, silence, main_in/main_out, alone_in/alone_out, walk | sound crashes and freezes |
| finish, wait, nap, set_mark, follow | frame limit and delay |
| corner, overlay, rectangles | the line in the corner |
| window, mode, event, watch, hold, fit, rate, restart, release | window, fullscreen, graphics device |
| late, saving, real_name | saving |
| audio | no sound device |
| language, languages, which | only a language this copy has |
| loads, big_read, unzip, codes | loading |
| work, directory | crashes around loading |
| height, ears, from | falling out of the world |
| take_photo, new_hour | photos, the clock |
| note, notes | the crash file |
| hook, settings, DllMain | installing the hooks, reading the ini |
