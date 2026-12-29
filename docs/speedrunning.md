# For runners and moderators

This page describes what the DLL does to a run. Whether it's allowed is up to the moderators of the leaderboard.

## Why it exists
At 60 fps the original game is fine. At 240 fps it runs twice as fast, below 20 fps it runs in slow motion. The boost you sometimes get when landing from a double jump also comes more than twice as often at 240 fps (26 % of landings) as at 60 fps (11 %).

With the DLL the game always does 60 logic steps per second. Higher fps only make the picture smoother.

## What is the same as the original at 60 fps
- **Running speed:** 8.83 m per second, with and without.
- **The boost:** the same button presses give the same jump and the same boost.
- **The levels:** a test program played all 45 levels with and without the DLL and compared every script value, character and the camera after each step. They were the same.

## What is different
- **Loading is faster**, about 2.7 times on the test PC. Compare load removed times.
- **Stutters don't gain anything.** In the original they can make the game up to 7 % faster at 60 fps.
- **Slow motion** starts below 15 fps instead of 20.
- **Minimizing** doesn't speed the game up. The original runs about twice as fast in a minimized window.
- **A freeze or crash** that would have ended a run may not happen.

## Settings
Only one matters for proof: `Hud=1`, so the line in the corner is visible. It's on unless someone turns it off.

`Fps`, `VSync`, `Windowed` and `Smooth` don't change the game's speed. `Boost=0` removes the landing boost, so it can only cost time. The line then says `boost off`.

## What to look for in a video
- The line, for example `240 fps   boost on`, from start to end.
- The fps can drop while a level loads. That's normal.
- Below 15 fps the game is in slow motion.
- No line means: treat it as a run without the DLL. It then has to be at 60 fps.
- The line is only text and can be faked like any other. If you're not sure, ask for the file's checksum and compare it with the one in the release: `certutil -hashfile mad2patch.dll SHA256`

## The landing boost
It isn't really luck. It happens when the step that touches the ground would have ended 0.7 to 3.6 cm below it. The game then turns your falling speed into forward speed. On flat ground the same gap between the two jump presses always gives the same result, but one step is only 1/60 s, so it's hard to do on purpose. One boost is worth about 0.165 s.

The measurements are in [the research notes](research/moderator.md).
