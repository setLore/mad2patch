# Building

The source is `src/mad2patch.c`, one C file. No libraries, no Windows SDK, no C runtime.

## What you need
Linux with LLVM: `clang`, `lld-link`, `llvm-rc` and `llvm-dlltool`.

- Arch: `sudo pacman -S clang lld llvm`
- Debian/Ubuntu: `sudo apt install clang lld llvm` (you may have to link the versioned names, like `lld-link-18`, to the plain ones)
- Windows: the same inside WSL

## Build
```
cd src
./build.sh
```
You get `src/mad2patch.dll` (the one for players) and `src/test/mad2patch.dll` (the same plus a scripted gamepad, logs and test switches, see [testing](testing.md)). `NOREL=1 ./build.sh` only builds the test one.

The same source and compiler always give the same file, byte for byte. Version 1.1 was built with clang and LLD 23.1.7. Another version of clang gives a slightly different file, that's fine.

## Files
| File | What |
|---|---|
| `mad2patch.c` | the fix. The comments say why each part is there, with addresses |
| `mad2patch.ini` | the text of the settings file, built into the DLL |
| `font.h` | the letters of the corner line, made by `font.py` from Noto Sans Bold |
| `version.rc` | the file's properties |
| `clang-format.txt` | the layout of the source |
| `test.h`, `lock.h`, `pace.h`, `feed.h`, `race.h`, `hang.h`, `heap.h`, `sprlog.h`, `loadt.h` | only for the test build |

## If you change something
- Every hook checks the first bytes of the function before touching it. If they're different, it leaves the function alone. Keep it that way, or another version of the game will crash.
- The DLL pins itself in memory. The game unloads its plugins when it closes and still calls hooked code after that.
- Close the game once with `WINEDEBUG=+seh` and look for "Unhandled page fault". That catches most mistakes that nobody notices while playing.
