# threads: crashes, freezes, races

All addresses are offsets in the DLL. T1 = main thread, T2 = SoundRTLib's own thread (0x16e0). PROVEN = made to happen or measured, SHOWN = exact instructions, not forced, GUESS = estimate.

## 1. Findings, most important first

### A. One hole was left in the sound fix: Sound::release on T2 (PROVEN by forcing, very rare in play) (fixed)
T2 stops every stream (that is handed over to T1) and then releases it (that is not). FMOD's Sound::release (0x531e0) calls 0x50420 twice, "stop everything that plays this sound". It walks the list of playing channels
(0x505fc..0x50651) and holds only the mixer's lock (SystemI +0x113c), which T1 does not take when it moves channels between the lists (playSound 0x56ba0, stop 0x1ea00, end of a sound 0x1bc20).
If T1 takes out exactly the channel T2 has noted as the next one, T2 goes on through the list of free channels, whose end it does not know: for ever, holding the mixer's lock. T1 stands still at its next playSound.
- Player: freeze for good, sound gone, only the Task Manager helps. Any time a music or voice stream ends.
- Forced (`MAD2FREE=4:200:2`: T1 makes 4 short sounds a step, another thread releases them, 200 us pause between reading the next channel and going there): without the fix (`MAD2QUIET=0`) frozen after 5 to 6 s, 3 of 3 runs. Thread list of the
  first: T1 waits for that lock in playSound, called from SoundRTLib 0x251c; the other thread is in the walk. With the fix 2 of 2 runs to the end, 4928 and 4864 sounds released.
- How often in play: with no added pause 26150 releases next to 3270 plays gave no freeze, with 20 us 3951 releases neither. GUESS from the length of the window (some ns per channel): about one in a million streams. So it is not the crash people complain about, but it is a complete freeze and the fix is small.
- Fix: `silence()`, a hook on 0x50420, uses the gate that is there already (T2: alone_in, T1: main_in). `stop()` gets one line, because a stop from inside that walk must not wait for T1 (T1 waits for T2 then: 50-100 ms).
  T2 holds no FMOD lock when it waits there (the three callers 0x557c0, 0x54150, 0x58840 take theirs later), so no new deadlock.
- With it, everything that changes or walks that list and is used by the game is behind the gate: update, playSound, stop, release. Other functions that walk it (playDSP, setReverbProperties 0x61580, SoundGroup 0x59140/0x59160, getChannelsPlaying 0x56370) are not called by the game.

### B. A crash while loading that is in the game itself (PROVEN by forcing, practically never by itself) (fixed later)
The loading thread (Mad2.exe 0x4015f0) puts requests for packed files into igArchive's list of work (igCore 0x40e20) without a lock; T1 looks into that list twice per picture (igFileContext::update -> 0x408c0), under a lock the loading
thread does not take. igObjectList::append (0x5fd57) first raises the number of entries, then writes the entry. In between T1 takes an empty one: crash igCore 0x40923, reading 0x14.
- Forced (`MAD2PUSH=2000:0`, 2 ms pause between the two writes): crash at exactly that address in the first loading. With the two writes swapped (`MAD2PUSH=2000:1`) none.
- How often: 19 such requests per level, T1 looks 496 times a second at 240 fps. The window measured with the same two instructions on two cores (`w.c`, 970 000 pushes) is at most 0.1 ns, not above the noise. That is one crash in about a million loadings on this processor.
- The fix would be 6 bytes (the two instructions the other way round: `89 1c b8 89 56 08`). Not worth a patch in my opinion; the text is here in case such a report (igCore 0x40923) ever comes in.
- The same kind of list in the disk scheduler (0x4fa70, 0x4bb70) has a lock of its own. (The recomp's crash there came from ignoring that lock.)

## 2. The questions

**Threads** (priority against normal, measured in MartyRace): main 0; SoundRTLib T2 +1; FMOD mixer 15 (time critical), stream +2, async open +1, file +1; igCore 7 workers + 1 (0x43030, 0x4ed10) 0, used for unpacking while loading; Havok link +1, idle;
Mad2.exe's loading thread 0x4015f0 only while loading. The rest belongs to Windows/DXVK.
T2 calls exactly two FMOD functions: Channel::stop and Sound::release. All others (setPaused, setVolume, getPosition, isPlaying, getOpenState, createSound/createStream, update, playSound) are called on T1 only. The game uses no FMOD events, reverb or groups.

**Pairs that touch the same FMOD data at the same time**

| T2 | T1 | kept apart by |
|---|---|---|
| Channel::stop | update, playSound, stop | the DLL (hand-over, gate) |
| Sound::release: walk 0x50420 | update, playSound, stop | **nothing until now: A** |
| Channel::stop by itself (T1 busy) | Sound::release of effects at a level change (same walk) | **nothing until now** (SHOWN), closed by A's fix too |
| Sound::release: the rest | createSound, createStream, update | FMOD (0x169030, SystemI +0x986c, +0x113c, +0x95f4) |
| Sound::release | getOpenState, setVolume, getPosition ... | nothing needed: T1 only asks about sounds and channels it still holds |
| any | FMOD's mixer, stream, async threads | FMOD; they never enter the walk or stop (0x555b0 asks for the main thread first) |

The game's file functions for streams (SoundRTLib 0x1860, 0x1a10, 0x1b60, 0x1bf0) take the engine's file lock: fine.

**Our own locking.** claim() with Sleep(0) cannot hang on one core: since Windows Server 2003 Sleep(0) gives way to every ready thread, also to one of lower priority (Microsoft's documentation of Sleep); only XP does not. Leave it.
Run on one core (`taskset`) with stalls, stops and releases forced: 31 s, no hang. Longest waits: T2 0.1 s (T1 not seen) + 0.5 s + 0.5 s; T1 20 ms per update (then left out), 50 ms per stop, play, asked(). T2 holds no FMOD lock in any of its waits, so the two cannot wait for each other for good.
handleSwitchLevel (T1 waits until T2 has taken the last stream) took 38 us in two level changes.

**When the hooks are installed** (measured): in DllMain there are only the main thread and igCore's 8 idle workers. T2, FMOD's threads and the loading thread start later. The one late hook (cast_update, from tick()) is on a function only T1 calls. Fine.

**Kept pointers.** shown[], cam.obj, seen.obj: only compared, never followed; an address used again costs one blended tick at most. put[]: used within one drawFrame; objects are only taken out of the scene after it (advanceTraverseState). cast, game_win, level_message, white:
objects or variables that live as long as the main loop. ask.ch: FMOD's channels stay until FMOD is closed. tex/decl/was/ours: own references; the state blocks go before every reset; tex and decl keep the old device alive, so a new device cannot have its address. All fine (read, not forced).

**Closing, minimizing, dragging.** Window closed with music playing, 5 times (2 levels, with and without the DLL's sound hooks): ended after 0.2-0.3 s, no crash. T2 was done 117-185 ms before FMOD was closed. Exit Story from 2 levels: T2's release began 100 and 134 ms before the level's archives were closed (a release took 0.7-12 ms in the closing runs).
Dragging (T1 stands still inside Windows, outside FMOD) is the same as a stall: five times 3 s, with stops and releases by other threads meanwhile (`MAD2STALL=3000:3000:1500 MAD2RACE=250:100 MAD2FREE=1:0:1`): went on every time, 12 stops done by T2 itself, 913 releases, no crash.
Not run: minimizing, focus loss (earlier tests of the project cover them).

**Graphics.** The device is made for one thread only (`Gfx/@multiThreaded` is not set). Watched all its functions from the first picture on: loading and play 7.9 million calls by T1, none by another thread; Exit Story and title none by another thread either (T1's not counted there).

## 3. Checked and fine, one line each
- Reference counts are atomic, memory pools and string pool are locked (default flag 4, read back in the running game), igObjectHandleManager takes its lock in get/add/getHandle.
- Jobs for unpacking: queue with semaphores and a critical section; "finished" is reported by the last instruction that touches the job.
- igFileContext::update, which pass() calls once more, only tries the lock: safe.
- Cost of the fix in a normal run: T1 waited 0 times at the gate in 20 s.

## 4. Tests of the changed DLL
Step by step against the original at 60 (`lockrun.py`, seed 3, 1500 steps): Waterhole, MartyRace, Morts_Adventure, VolcanoRave, Dam_Busters at 30, 240 and mixed fps: "same" in all 15 runs. The release build was started once (MartyRace, 25 s, picture fine).
Forced: releases + stops + stalls together (`MAD2FREE=4:20:2 MAD2RACE=3:7 MAD2STALL=92:106:6`) on all cores and on one: 5308 and 5045 releases, 343 and 342 stops handed over, 158 and 171 done by T2 itself, no crash, no hang.

## 5. Open
- Nothing here was seen on Windows; thread priorities have no effect in Proton.
- T1 and the loading thread share more of the engine than the parts listed (igIGZLoader, igObjectDirectory, igMetaObject): not read completely.
- The list of open archives (igFileContext +0x8) is changed by T1 and the loading thread without the lock FMOD's file thread holds while it searches it (igCore 0x4b120, 0x523f0). SHOWN, some ns a few times per level change; not forced, not fixed.
