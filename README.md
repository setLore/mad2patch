# mad2patch

A fix for **Madagascar: Escape 2 Africa** on PC (2008). It's one file that you put into the game's folder.

The game was made for 60 fps. Above 120 fps it runs too fast, and below 20 it runs in slow motion. It also crashes and freezes now and then. This fixes that:

- plays like it does at 60 fps, whatever fps you have
- a lot of random crashes and freezes are gone
- levels load faster (about 2.7 times on the PC I tested with)
- runs in a borderless window, so Alt+Tab works
- has an fps limit and a small fps counter

It doesn't change any of the game's files. Delete it and the game is back to how it was.

## Install

1. Download `mad2patch.dll` from the [latest release](https://github.com/setLore/mad2patch/releases/latest).
2. Put it in the `rtplugins` folder, inside the game's folder (the one with `Mad2.exe`).
3. Start the game.

If you see something like `240 fps   boost on` in the top left corner, it works.

It works with the international version (English, German, French, Spanish, Italian, Dutch, Swedish) and with the Russian, Polish and Czech ones.

## Settings

The first time you start the game, a file called `mad2patch.ini` shows up next to the DLL. Open it with Notepad, change what you want, save it and restart the game.

| Setting | Normal | What it does |
|---|---|---|
| `Fps` | 240 | fps limit, 20 or more. 0 = no limit |
| `VSync` | 0 | 1 = no screen tearing, but more delay |
| `Windowed` | 1 | 1 = window (looks like fullscreen at your screen's resolution), 0 = real fullscreen |
| `Hud` | 1 | the fps counter. 0 = hidden |
| `Boost` | 1 | the speed boost you sometimes get from a double jump. 0 = removed |
| `Smooth` | 1 | smooth movement above 60 fps. 0 = looks like 60 fps |
| `Language` | en | language of the game: `en`, `fr`, `it`, `de`, `es`, `nl`, `sv`, `ru`, `pl` or `cs`, if your version has it. Empty = the one from the installation |

If you mess something up, delete the file and you get a new one.

An update doesn't change your `mad2patch.ini`. If a setting is missing in yours, the normal value counts. Add the line yourself (for example `Language=ru`) or delete the file.

## Something doesn't work?

- **The game crashed:** look for `mad2patch_crash.txt` in `rtplugins`. Open an [issue](https://github.com/setLore/mad2patch/issues) and attach it, and say what you were doing.
- **The game doesn't start at all:** Windows might be blocking the file (Smart App Control in Windows 11 blocks files it doesn't know). More reasons are in [troubleshooting](docs/troubleshooting.md).
- **It froze:** open an issue too. There's no file for freezes, so tell me the level and what happened just before.

## What it doesn't change

Bugs that are part of the gameplay stay: the speed glitch, out of bounds tricks and so on. The game should still be the same game.

## For speedrunners

There's a page for [moderators and runners](docs/speedrunning.md) with what changes, what doesn't, and what to look for in a video.

## Want to know more?

- [How to build it yourself](docs/building.md)
- [How it works](docs/how-it-works.md)
- [Every bug that was found and fixed](docs/bugs.md)
- [Notes on how the game works inside](docs/game-internals.md), useful if you want to make mods
- [How it was tested](docs/testing.md)
- [All the raw research notes](docs/research/README.md)

You need your own copy of the game. There are no game files in here. This is a fan project and has nothing to do with Activision or DreamWorks.

## License

[MIT](LICENSE): do what you want with it, just keep the license text. The letters of the fps counter come from the Noto Sans font, which has its own free license ([SIL Open Font License](https://openfontlicense.org)).
