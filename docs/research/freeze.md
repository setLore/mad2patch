# freeze: random freezes and crashes of the original (reports 1, 2, 4, 5)
Addresses are RVAs.

## 1. Candidate: a scene's animation buffer freed while it is still being read
**NOT PROVEN. The test did not show the fault, so it was not changed.**
- SHOWN by reading: when a scene ends, the main thread (havokLinkCommonLib 0x1f90) hands the current read of each streamed animation to a thread of that DLL (0x1a20) without asking whether it is over. That thread closes the file (0x1aba) and frees the buffer (0x1aeb).
  For a file in an archive the close counts as done at once (igCore 0x40d5d), so a read still running would write into freed memory.
- PROVEN: the game does close streams with a read still open. Run q1, disk NOT slowed: 2 of 23 closes, both in the same millisecond in which the read was begun (state 0 = not started yet).
- NOT seen: the write itself. q1 cannot show it (its closing thread was held on purpose). In the runs as shipped no close met a running read: a2 0 of 55, a4 0 of 9, and none of the 55 buffers watched for 1.5 s was written into.
  So a2 against a3 is no before/after proof: both show 0.
- Candidate: that thread waits (file update + Sleep(1)) until the item is done, then goes on as shipped. The main thread does not wait for it.
- Longest wait of that thread: 30 ms (disk slowed to 40 ms, 2 waits), 103 ms (200 ms, 1 wait). All 3 waits were for the OPENING of a file, not for a read. As shipped such a file is closed before it is open; whether that does harm was not checked.
- Longest time between two game steps: 1.60 s as shipped, 1.67 s with the candidate (40 ms); 1.50 s and 1.46 s (200 ms). So the pauses are there without it too; their cause was not looked at.
- Quit, PROVEN once (q1, a wait that never ends, window closed while the thread was in it): the game's own quit code had the thread ended after 0.7 ms. The main thread clears the list (0x1cb6) before it waits (0x1cf0), and the wait stops at that.
- Missing proof: as shipped (MAD2PIECE=0 MAD2ANIM=2) with the skip placed right after a read was begun, instead of at random; then the same with the candidate.

## 2. The freeze with the music going on (reports 1 and 2): SHOWN by reading, NOT PROVEN
- FMOD's Channel::stop 0x1ea00 / end 0x1bc20 moves a channel from the playing list (system+0x150) to the free list (+0x308) in 0x4150 without a lock. SoundRTLib's own thread does that when a dialogue or music stream ends.
  If it takes the channel that the main thread has just noted as "next" in FMOD's update (walk 0x4e390), the main thread walks round the free list for ever. It holds no lock, so the stream and mixer threads go on: music plays, the window is dead. That is report 2 word for word.
- **My runs w_orig / w_walk / w_dll do not prove this.** They hung in none of the three cases, the original included, because the race was never hit: 0 channels taken away in the walk in each run (about 14 to 20 stops per run, the main thread held for only 0.3 ms). They say nothing for or against walk().
- Missing proof, about 4 minutes in one booking (the tools are built, this combination was never run): `go.py 50` with NOTOUR=1 MAD2STORM=100:0 MAD2HOLD=3000 and FIRST=Waterhole, three cases: ORIG TICK=0 | MAD2STOP=0 MAD2GATE=0 MAD2QUIET=0 | no switch. Expected: endless walk or crash 0x15b78 | no hang | nothing taken away.
- Why it should be frequent on many cores (SHOWN by reading, not measured; st_o60/st_o240 were cancelled): Mad2.exe 0x403480 runs the scripts, which give the sound thread its order, and directly after it 0x4034a6 runs FMOD's update. With a free core the sound thread (above normal priority) wakes up
  exactly during that update. On one core it runs first and is finished before the update starts. That fits the players' advice (fewer cores, SMT off, or sound off).
- What base2 has against it, by reading complete: every walk over the playing list is covered. 0x4e390 (stop hand-over, gate, walk), 0x50420 in Sound::release (silence), 0x50680 ChannelGroup stop (main thread only), 0x61580/0x616e0 setReverb (no stop inside). playSound 0x4ef60 takes from the free list without a lock: covered by the gate.
- The comment above walk() names the wrong cause: no DLL of the game sets a channel callback (all imports checked), so no "answer to sound ended" can stop the next channel. It is always the sound thread. Text to use: "The game's sound thread can stop that next one at the same moment".

## 3. For loader / saves (SHOWN, needs a read error)
- igCore updateTasks 0x40630: if an item is no longer "active", or a raw read fails (0x4087d), its job and blocks are marked free although a worker may still be writing into them.

## Checked and fine
- Job manager for 1 to 64 processors: workers = processors - 1, at least 1, a queue each, lists grow; no count goes wrong (reading).
- FMOD's locks: 75 s of the fixed game recorded, no two threads take locks in opposite order, no semaphore with two waiters, longest wait of the main thread 1.1 ms.
- Sound::release 0x54150: both loops are ended by FMOD's async and stream threads. handleSwitchLevel 0x2c50 waits only until the sound thread has taken its orders. Quit 0x17e0 spins until that thread has ended.
- Bink: 17 plain functions, no async ones, no endless wait. igMovie's lock is held for microseconds. Mad2.exe asks the loader and joins it only after its end. igGfx: only the known loop while the device is lost.
- Who frees a buffer under a running read: all importers of igFileContext::read checked, only havokLinkCommonLib (section 1).

## Runs (levels in random order, scenes skipped; no crash and no hang in any)
| run | switches | levels | scenes | A pressed | channels taken away in the walk |
|---|---|---|---|---|---|
| s1, 75 s | all fixes | 12 | 1 | 4 | 0 |
| w_orig, 75 s | original, 0.3 ms hold | 13 | 5 | 11 | 0 |
| w_walk, 75 s | only walk() of the sound fixes, 0.3 ms hold | 12 | 5 | 31 | 0 |
| w_dll, 75 s | all fixes, 0.3 ms hold | 13 | 4 | 8 | 0 |
| a2, 100 s | MAD2PIECE=0, disk 40 ms | 19 | 17 | 60 | not forced |
| a3, 100 s | candidate, disk 40 ms | 15 | 17 | 95 | not forced |
| q1, 40 s | wait without end, then quit | 7 | 7 | 23 | not forced |
| a4, 70 s | MAD2PIECE=0, disk 200 ms | 5 | 5 | 102 | not forced |
| a5, 70 s | candidate, disk 200 ms | 6 | 7 | 106 | not forced |

## Disproved
- "A callback stops the next channel" (see 2). "Too many job workers on many cores" as cause of report 1. FMOD lock order as cause (none seen, one run).

## Open, not done
- The forced proof for section 2. 12 and 32 simulated processors. Bink clips skipped at random. BraveNewWild scenes at random. Coarse Windows timers: only read (Sleep(1) lasts up to 15.6 ms outside clips, so the waiting loops are slower, none becomes endless).
- Section 1: neither the wrong write nor a crash was seen; that it is report 4 is a GUESS. Report 5 (high fps crashes) has no cause of its own from me.
