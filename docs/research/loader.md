# loader: what the game's threads share while a level is loaded or cleared away

T1 = main thread, T_load = the loading thread (Mad2.exe 0x4015f0).

## 1. Findings with a diff

### A. An archive's list of work: counted before it is written (crash igCore 0x40923)
- igObjectList::append (igCore 0x5fd57) raises the count, then writes the entry. T_load appends without a lock (addWork 0x40d10), T1 goes through the list with every step and picture (0x4ba00 -> 0x408c0). PROVEN by reading, and forced
  by `threads`: a pause of 2 ms between the two instructions crashes at that address in the first loading, with the two swapped there is no crash (swarm/threads/REPORT.md, B).
- Fix: work() swaps the two instructions for good: 8 bytes, written in one go, only if the original bytes are there, place found by the exported name. It holds for every igObjectList of the game.
- A player would see: a rare crash while a level loads.
- Tested: tours with work() in the build: no fps limit 12 of 12 levels, 240 fps 10 of 12 in each of three (60 s were over; no freeze file), no crash. NOT tested: the forced pause with work() itself off and on. race.h can do it now (in change1): `MAD2PUSH=2000:0` with `MAD2WORK=0` and `1`, commands in bookB.sh.

### B. NOT proven as a fault: the table of named objects (igObjectHandleManager) has no lock, a precaution at most
- PROVEN: its functions ask for a lock at +0x28, but the game never makes one (setLockOnOperation 0x5fb20 has no caller; +0x28 was 0 in every load without the fix). By reading: while the table is built anew (0x1b160) nothing is found in it.
- **The forced run shows nothing, neither without nor with the lock.** The loading thread was to rebuild the table at every 8th name and wait up to 30 ms for a look-up by T1 (tour 240, PARTS=2: 12 loads without, 11 with). T1 made 0 calls in
  that window in all 23 loads, so there was 0 times a wrong answer in both, no meeting, no crash. The run did not record the rebuilds themselves. With the lock in place nothing hung either; it was never waited for in that window.
- CORRECTION: I had noted as PROVEN that T1 uses the table during loads (1 in, 3 out, 4 to 13 looked up). That was a fault of my watch (it did not know the main thread at first, so "loading" stayed on for ever). Those numbers are void.
- Still possible: T_load makes as many calls again after it has closed its file (13 to 264, probably taking the names out), and T1 made 3 to 51 calls in the same second. Whether at the same time was not measured; the forced run did not cover it.
- Fix, if wanted: share_names() puts a counting lock of ours at +0x28 (the engine's own kind would hang when the same thread comes back). No fault is shown that it would cure.
- Can the lock be held while another one is wanted? Yes. Inside it memory is taken and given back (locks of the memory pools), and an object may be destroyed, whose destructor may want anything. The other way round, the file system's lock is
  held while objects are released, and release (0x5d0e0) comes to the table if the object has a name and only the table still holds it. A deadlock needs both at once. Holders of a memory pool's or the string pool's lock never come to the table,
  and the file system's own requests and lists have no names, so I found no circle (order.py, call graph of igCore). But calls through function tables are not in that graph, so this is SHOWN, not PROVEN. Therefore the wait has an end: after 1000 tries
  (1 to 15 s, depending on the PC's clock) the thread goes on without the lock, as the original does. The worst case is a pause, not a freeze.

## 2. Disproved
- **The lost entry in _workQueue (waiting for ever, the theory for player report 2)**: cannot happen in the shipped game. Only packed files go through that list, and in all archives of all four versions only level.bld and LANG.pak are packed. In
  the tours T_load alone put in and took out every entry, one at a time. T1 does so only for the very first file, before there is a T_load; FMOD's threads never. blockUntilComplete (0x437f0) takes the lock before it looks. Report 2 has another cause.
- **The graphics device used by T_load**: not in 33 loads (PARTS=1 and 2; the 23 of PARTS=2 with the corrected watch): 0 textures made, 0 device functions called. Other levels not watched.
- **Reading from an archive that is closed already**: never seen in any tour. FMOD's only stream is the music, a loose file, closed about 200 ms before.

## 3. Who shares what
| what | who, while a level loads | lock | verdict |
|---|---|---|---|
| archive's list of work | T_load changes it, T1 reads it | only on T1's side | fault A |
| named objects | T_load; T1 not seen in the window watched | none | B: no fault shown |
| list of open archives (igFileContext +8) | T1 and T_load change it (never at the same time), T1, T_load and FMOD's thread read it | none | appending closed by A, taking out open (4) |
| state of a file request | all | file system's lock | fine: amount read is written before the state (0x72e73/0x72e7a, 0x68945/0x68972) |
| scheduler, storage device | all | file system's lock | fine (reading) |
| stopAll 0x4b6e0 while T_load reads | T1 when quitting | same lock, held for the whole read | fine but for about 100 ns between two reads of an archive's head, at worst a crash while closing |
| 5 memory pools of the context | all | one each | fine (seen at run time) |
| string pool | all | 0x19df88 | fine |
| memory handles, reference counts | all | atomic | fine |
| types by name (findType 0x56460) | T_load reads | none | fine as long as no type is registered after the start (not checked) |
| job manager, semaphores | workers | own | fine (reading) |
| static data written per loaded object | T_load | none | only StringInfo::_stringPtr and igLightAttr's index pool (igAttrs 0x9067c): one loader at a time, no fault seen |

## 4. Open
- List of open archives: close (0x39a30) gives back the archive's name first and takes the archive out of the list last. A thread that opens a file at that moment (getArchive 0x4b120) can read a name that is gone. By reading only: never forced,
  never seen. A fix is written (not-tested-archives.diff), but was never run.
- Closing the window or quitting in the middle of a load: only read (Mad2.exe 0x4035bd waits for T_load), not tried. `MAD2SHUT=n:ms` in load.h does it, commands in bookB.sh.
- At every level change the game itself reports MenuManager.ai and ControllerManager.ai "still has 3 refs" just before their memory is given back (0x401db2). If anyone uses them afterwards, mem's heap tours would show it.
- Not looked at: blocks of a closed archive left in the cache (0x3d590), two unpacking jobs at once (0x37ab0), the graphics watch on the other levels.
