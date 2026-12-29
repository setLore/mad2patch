# windows: what is different on real Windows (review of campaign/src, 2026-12-28)

Nothing here was seen on real Windows. PROVEN = made to happen in Proton (test full screen 1280x720, hidden screen); SHOWN = exact code or documentation, not forced; GUESS = the rest.

## 1. Alt+Tab with Windowed=0 (subject 4): two faults of the original found, both fixed
The game's igWin32Window::setRenderDestinationSize (igDisplay 0x9300) is called for every WM_SIZE (dispatchEvent 0xb8e9): GetClientRect -> ctx->setRenderDestinationSize (igGfx 0x5f880, which calls Reset at once unless the device is lost) -> setViewport (client size).
In full screen this is superfluous: setVideoMode (0x9420) sets size, viewport, device and window itself, and setSize (0xb7a0) goes there too. It only does harm:
- **a) Small picture in the corner. PROVEN**, also with real scaling (LogPixels 144, program not told: DXVK with d3d9.dpiAware = False, and Wine's own Direct3D): after coming back WM_SIZE says 853x480 instead of 1280x720; the picture is drawn into that corner (DXVK) or zoomed and shifted (wined3d), until the resolution is changed.
  A player sees this on every laptop with 125/150 % scaling (Windows tells a program that does not know about scaling the smaller size; Microsoft, "High DPI").
- **b) Crash. PROVEN** (a WM_SIZE posted while the device works, with the scaled size): Reset inside the message with 853x480 -> D3DERR_NOTAVAILABLE -> the game's buffers are already released -> the menu's layout, called next in the same message, locks one of them: c0000005 at igGfx 0x129ae (igVertexArray::platformLock, null buffer).
  With the right size (100 %) the same message only costs a second Reset, in the middle of a message. PROVEN harmless in DXVK; Wine's developers, on real Windows: "changing focus during resets and resetting during focus change events causes the application to crash with an invalid memory access" (wined3d/swapchain.c, 1978).
  Does Windows send WM_SIZE that late? SHOWN by Wine's tests, which were run on Windows: at SC_RESTORE Direct3D restores the window and the game's window procedure does get WM_SIZE(SIZE_RESTORED). Whether that comes before or after the game's Reset depends on the moment (the Reset switches the screen's mode, so there is time enough): GUESS.
  This fits a player's report ("cannot be brought back"), and the memory of "some Proton versions" (a window manager that names another size for a moment does the same). GUESS until tried on Windows.
- Logic: lockrun with MAD2WIN=0 (so that the changed code runs), STEPS=1500, against the original at 60: Waterhole, MartyRace: the same at 30, 240 and mixed. DrMelman, IslandFever: the same (finished 01:38, read by main).
- **What change.diff does** (only Windowed=0): 1. in full screen WM_SIZE leaves device and viewport alone, only the mouse is kept in the window as before; 2. SetProcessDPIAware, as already done and confirmed on Windows for Windowed=1; 3. restart(): a Reset in full screen takes the size asked for last,
  also if that was while the device was lost (the options menu's "Revert in 14 seconds" while one is away; the original forgets it, and without 1. WM_SIZE sometimes hid that).
- Checked, before / after (scripts `alt.sh`, `third.sh` ... `fifth.sh`; pictures looked at; at every Reset destination = viewport = device size):
  | case | without | with |
  |---|---|---|
  | Alt+Tab, 150 % scaling really set in Wine, DXVK / wined3d | small in the corner / zoomed and shifted | full picture / full picture |
  | the same simulated (GetClientRect), DXVK, wined3d; also RoP_MusicalChairs, DrMelman | small in the corner | full picture |
  | WM_SIZE while the device works, scaled size | crash igGfx 0x129ae | nothing happens |
  | Alt+Tab with the first 8 Resets refused | comes back | comes back |
  | another resolution in full screen (800x600), Alt+Tab there, back to 1280x720; the real options menu up to "Keep new settings?" | right | the same pictures |
  | resolution changed while the device is lost | the old one comes back (run 01:21, looked at by main) | the new resolution, right |
  | very first start (nothing saved), Alt+Tab | right too (run 01:21) | right |
  | minimized for 1.5 s and restored, device kept / lost | - | right / right (run 01:42, looked at by main) |
- Not caused by the change: a dark shape at the lower left in one picture is the game's own way of closing the life display (filmed without the change).
- Not the cause of the fault, PROVEN: the game releases everything before Reset (references counted on back buffer, depth surface, target 0; Reset accepted by wined3d, which refuses like Windows if anything is left). A Reset refused 8 times in a row: tried again every 0.2 s, no crash, comes back. main's restart() ("lost" after a refusal) is right: Microsoft, "Lost Devices": any failed Reset puts the device into the lost state.

## 2. Full screen takes the first refresh rate in the list
SHOWN: igDxDevice::setDeviceParameters (igGfx 0x5fc35) takes the first mode with that size and format, whatever its rate; the desktop's rate (device +0xa4) only if the size is missing. Windows usually lists low rates first (GUESS), so a 144 Hz screen can run at 60 or less. Only with Windowed=0, as shipped.
A fix in setup() alone would make something else worse: a change of the resolution in full screen writes only width and height (0x5f880) and keeps the rate (+0x48; seen in the log). A size that lacks the rate is refused, again and again: black. The rate has to be chosen per size in restart() too, after the lines of change.diff.

## 4. Checked and fine
**Direct3D 9.** overlay()/rectangles() run inside BeginScene/EndScene (endDraw 0x5f6c0 calls EndScene after our hook), which DrawPrimitiveUP needs; ColorFill has no such rule. All calls recorded in the state blocks may be recorded. The device is made with flags 0x82 (FPU_PRESERVE, mixed vertex processing), PROVEN.
x87: control word 0x27f before and after creation and every Reset, PROVEN; with FPU_PRESERVE Windows must leave it alone too, and our code uses SSE2. (So the question of a pure device does not arise.) State blocks are freed before every Reset by release(); the texture is managed and may stay.
SetRenderTarget resets the viewport: the saved state is put back after it. D3DPRESENT_INTERVAL_IMMEDIATE is always allowed, in a window and in full screen. Reset with an explicit size in a window (restart()): allowed.
**copy_screen() (new in main):** StretchRect render target -> render target texture of the same size and format, no filter, no multisampling: allowed with every driver level, also inside a scene (the ban is only for depth surfaces). If refused, the old way runs. References as in the original.
**New vector code (palette(), copy(), axes()):** all accesses to the game's memory are unaligned ones, so it does not matter that Windows' heap gives other addresses than Proton's; the 77 aligned accesses to the stack are all in functions that align the stack themselves (checked in the release DLL).
**Creation while the device is lost** returns success with dummies (Microsoft), so `refused` cannot get stuck by that.
**Window.** watch() uses window minus client size, so the invisible borders of Windows 10/11 cancel out; at most 20 tries. Popup as large as the screen: the taskbar goes behind, confirmed on Windows. ClipCursor is set again after Alt+Tab (hold()). Styles are followed by SWP_FRAMECHANGED as required.
SetProcessDPIAware in DllMain: before the first window, as required; confirmed on Windows at 150 %. Not nice (USER32 call under the loader lock, Microsoft advises against it) but cannot come later: Mad2.exe asks for the screen's size first; USER32 is loaded and ready by then.
**Time.** Without the high resolution timer (Windows 7, 8.1, 10 before 1803) sleeping is up to 1 ms late, which `slack` covers by spinning. Worst case, only if the timer is refused and timeBeginPeriod is ignored (Windows 11 does that for a covered or minimized window): ~64 pictures/s while nobody sees them; the game goes on at its normal speed. No crash, no freeze.
**FlushInstructionCache, VirtualProtect 0x40** for a moment on code pages: allowed; Mad2.exe has no Control Flow Guard (header flags 0).

## 5. Right by luck, but left alone
- hook() writes the 5 bytes of its jump in several steps, while eight worker threads of the game (igCore 0x73260) already exist (PROVEN: listed in DllMain). One that entered the same function in those few nanoseconds would crash. Not seen in any run; the main thread is loading DLLs just then and has
  no work for them (GUESS). It matters a little more since igCore's setString is hooked, which any thread may call. If somebody touches hook() anyway: put the old 8 bytes with the jump in front into an s64 and store it with `__atomic_store_n((s64 *)f, v, __ATOMIC_SEQ_CST)`; the rest of the old bytes is never reached. Alone not worth a change.
- The stubs stay writable + executable: works, looks bad to a scanner, no proof that changing it helps.
- If the mouse is freed by something else while the game stays in front (UAC window, another program), it is only caught again when the pointer is hidden the next time.
- Two monitors with different scaling: Windows stretches the window on the second one. Sizes come from the first monitor only.

## 6. Open
- Several monitors, Windows 7/8.1, HDR and "full screen optimisations" were not tested anywhere.
