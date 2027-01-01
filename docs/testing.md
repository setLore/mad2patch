# How it was tested

## Comparing with the original, step by step
The strongest test. The test build runs the game on its own clock. Random numbers, sound and the gamepad go by steps, and a test player does the same things in every run: runs, jumps, reaches goals, falls, pauses, changes levels. After each step it writes down every script value, the state and place of every character, and the camera. A run at 240, 30 or wildly mixed fps must then match "one step, one picture", which is the original at 60 fps.

`python3 fps/lockrun.py LEVEL` does it. It must say `same`.

It doesn't cover the frame limit, the mouse and loading times. Those need runs in real time.

## Results
The full round takes a few hours and was done shortly before version 1.0. The changes since then are small (the start of the DLL, one fix taken out in 1.2, the language in 1.3) and got a shorter test.

| Test | Result |
|---|---|
| All 45 levels step by step, at 240, 30 and mixed fps | same, apart from the noise below |
| All 45 levels in real time, at 240 and 30 fps | 60 steps per second, no crash |
| All 43 levels one after the other in one session, at 240 and 30 fps | no crash |
| Two runs of 90 minutes with random input | no crash, 215 level changes, memory 263 to 288 MB |
| Fast loading: 300 reads, 2.6 GB, compared with the files | every byte right |
| English, Russian, Polish, Czech: start and close | fine |
| Language: 9 mixes of version, registry and ini | right text each time, no crash |
| Landing boosts at 240 fps, four rounds together | 17 of 119 landings (14 %). The original at 60 fps: 11 % |

### Differences that aren't any
- Four timers in the credits and the diving menu. They also differ between two runs of the original.
- Golf save files, if the run ends in the middle of the autosave.
- "copies differ": temporary script objects.
- Water in the first pictures after a camera cut.

## Running the tests yourself
You don't need any of this to build or use the DLL. The scripts in `tests/` are the real ones, but they were written for one PC, so you will have to change some things.

They need Linux, Python 3 with Pillow and numpy, KWin (for a hidden screen), PipeWire, ffmpeg and Proton. `tests/tools/run.sh` has the paths to Proton (`PROTON=`) and the Steam runtime (`RUNTIME=`).

Set up inside `tests/`:
```
tests/
  test-hook/       a copy of the game
  test-hook-c/     another copy (two tests can run side by side)
  test-prefix/     a Proton prefix, made at the first start
  test-prefix-c/   another one
  game-original/   a copy that stays untouched
  logs/            results
  fps/test/        put src/test/mad2patch.dll here
```
Then for example, from `tests/`:
```
python3 fps/slot.py --as=me --both python3 fps/lockrun.py Waterhole MartyRace
```
Every test goes through `slot.py`, which never lets more than two games run at once. More can overload the PC.

| Script | What |
|---|---|
| `fps/lockrun.py` | step by step against the original |
| `fps/levels.py`, `fps/tour.py` | all levels, each fresh / one after the other |
| `fps/exits.py` | pause, Exit Story |
| `fps/monkey.py` | random play |
| `fps/landings.py`, `fps/boosts.sh` | counts landing boosts |
| `fps/run_test.py` | one run by hand, with a scripted gamepad and pictures |
| `campaign/final.sh`, `campaign/camp.sh` | the whole round |
| `campaign/bytes.py`, `show.py`, `anat.py` | the fast loading |
| `campaign/ini.sh`, `note.sh` | the settings file, the crash file |
| `campaign/push.sh`, `free.sh`, `slid.sh`, `snd.py` | force one of the bugs |
| `tools/iga.py` | unpacks the game's archives |
| `tools/gamedis.py`, `tools/exedis.py` | disassembly with names |
| `tools/versions.py`, `tools/find_places.py` | compare versions of the game |

`fps/test-save` (a save file for the tests) isn't included. The switches of the test build (`MAD2...`) are explained at the top of `src/test.h` and the other test headers.

`tests/research-tools/` has the small scripts used for single questions, sorted like the [research notes](research/README.md). Take them as examples, they won't all run as they are.
