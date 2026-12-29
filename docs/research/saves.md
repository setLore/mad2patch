# saves: freeze at saving, black photos, black screen after the start screen (reports 3, 6, 7; report 8, sound, went to `main`)

PROVEN = made it happen, SHOWN = read in the code, GUESS = not checked. Everything in Proton; nothing was seen on Windows.

## 1. Faults of the untouched game (real key presses, own prefix, no DLL)

| what is wrong on the PC | what the game does | run |
|---|---|---|
| Documents\Activision\Madagascar 2 cannot be written (Windows' "controlled folder access" does that to unknown programs) | PROVEN: New Game: "Saving... Do not switch off the power." for ever, also after pressing space or Return (out/ro0_after_key.png) | ro0 |
| user name with letters the system's language does not have | PROVEN: "Saving..." for ever, in every slot (Cyrillic, Polish L with stroke) | cyr0, luk0 |
| Documents on a network share (\\server\...) | PROVEN: "Saving..." for ever (space only makes it read the slots again) | unc0 |
| a save file of length 0 | PROVEN: never past the start screen, at every start: "Press Esc to begin" stays, no menu comes | empty0 |
| an autosave fails while playing (disk full, file read-only) | PROVEN: a red circle stays at the left edge (full0, rofile0). With every write forced to fail: after pause > Exit Story > Yes no level comes any more (x_1) | full0, rofile0, x_1 |
| Documents missing, not writable, or a FILE named Activision in it | PROVEN: the game does not start, no window | gone0, rodoc0, infile0 |

Report 3 ("stuck at saving data") fits the first three lines; that the reporters had one of these is a GUESS.
Report 7 (BLACK after the start screen) was NOT reproduced: the nearest is the empty save, where the scenery stays without a menu.
Why (SHOWN): the scripts wait for a state (0 or "corrupt") that never comes after any other error. And igCore 0x72e30 takes every error of GetOverlappedResult for "not finished yet": that
file item blocks all behind it for good. Files of length 0 can arise because saving first cuts the file to 0 and then writes it (power cut, game killed in between: GUESS).

## 2. Changes (diffs against base2, apply in this order; `diffs.sh` makes and checks them)

**change1-saves.diff** (45568 -> 46592 bytes): the way out.
- late(), hook on igWin32StorageDevice::update: an error is reported as an error.
- saving(), hook on System::tickSaveGame: an error state that rests for 1 s is tried twice more; then "done" after saving or deleting, and after loading the game's own, translated question
  ("Game data is corrupt ... Continue without saving / Delete"). No new text. It touches no file by itself; the retry writes the same save again.
- As long as no error state rests for 60 steps it only reads a number. Found by exported names plus a check of the bytes, which are the same in the Russian/Polish/Czech files.
- PROVEN: read-only folder: and network share: question after 3-4 s, Return, New Game, level menu (out/folders.png, rows 1 and 4). Exit Story after a failed autosave: without the way out no level comes, with it the title loads in 0.7 s (x_1.txt).

**change2-real-name.diff** (needs change 1; -> 47616 bytes): saves work with such a user name.
- Only after the original's open failed and only if the folder's name has a letter beyond ASCII: the same file again by its Unicode name (reading, writing, deleting).
- PROVEN with the build before last: Cyrillic and Polish name: save written in the right folder, read again, level menu; as shipped "Saving..." for ever (out/folders.png, rows 2 and 3).
- That run also showed a fault of the change: with the Polish name the empty slots were reported as "invalid path", and the scripts then made a save in all four slots. Corrected (an empty slot is "missing", as in any folder).

**change3-photos.diff** (independent of 1 and 2, no bytes more; international build only, the other one copies the picture before it is shown and is not affected).
- As shipped captureImage shows the picture first and copies the back buffer after it; by Microsoft's documentation its contents are undefined then (D3DSWAPEFFECT_DISCARD).
  Now the scene is only ended there, the copy is taken, then the picture is finished and shown as always; so our corner line cannot be in the photo either.
- PROVEN (out/photos.png, back buffer painted pink after Present, which stands for "undefined"): as shipped the photo is all pink, fixed it is the game's picture, in the window and with Windowed=0.
  Our corner line is in the photo without the change and not with it (out/corner.png). Without the painting the photo is fine in Proton: that the black photos on Windows come from this is a GUESS that fits.

## 3. "Can a player end up with two saves, or see an old one?"

With the first version of change 2 (saves go to LocalAppData when Documents refuses them): YES, it cannot be ruled out, so it is thrown out. Two ways, both by reading:
Documents is blocked, the save goes to LocalAppData; later Documents is allowed and gets the next save; somebody deletes the file in Documents by hand for a fresh start: the old one is back.
Or the DLL is taken out: the game does not see that save and makes a second one. Moving or deleting would prevent it, and we never do that to a save. (Code: v/2_folder.c, never run.)
With change 2 as handed in: no. It is the same file in the same folder; there is one place only. As shipped stays: a second Windows user with the look-alike name (Lukasz) whose folder this one may write to.
What change 2 does not do: a blocked folder or a network share still cannot save. The player gets the question and plays on without saves.

## 4. Disproved, or no harm (untouched game)

- Damaged settings file: Config.xml of random bytes, length 0, cut in half, resolution 0x0: title and menu come up (out/b1.png).
- A path of 190 letters: saves and loads, same times as the healthy folder. A clip that cannot be opened for want of a codec: the clips are in the game's own packages, no system codec is used (SHOWN).

## 5. Open

- Black pictures at the end of runs (43 s) are the window closing, not a fault.
- Never run: impossible sizes in Config.xml, its folder read-only; Documents folder deleted, user name with an accent, a folder named save_game0, a save cut short; a window without focus.
- Russian/Polish/Czech: places and bytes compared, not run. Windows: nothing seen; there an empty file may fail at once instead of late (then change 1 answers with the question as well).
- "Continue without saving" does not stop the autosaves (as shipped): each one fails again, now without any harm to the menus.

