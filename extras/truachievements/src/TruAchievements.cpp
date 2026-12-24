// TruAchievements 0.8.37 - Local achievement parity for TRU PC (Steam 1.1, x86).
//
//
//
//
//
//
//
//
//
// 0.8.37 (script scanner latency / stale snapshot / redundant rescan fix):
//   - v0.8.35 moved script scans to a worker, but each family still made its
//     own whole-memory pass with nested signature loops (about 100 s per pass
//     on a loaded level), so the level snapshot went stale and chapter/speed
//     demon guards were patched after the player had moved on.
//   - v0.8.37 scans all enabled families in one pass over private writable
//     memory, prefiltered by one DWORD anchor per signature (per-pass bloom +
//     bucket list) with full masked-signature validation.  The worker runs one
//     combined pass per cycle; direct Update* calls still run their own family.
//   - Scan input carries a generation counter; passes that finish after an
//     obj/level change are discarded without patching and retried immediately.
//   - Per-family masks stop rescanning once expected targets are ready; chapter
//     scans stop when the level's finale signature(s) are found and use bounded
//     2 s/5 s retries while missing scripts may still be loading.
// 0.8.36 (hardest-difficulty achievement id 2 from the game's own finale check only):
//   - On PC the legacy difficulty float at 0x8ab648 stays 1.0f, so the poller's
//     end-game comparison with the hardest constant 0x84289c could never be
//     true and only logged a false "not earned" line.  The poller no longer
//     awards or rejects the hardest-difficulty achievement (id 2) on the l7_yggdrasil_end ->
//     l1_* transition; it keeps only the idempotent Arctic Sea id 46 fallback.
//   - Achievement id 2 is awarded only through the game's own Arctic
//     Sea finale script 18497: the chapter scanner un-gates its outer
//     corebase.f16 guard in memory and leaves the inner stickybool 0x12c
//     hardest-difficulty check live (achievement index 8 -> id 2 only while
//     the flag is set).  The game sets that flag for a HARD new game (script
//     121 f6) and clears it from its own tailoring menu close handlers when
//     the settings are not all hard (script 39 f2 / 262 f2).  The legacy
//     difficulty floats are logged read-only and never used for awards.
//
// 0.8.35 (script scans off the progress poller thread):
//   - The 250 ms read-only progress poller no longer runs the whole-process
//     in-memory script scans (chapter/speedrun/speed-demon/Swan/hint signature
//     search) inline.  A scan could hold the poller for tens of seconds, so a
//     treasure/relic pickup was detected only after the scan finished and the
//     counter/threshold achievements popped late.
//   - Those scans now run on a separate below-normal-priority worker thread fed
//     with the latest snapshot's progress object and level name; the poller
//     thread only takes snapshots every 250 ms and announces changes.
//
// 0.8.34 (custom toast sound from the player's own WAV file):
//   - Optional [Overlay] ToastSoundFile=... plays the player's own WAV file
//     for every live unlock toast instead of the game's chime. Empty (default)
//     keeps the 0.8.33 game-audio chime. Relative paths resolve from the game
//     folder (where the ASI lives), absolute paths are used as is; one file
//     covers all unlocks and is read once when the first sound plays.
//   - Supported WAV: PCM 8/16/24/32-bit integer or 32-bit IEEE float, mono or
//     stereo, 8-192 kHz, up to 30 s and 32 MB, plain or WAVE_FORMAT_EXTENSIBLE.
//     Converted in-process to 16-bit PCM and played through the existing WinMM
//     waveOut worker (channels are kept, no resampling). Missing/invalid files
//     log an error and fall back to the game chime; ToastSound=0 still mutes all
//     toast sound. Nothing is bundled: the file comes from the player's disk.
//
// 0.8.33 (unlock toast chime from the player's own game audio):
//   - Live unlock toasts play a short chime decoded at runtime from the
//     player's own DRMs (no audio is embedded or shipped): wave 4545
//     (mods\dlc2_checkpoint.drm) for the base title and Beneath the Ashes unlocks,
//     wave 926 for Lara's Shadow unlocks (mods\dlc2_checkpoint.drm first,
//     then mods\generalbank.drm's ui_checkpoint fallback). If wave 4545 is
//     unavailable, the base/Ash chime falls back to wave 926; if no usable
//     wave is present, toasts stay silent. [Overlay] ToastSound=1 controls
//     the chime (0 mutes it while toasts keep showing); silent baseline/load
//     awards never play it.
//   - Panel 0.8.33 polish: the footer note no longer says "Toast notifications
//     on live unlocks" (kept: earned state + UNAVAILABLE legend), and locked
//     achievement rows no longer append the current-save treasure/relic count
//     that is already shown on the CURRENT SAVE footer line.
//   - The PC wave sections are mono FMOD IMA ADPCM FSB4 payloads inside the
//     CDRM container. The plugin decompresses the DRM, finds the wave section
//     by type/id, decodes the IMA blocks in-process and plays the PCM through
//     WinMM waveOut on a short-lived thread.
//
// 0.8.32 (pad footer prompts without needing a pad button press):
//   - A controller reported by XInput is taken as the active prompt device as
//     soon as it connects, and buttons, triggers or any stick count as pad
//     activity. Passive mouse moves (including the game recentering its
//     cursor) no longer flip the footer back to keyboard prompts; actual keys,
//     mouse buttons and the wheel still do. If the last pad disconnects, the
//     footer falls back to keyboard prompts.
//   - TRU menu font glyphs are packed edge to edge in the atlas. Sampling
//     with a half-texel inset keeps linear filtering inside each glyph's
//     cell, so the next atlas glyph's left stroke no longer bleeds in as a
//     thin vertical bar beside letters such as 'o'.
//
// 0.8.31 (S3: panel blocks game input):
//   - Hooks PCCombinationInputDevice's combined input poll (0x483db0, vtable
//     0x844c54 slot +8). While the achievements panel is open, and until every
//     held key/button is released after closing it, the +0xc value field of the
//     16-byte input records returned to the game is zeroed (type, code and +8
//     timestamp are kept). The panel itself keeps polling raw input directly.
//
// 0.8.30 (T1: achievement texts read from the player's own Title Update):
//   - Names, descriptions, scores and icon ids are read at runtime from the
//     player's own Xbox 360 Title Update (XACH records + English XSTR table).
//     No official achievement names, descriptions or icon-id map are embedded.
//   - Without a usable Title Update the panel and toasts use our own short
//     fallback labels/descriptions. The TRU game font and larger UI sizes stay.
//
// 0.8.29 (TRU game font restored on the achievement panel):
//   - Panel text uses the TRU menu font loaded at runtime from the player's
//     own mods\generalbank.drm whenever it is available (not only the 46 px
//     title). The larger 0.8.27 drawn sizes and scrolling stay unchanged.
//   - TTF fonts built at exact drawn pixel sizes remain only as fallback when
//     the player's game font cannot be loaded.
//
// 0.8.28 (XInput polling/log cleanup):
//   - Connected pads are polled every frame; empty/errored slots are probed
//     only every 2 s instead of every frame. Back+Start, LB/RB and D-pad/stick
//     behavior is unchanged.
//   - Only connection changes are logged (connected/disconnected with the
//     XInput result). Per-button log lines and per-frame result spam are gone.
//
// 0.8.27 (readable UI at drawn font sizes, scrollable list, device-aware prompts):
//   - Text sizes raised (1080p: descriptions 22 px base / 24 px DLC, names 28/30,
//     headers/tabs 26, key prompt text 20, keycap labels 18). TTF fallback fonts
//     are built at the pixel size actually drawn for the current display scale
//     and rebuilt when that scale changes. The TRU menu font atlas is used at
//     its native 46 px cell (1080p title) and the Windows TTF fallbacks are used
//     at exact drawn sizes elsewhere, so a small atlas is never stretched.
//   - Long lists scroll inside a clipped viewport (mouse wheel via a WndProc
//     subclass, Up/Down, PageUp/PageDown, Home/End, pad D-pad/left stick) with
//     a scrollbar; row height grows with the text and the footer has separate
//     lines for progress, key prompts and the note.
//   - Footer prompts follow the last-used input device: keyboard shows Q/E or
//     Left/Right for tabs, Up/Down for scroll and the configured ToggleKey
//     name; pad shows LB/RB, Back+Start and D-pad only while PadCombo is on.
//
// 0.8.26 (packaged defaults and panel unavailable state):
//   - With Enabled=1, the Xbox-rule modes Dlc2SpeedRun, BaseSpeedDemon,
//     CombatProxy and ClimberProxy default to 2 (live award); source fallbacks
//     match the packaged ini. Enabled and Dlc2HintProxy fall back to off, and
//     SwanDiver / SwanDiverProxy stay off (PC-only proxy options).
//   - The panel marks unearned achievements that cannot be earned with the
//     current [Achievements] options: an amber UNAVAILABLE requirement badge
//     on the row, an unavailable count in the header and a footer legend.
//     Earned rows ignore availability, so persisted unlocks stay earned.
//
// 0.8.25 (default toggle key F1 + hotkeys only while game is foreground):
//   - Default ToggleKey is now F1 (VK_F1, 0x70) instead of F6, which clashes
//     with TruPhotoMode (#153). The footer keycap shows the configured key
//     name instead of a hard-coded label.
//   - Toggle key, controller Back+Start combo and tab keys (Q/E, arrows,
//     LB/RB) only act while the game process owns the foreground window;
//     edge state is still tracked while unfocused so refocusing with a key
//     held does not fire a spurious press.
//
// 0.8.24 (device-hook slot lifecycle, recursion guard, install locking):
//   - EndScene vt[42] re-hook now only wraps a pristine d3d9.dll entry, like
//     Reset vt[16]. A foreign hook sitting above ours is left alone, so two
//     plugins can no longer call each other until the stack overflows.
//   - The 8-slot device-vtable table no longer fills up: once full, the oldest
//     slot is reused round-robin. EndScene/Reset calls whose vtable mapping was
//     evicted fall back to the last original d3d9 targets.
//   - g_vtLock protects slot lookup/fill/eviction and vtable hook writes.
//     InstallDeviceHooks publishes the slot before writing vt[42]/vt[16], so a
//     concurrent Reset/EndScene finds a complete slot. Watchdog/Ensure and
//     HookReset/HookEndScene take the same lock (released before calling orig).
//
// 0.8.23 (startup crash fix with probe-device plugins):
//   - OverlayWatchdogThread no longer falls back to the last hooked device pointer. Plugins
//     such as TruShadowHD 0.19e create and release an 8x8 probe D3D9 device
//     at start-up; the old fallback passed that freed pointer to
//     EnsureDeviceSlotHooks and crashed (AV read at TruAchievements.asi+0xa88c).
//     Only the game's current device from PCDeviceManager is used, and it is
//     validated with IsBadReadPtr before the vtable is dereferenced.
//
// 0.8.22 (native-call detail buffer crash fix + swan double-award guard):
//   - Live v0.8.21: Kraken dive awarded swan-dive achievement 14 via the verified-spot
//     proxy, then the script's own native swan call (index 14 -> id 17) hit
//     OnAchievementCall and sprintf_s(detail[128], ...) aborted with
//     invalid_parameter (0xc0000409 subcode 5) because the long format string
//     did not fit.  detail is now 512 bytes and the format is short; all other
//     sprintf_s detail buffers were enlarged with ample margin.
//   - With SwanDiverProxy=1 (live) the verified distinct-spot count is the sole
//     source for 14/17/18: script native swan calls (indices 13..15) are logged
//     only, so one dive can no longer award two different swan IDs (e.g. 14 via
//     proxy and 17 from the script's own per-level count).  With proxy off the
//     native call still awards as before.
//
// 0.8.22 (Kraken swan dive start-trigger PC un-gate):
//   - v0.8.20 still required the Kraken success check's own dive_from_top
//     member to be nonzero, but on PC it stayed 0 even for real swan dives.
//     Root cause: Kraken's separate start triggerplane script (4715,
//     triggerplane_swandive_start) wraps its "dive from top" broadcast in the
//     same corebase.f16 op64 guard (code+0x1b0, old 0x64000014) that is false
//     on PC.  Without that message the success trigger's member (0x1c) can
//     never become true.  Ship/Cliff have no start script (their success
//     check listens for Diving directly), which is why they worked.
//   - The Kraken start script is now found by its own masked signature and
//     only its f16 guard (code+0x1b0) is patched to 0x64000000.  Its own
//     diving-check guard (code+0x194, 0x6400001c) stays intact, so the
//     "dive from top" message is only sent when Lara is really diving.
//
// 0.8.20 (Swan Diver false-positive fix):
//   - v0.8.19 SwanDiverProxy=1 bypassed the trigger script's own diving check
//     (patched the op64 arg at code+0x1b0) and counted the spot already at the
//     trigger callback entry.  Live 2026-12-22: a normal jump from a pole in
//     the Kraken room (op0c diving member 0) still unlocked swan-dive achievements 14/17.
//   - The diving check is no longer patched.  The f16 un-gate only lets the
//     original script run; a spot counts only when that script's own diving
//     member (op0c) is nonzero at the callback (op0c hook) or when the
//     stickybool setter is reached (which implies the diving guard passed).
//   - The .swan sidecar now stores verified spots only (format "swan2 <mask>");
//     a legacy mask file written by 0.8.9-0.8.19 is ignored (starts at 0).
//     With SwanDiverProxy=1 the verified distinct-spot count awards 14/17/18
//     (cross-level PC proxy); the script's own native calls are still awarded.
//     SwanDiver=1 probe mode logs but does not modify the sidecar or award.
//
// Note: 0.8.19 is the same code as the 2026-12-22 local chapter-fix build,
//   renumbered from 0.8.18 because the repo extra branch extras-truachievements
//   already uses "TruAchievements 0.8.18" for a different package (v0.8.17
//   logic with Enabled/Dlc2HintProxy defaults off; it does NOT include the
//   chapter finale f16 un-gate / prologue context fix).
// 0.8.19 (chapter award timing + Croft Manor expedition):
//   - Prologue/chapter finale scripts (native indices 0..7 -> ids 1, 40-46 and
//     Arctic's hardest-difficulty achievement index 8 -> id 2) are un-gated in memory:
//     scans loaded private heaps for 9 masked signatures of the real Xbox
//     award script functions and patches ONLY the op64 f16 (corebase.f16) guard
//     argument to 0.  The original script then calls its
//     achievement(index) stub at the exact in-game moment (level/chapter
//     finished) instead of waiting for the next level load / poller fallback.
//     The Arctic script 18497 is patched only at its outer f16 guard
//     (0x6400002d); the inner stickybool 0x12c (hardest-difficulty) check and
//     its op64 arg=0xd stay intact.
//   - Fixes Croft Manor Expedition (id 42): the real finale script 11393 awards
//     it regardless of level names, and the poller fallback now tracks a
//     prologue context (prologue-named l3_* levels count as Prologue only while
//     the main game has not started / no chapter 40-46 is persisted), so
//     l3_main_bedroom/l3_main_hall during the Croft Manor chapter are no longer
//     mistaken for the Prologue and l3_main_hall -> l4_trailstart awards 42.
//
// 0.8.17 (cleanup + Climber 21/22 probe/proxy):
//   - Removes the v0.8.14/0.8.15 CombatProbe raw event logging (CombatProbe ini
//     key, CombatProbeLog, objs/ev32/state/after dump lines).  CombatProxy=0/1/2
//     and its short "combat proxy #N" decision lines remain unchanged.
//   - Adds Climber 21/22 (chimney jumps) opt-in [Achievements] ClimberProxy=0/1/2
//     (0 off, 1 probe/dry-run log only, 2 live award).  PC tru.exe 0x75e350 is
//     the counterpart of the Xbox context-0x395 wall-kick handler 0x82460920:
//     when its context condition is true it increments [this+0x4ec] at 0x75e37f,
//     and 0x75e390 resets [this+0x4ec] to 0.  Thresholds are read from the PC
//     counterpart of Xbox bytes [[0x82f0b464]+0x50]+0x844/+0x845:
//     [[0xe7f094]+0x50]+0x844 (2 kicks -> id 21) and +0x845 (4 kicks -> id 22),
//     defaulting to 2/4.  Mode 1 logs only; mode 2 awards via MarkAchievement
//     when the wall-kick count reaches the threshold.
//
// 0.8.16 (combat achievement proxy, opt-in [Achievements] CombatProxy=0/1/2):
//   Mirrors the Xbox TU combat tracker 0x822f6a50 rules that PC tru.exe
//   compiled out, using the event semantics verified live with the v0.8.15
//   probe (log_v095_probe_run1_new.txt):
//   - hooks 0x63aaa0 (entry) and 0x63ab6b (after the score call 0x637590);
//   - kill gate = victim state+0x2c64 > 0 before the score call and <= 0
//     after (exact Xbox >0 -> <=0 crossing; state is the hit victim's own
//     state);
//   - Weapons 37/38: ev+0x34 == 0 and byte[ev+0x6e] != 0, count 1 -> 37,
//     10 -> 38 (master done flag);
//   - Grenadier 30/31: ev+0x34 != 0, [ev+0x34+0x11c] == 0x6b6d10 and the
//     Xbox [ret+0x28]==2 check ([inst+0x50]+0x44, or +0xb0 when
//     state[+0x54]&4), same object ptr + [obj+0x44] serial, count 2 -> 30,
//     3 -> 31 (master done flag);
//   - Roadkiller 28/29: non-grenade instigator equal to the player vehicle
//     [[0xfadb58]+0xf00] (PC counterpart of Xbox [[0x829892b0]+0xf00]),
//     count 1 -> 28, 5 -> 29 (master done flag; pending live Mexico test);
//   - counters persist in sidecar <state>.combat; CombatProxy=1 = dry-run
//     (log only, no award, no sidecar write), 2 = live award + sidecar save;
//     CombatProbe=1 keeps the v0.8.15 raw event log lines.
//
// 0.8.15 (combat probe v2, log only, no award, opt-in [Achievements] CombatProbe=1):
//   Extends the 0.8.14 0x63aaa0 entry probe without changing any game state:
//   - logs the 0x63ad50 caller return address, raw caller flag (*arg4) and arg3
//     by reading the 0x63ad50 frame pointer (ebp is still the caller's frame at
//     0x63aaa0 entry);
//   - logs the world state health-bar fields the Xbox tracker gates on:
//     state+0x2c64 (value before the score call), +0x2c68, +0x2c70, +0x2c7c
//     (type bitmask), +0x2c80, +0x54;
//   - logs the victim (arg2) vtable/serial, ev+0x3c object, instigator +0x50/
//     +0x54 and the two Xbox grenade-check reads [inst+0x50]+0x44 / +0xb0;
//   - installs a second 6-byte hook at 0x63ab6b (right after the score call
//     0x637590) that logs state+0x2c64 after the call and the hit delta
//     (*arg1 out float) so the Xbox "health > 0 -> <= 0" crossing can be
//     confirmed live.
//   Log only: no counters, no sidecar writes, no achievement awards.
//
// 0.8.14 (combat achievements 28/29/30/31/37/38 offline probe, opt-in
// [Achievements] CombatProbe=0/1, default 0, log only, no award):
//   Offline analysis (COMBAT_ACH_ANALYSIS.md) showed the Xbox TU tracker
//   function 0x822f6a50 (awards ids 0x1c/0x1d/0x1e/0x1f/0x25/0x26) survives in
//   PC tru.exe as 0x63aaa0, called from the enemy-hit handler 0x63ad50 at
//   0x63afda, but the PC build compiles out the whole profile/counter/award
//   block.  This build only hooks 0x63aaa0 (first 6 bytes
//   53 55 8b 6c 24 0c) and logs the scorer event struct (arg4, fields +0x30
//   target, +0x34 instigator, +0x50/+0x64/+0x68, bytes +0x6e/+0x72, vec at
//   +0x00/+0x30+0x20) plus object class names/serials once per call.  No game
//   state is modified and no achievement is awarded by the probe.
//
// 0.8.13 (Cliff scan fix): the Ship-right (7746, sets 0xb8) and Cliff (11224,
// sets 0xf0) triggers share one signature.  In l2_cliffclimb the stale patched
// Ship-right copy from l1_ship_exterior satisfied the old want bit 0x4, so the
// scanner stopped before the real Cliff copy loaded.  Now stickyIns 0xb8 maps to
// found bit 3 (Ship right) and 0xf0 maps to bit 2 (Cliff); ship_exterior wants
// 0xA (ShipL bit1 + ShipR bit3), cliff wants 0x4 (Cliff bit2).
//
// 0.8.12 (Swan proxy success at callback entry): live v0.8.11 showed Ship
// trigger callbacks entered with diving byte=1 but no setter op65 call, because
// the DRM stickybool 0xb8 was already true from an earlier attempt/save and the
// script skips the set+script5 branch when stickybool is already set.  With
// SwanDiverProxy=1 the ASI now counts the spot when the patched trigger callback
// entry is reached (triggerplane crossed), instead of waiting for the stickybool
// setter call.  OnSwanOp65 success path remains as fallback/idempotent.
//
// 0.8.11 (Swan rescan fix): live v0.8.10 on l1_ship_exterior stopped scanning
// after 15 attempts (~30 s) while the ship trigger copies were not yet in the
// heap; they appeared later unpatched.  UpdateSwanTargets now keeps rescanning
// (2 s for the first 15 attempts, then every 5 s) until the expected signatures
// are found and patched.  No other behaviour change.
//
// 0.8.10 (Swan Diver cross-level count fix): live v0.8.9 log showed Kraken set
// stickybool 0xd4 and awarded 14, but Ship set 0xb8 in its own DRM copy and
// script5's per-DRM count returned 1 again (native index 13 id 14 duplicate),
// so 17/18 could never progress across levels.  The ASI now tracks the three
// distinct swan spots itself (bit0 Kraken, bit1 Ship, bit2 Cliff) in a sidecar
// `<state>.swan` mask file and awards 14/17/18 when count reaches 1/2/3, with
// source `state-swan-proxy-count` when SwanDiverProxy=1 (honest PC proxy).
//
// 0.8.9 (Swan Diver PC proxy, opt-in [Achievements] SwanDiverProxy=0/1):
//   - v0.8.8 diagnostic proved the PC engine passes diving=0 to the swan
//     trigger callback even for real swan dives (op0c arg=0x1c base=049C4E70
//     byte=0).  With SwanDiverProxy=1, v0.8.9 additionally patches the op64
//     branch right after the op0c diving check (code+0x1b0, old 0x6400008b or
//     0x6400003b) to fall through, so crossing the triggerplane counts as the
//     swan dive.  Proxy awards use source "native-call-swan-proxy".  Off by default.
//
// 0.8.8 (Swan Diver op0c diagnostic): v0.8.7 proved the Kraken trigger callback
// enters, but the op0c "diving" byte check skipped the success branch.  This
// build wraps the VM op0c handler (0x57cf68) and, for 2 s after a patched swan
// trigger entry, logs each op0c read (arg, source base, byte value) so we can
// see the real engine "diving" value at trigger time.
//
// 0.8.7 (Swan Diver diagnostic): v0.8.6 probe showed Kraken trigger 4716 patched
// in live memory, but the success branch never logged after swan-dive attempts.
// This build additionally records each patched swan function's entry debug-print
// op66 operand (code+0x1c) and logs when the triggerplane callback is entered,
// distinguishing "trigger callback not called" from "diving flag check failed".
//
// 0.8.6 (Swan Diver 14/17/18, opt-in [Achievements] SwanDiver=0/1/2):
//   - The three swan-dive success triggers (Kraken room 0xd4, Ship exterior
//     0xb8 left/right, Cliff 0xf0) are f16-guarded like the Speed Demons.
//     Mode 1/2 patches only their in-memory op64 f16 guard branch; the original
//     code still checks the engine "diving" flag (op0c), sets the GameGlobals
//     stickybool and calls script5 proto[2], which counts stickybools and calls
//     native achievement funcs[13]/[14]/[15] (ids 14/17/18).  Mode 1 logs
//     DRY-RUN native calls without awarding; mode 2 awards via native-call.
//     No game files are touched on disk.
//
// 0.8.5 (base Speed Demons 23/24/25/27, opt-in [Achievements] BaseSpeedDemon=0/1/2):
//   - Same in-memory f16 un-gate as DLC2 55/56.  Patches only the in-memory op64
//     guard branch of 7 base functions (Xibalba start 13911/13910 + finish 15545;
//     Valgrind start 17510 + finish 17444 f1; Valhalla Maze start 17210 + finish
//     17178).  The original clock code runs; the retained native achievement calls
//     (base funcs[9]/[10]/[11]) go through the existing native-call stubs.
//     Mode 1 = probe (start/finish logs + DRY-RUN native call, no award);
//     mode 2 = live award for 23/24/25 and Master 27 when all three are earned.
//     No game files are touched on disk.
//
// 0.8.4 (v0.8.3 fix from live probe: the engine rewrites op7e cast immediates 0x66c8/0x66de
// in memory to runtime class pointers, so finish signatures wildcard that word;
// probe log 2026-12-21 02:17-02:18 showed start 26312 patched + body ran, finish missed).
// 0.8.3 (DLC2 timed speed runs 55/56, opt-in [Achievements] Dlc2SpeedRun=0/1/2):
//   - Refinery Speed Run (55, <40 s) and Right of Passage (56, <60 s) scripts are
//     wrapped in corebase.f16 (false on PC), exactly like the base Speed Demon
//     runs.  Mode 1 (probe) / 2 (live) scans loaded private heaps for the five
//     DLC2 start/finish functions, patches only their in-memory f16 guard branch
//     (op64 arg -> 0, so the original clock/timer code runs unmodified), and
//     observes the post-threshold corebase print call via a VM op66 wrapper.
//     Mode 1 logs events only; mode 2 also awards 55/56 on that print call.
//     No game files are touched on disk.
//
// 0.8.2 (DLC2 57 PC proxy, default ON, [Achievements] Dlc2HintProxy=0 to disable):
//   - Live diagnostic replay (2026-12-21) showed the PC combat tutorial never
//     reaches script 23101 func3 hint_11 (the shadow-fire follow-up hint): the
//     blocks that do run are hint_08, hint_09, hint_17, hint_10 and hint_12
//     (the "Hold LT to lock-on to a single target" prompt), then the tutorial
//     stalls.  The Xbox award site lies in hint_11, so it can never fire on PC.
//   - Default PC behaviour: also award 57 when hint_12's op65 call (operand
//     offset 0xb4c, same script copy) is reached - the last tutorial hint the
//     PC actually displays.  Logged with source "state-dlc2-hint12-proxy".
//     hint_11 (0xaa4) is still accepted exactly when reachable.
//
// 0.8.0 (DLC2 Shadow Combat Master, id 57):
//   - The Xbox DLC2 pack awards achievement index 20 (id 57) inside script
//     23101 func3 (the DLC2 hint/tutorial manager of dlc_yggdrasil_end and
//     dlc_yggdrasil_hall02), in the hint_11 block right after its
//     uipopupmgr funcs[8] call at code offset 0xaa0.  PC B281 neutralised the
//     award call at 0xab0 (op00 markers) but the hint_11 branch still runs.
//   - Detection: memory-scan the loaded level for the unique func3 prologue
//     signature (0x784), remember the relocated op65 operand address at
//     0xaa4, and wrap the VM op65 handler (tru.exe 0x57de34) to announce 57
//     when that exact operand is about to be called.  This is equivalent to
//     the stripped Xbox award site (no instruction between the popup call and
//     the old award call).
//
// 0.7.11:
//   - fix: loading a level save no longer greys out already-earned chapters.
//     MarkLevelBaseline's ClearSeenId now skips slots that are persisted in
//     TruAchievements.state (g_earnedPersisted), so e.g. loading the end-game
//     save (l1_seatop) keeps expedition ids 40-46 earned instead of clearing
//     40-45 from g_seen.  Pending (not yet earned) chapter slots still clear
//     and announce on live transitions as before.
//
// 0.7.10:
//   - Panel rows no longer append the current-save progress counter to an
//     already-earned achievement (e.g. Master Relic Collector earned earlier
//     with 6/6 while the loaded save has 3/6).  Earned state is account-wide
//     (TruAchievements.state); live counters remain on locked rows and in the
//     "CURRENT SAVE" footer.
//
// 0.7.9:
//   - [Overlay] ToastMs (default 8000 ms, clamped 1500..30000): how long live
//     unlock toasts stay on screen; the last 500 ms are the fade-out.  Other
//     platforms vary (Xbox ~5-6 s, Steam ~8-10 s); 8000 ms is a tunable middle.
//
// 0.7.8 (DLC2 "Lara's Shadow"):
//   - ids 50/51/53: DLC2 collectibles read from the progress reward cells
//     kind=1,type=9 (20 treasures, cell 25) and kind=2,type=9 (1 hidden relic,
//     cell 41), cross-checked against bitset ids 236..255 and 235 (generalbank
//     reward table resource 36 descriptors 15/16).  Both cell and bitset
//     evidence must agree, so stray counter values in base saves cannot fire.
//   - id 54: BinkOpen("...credits_DLC2...") hook.  The DLC2 finale script 26418
//     (dlc2_treasure_room_cine / dlc2_ceremony_room / dlc2_hall_ceremony_goo /
//     dlc2_hall_machine_ceremony) calls unlockablemovie("credits_DLC2") on PC;
//     the Xbox award call (index 17) was neutralised by B281.
//
// New in 0.7.0:
//   - persistent earned state in TruAchievements.state next to the ASI/log
//     ([Achievements] Persist=1 default; delete the file to reset);
//   - standalone in-game overlay (own ImGui 1.91.5 DX9 context, no fork of
//     TR8-Menu-Hook): F6 opens the game-styled achievements panel, live
//     unlocks show a Steam/Xbox-style toast ([Overlay] Enabled/Toast/ToggleKey).
//     Coexistence: only IDirect3DDevice9::EndScene vt[42] is wrapped on the
//     dummy device vtable; Reset vt[16] is wrapped on the first real EndScene
//     around whatever is already there (TruXboxGamma's Reset hook stays in the
//     chain), so gamma's CreateDevice/SetGammaRamp/Direct3DCreate9 hooks are
//     untouched. TR8-Menu-Hook hooks the game's Present function, not vt[42].
//
// 0.6.5 (DLC1 "Beneath the Ashes"):
//   - ids 49/48: DLC1 hidden relic and all 28+1 DLC1 collectibles, read from the
//     progress collectible state (reward cells kind1,type8 and kind2,type8,
//     cross-checked against bitset ids 206..234).
//   - id 47: BinkOpen("...credits_DLC1...") hook (credits always play after the
//     DLC1 finale; the Xbox script calls achievement index 16 right after them).
//
// The PC build still registers the "achievement" script natives (16 slots) and
// the scripts also reference them, but every call is guarded behind
// corebase.f16 (isPlatformXenon), which is always false on PC, and the native
// stub itself is a no-op.  This ASI:
//   1. hooks the native-register helper and substitutes logging stubs so any
//      real script achievement call is logged with the real official Xbox 360
//      name (mapping verified from the Xbox 360 Title Update XDBF/stubs);
//   2. polls the game's progress object READ-ONLY (no code detours beyond the
//      register hook, no script/DRM edits) and announces achievements whose
//      state is verified in-game:
//        - base treasures  (progress reward cell kind=1,type=0; total 179)
//          ids 4 (10), 5 (50), 9 (100), 10 (179)
//        - base relics     (progress reward cell kind=2,type=0; total 6)
//          ids 11 (1), 12 (3), 13 (6)
//        - Prologue / chapter transitions via the current level script name
//          stored as an ASCII string at progress+0x10 (e.g. l1_seatop,
//          l2_cliffclimb, l3_caverns_start ...; verified live/save files):
//            Prologue (l3_bedroom_hall / l3_main_hall / l3_maitop /
//              L3_main_bedroom) -> l1_* -> Prologue id 1
//            l1_* -> l2_*                  -> Mediterranean Sea id 40
//            l2_* -> l3_* (non-prologue)   -> Coastal Thailand id 41
//            l3_* -> l4_*                  -> Croft Manor id 42
//            l4_* -> l5_*                  -> Southern Mexico id 43
//            l5_* -> l6_*                  -> Jan Mayen Island id 44
//            l6_* -> l7_*                  -> Andaman Sea id 45
//            l7_yggdrasil_end -> l1_*      -> Arctic Sea id 46 (poller
//              fallback; the Arctic Sea finale script 18497 also awards id 46
//              and hardest-difficulty id 2 through its own stickybool 0x12c
//              check when the chapter scanner un-gates its outer f16 guard;
//              the old PC-dead difficulty float [0x8ab648] is not used)
//          Chapter transitions are announced only on live sequential level
//          changes; loads / baselines / object changes are marked silent, and
//          chapters already passed on a loaded save are marked silent too.
//      Loads / saves / object changes are marked silent (already met), only
//      live transitions are announced.
//   3. optional experimental level-advance heuristic, OFF by default
//      ([Achievements] ChapterAdvance=1 to enable): when the progress level
//      word at +0x1f2 advances l -> l+1 without a save-load-sized progress
//      jump, chapter achievement l is announced. NOT verified; disabled.
//
// Not state-detected by this build (only logged if the native hook ever fires):
// Swan Diver 14/17/18, Climber 21/22, Speed Demon 23/24/25/27, Roadkiller
// 28/29, Grenadier 30/31, Weapons 37/38, DLC2 55/56.
// (DLC1 47/48/49 are state-detected in 0.6.5; DLC2 50/51/53/54 in 0.7.8;
//  DLC2 57 in 0.8.0 via the script 23101 hint_11 op65 VM hook.)
// Progress flags/done[]/hard[] are only logged (never set on PC even after
// completing the game).
//
// Verified offline from the retail exe:
//   progress = *[0xc59264] (mirror *[0xc59268])
//   +0x8                uint16 progress flags (0x4/0x40/0x80 used by engine)
//   +0x1f2              int16  current level byte (meaning only partly known)
//   +0x424 + l*20       byte   per-level completion flag (0x5562b0 / 0x5561e0)
//   +0x426 + l*20       byte   per-level hardest-mode flag (0x5561e0)
//   +0x3ed90            0x100  collectible bitset (2048 bits, popcount logged)
//   +0x3ee90            int[48] reward counts: kind*16 + type (3 kinds x 16)
//   +0x3ef50            int[16] reward type totals
//   reward table static totals at 0xe7b9b8: kind1,type0 = 179; kind2,type0 = 6
//   NOTE: [0xe7ee50]+0xc was observed in-game to be 1 during normal play (16
//   once at startup), so it is NOT a reliable "all levels done" count; the
//   completion loop at 0x5562b0 uses that field and only runs when level > 0.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>
#include <xinput.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <float.h>
#include "third_party/imgui/imgui.h"
#include "third_party/imgui/backends/imgui_impl_dx9.h"
#include "third_party/imgui/backends/imgui_impl_win32.h"
#include "third_party/miniz/miniz_tinfl.h"
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

// ==================== CONFIG / ADDRESSES (tru.exe, image base 0x400000) ====================
static const DWORD kRvaNativeRegister = 0x1768f0; // 0x5768f0 - 0x400000
static const DWORD kAchievementStubVA = 0x796620; // shared stub: mov ecx,[esp+4]; jmp 0x6457a0 (ret)
static const unsigned char kNativeRegisterHead[6] = {0x8b, 0x41, 0x1c, 0x8b, 0x48, 0x08};
static const DWORD kRvaProgressSlot1 = 0xc59264 - 0x400000;
static const DWORD kRvaProgressSlot2 = 0xc59268 - 0x400000;
static const DWORD kRvaLevelsPtr = 0xe7ee50 - 0x400000;

// DLC1 "Beneath the Ashes": progress cells kind=1,type=8 (28 treasures) and
// kind=2,type=8 (1 hidden relic); totals from generalbank reward table resource 36.
static const uint32_t kDlc1TreasureTotal = 28;
static const uint32_t kDlc1RelicTotal = 1;
static const int kCellDlc1Treasure = 24; // kind1*16 + type8
static const int kCellDlc1Relic = 40;    // kind2*16 + type8

// DLC2 "Lara's Shadow": progress cells kind=1,type=9 (20 treasures) and
// kind=2,type=9 (1 hidden relic); totals/ids from generalbank reward table
// resource 36 descriptors 15/16 (treasures = bitset ids 236..255, relic 235).
static const uint32_t kDlc2TreasureTotal = 20;
static const uint32_t kDlc2RelicTotal = 1;
static const int kCellDlc2Treasure = 25; // kind1*16 + type9
static const int kCellDlc2Relic = 41;    // kind2*16 + type9

// ==================== FALLBACK ACHIEVEMENT TABLE ====================
// Packs, fallback scores and our own short labels/descriptions. Runtime
// metadata from the player's own Title Update (XACH + English XSTR) overrides
// name, description, score and icon id when a usable TU is present.
struct AchInfo {
    int id;
    int score;          // fallback/known score; XACH score overrides when a TU is parsed
    const char* name;   // our fallback short label (no TU / unparsable text)
    const char* desc;   // our fallback short description
    const char* pack;
};

static const AchInfo kAchievements[] = {
    {  1,  25, "Prologue",                  "Finish the opening section",                       "base" },
    {  2, 100, "Hardened Veteran",          "Beat the whole game on the hardest difficulty",    "base" },
    {  4,  30, "Rookie Adventurer",         "Collect 10 treasures",                             "base" },
    {  5,  40, "Seasoned Adventurer",       "Collect 50 treasures",                             "base" },
    {  9,  50, "Experienced Adventurer",    "Collect 100 treasures",                            "base" },
    { 10,  60, "Legendary Adventurer",      "Collect all 179 treasures",                        "base" },
    { 11,  30, "Rookie Seeker",             "Find 1 hidden relic",                              "base" },
    { 12,  50, "Experienced Seeker",        "Find 3 hidden relics",                             "base" },
    { 13,  70, "Legendary Seeker",          "Find all 6 hidden relics",                         "base" },
    { 14,  10, "First Leap",                "Complete a swan dive from one of the three high spots", "base" },
    { 17,  10, "Form Check",                "Complete swan dives from two of the three high spots",   "base" },
    { 18,  10, "Ten Out of Ten",            "Complete swan dives from all three high spots",          "base" },
    { 21,   5, "Off the Walls",             "Do 2 or more wall kicks in one chimney jump",      "base" },
    { 22,  10, "Parkour Prodigy",           "Do 4 or more wall kicks in one chimney jump",      "base" },
    { 23,   5, "Fearless Runner",           "Finish the Xibalba bike section in 45 seconds or less", "base" },
    { 24,   5, "Godly Runner",              "Ride down Valgrind in 50 seconds or less",         "base" },
    { 25,   5, "Heavenly Runner",           "Get through the Valhalla Maze in 40 seconds or less",   "base" },
    { 27,  10, "Legendary Runner",          "Clear all three bike speedruns",                   "base" },
    { 28,   5, "Hit & Run",                 "Run over 1 enemy with the motorcycle",             "base" },
    { 29,  10, "License Revoked",           "Run over 5 enemies with the motorcycle",           "base" },
    { 30,  10, "Two for One",               "Take out 2 enemies with one grenade",              "base" },
    { 31,  10, "Triple Threat",             "Take out 3 enemies with one grenade",              "base" },
    { 37,   5, "Deadeye",                   "Kill an enemy with an adrenaline headshot",        "base" },
    { 38,  10, "Lethal Focus",              "Get 10 kills with adrenaline headshots",           "base" },
    { 40,  50, "As Above So Below",         "Finish the Mediterranean Sea expedition",          "base" },
    { 41,  75, "A Sly Old Fox",             "Finish the Coastal Thailand expedition",           "base" },
    { 42,  25, "Echoes of the Past",        "Finish the Croft Manor expedition",                "base" },
    { 43, 100, "Downpour of the Gods",      "Finish the Southern Mexico expedition",            "base" },
    { 44,  50, "The Path of the Valkyries", "Finish the Jan Mayen Island expedition",           "base" },
    { 45,  25, "Heated Rivalry",            "Finish the Andaman Sea expedition",                "base" },
    { 46, 100, "Rest in Peace",             "Finish the Arctic Sea expedition",                 "base" },
    { 47,  50, "Ohk Eshivar",               "Finish the Beneath the Ashes storyline",           "dlc1" },
    { 48,  50, "Accomplished Adventurer",   "Find the hidden relic and every treasure in Beneath the Ashes", "dlc1" },
    { 49,  25, "Veteran Adventurer",        "Find the hidden relic in Beneath the Ashes",       "dlc1" },
    { 50,  10, "Careful Hunter",            "Find all 20 treasures in Lara's Shadow",           "dlc2" },
    { 51,  10, "Infernal Hunter",           "Find the hidden relic in Lara's Shadow",           "dlc2" },
    { 53,  25, "Flawless Hunter",           "Find the hidden relic and all 20 treasures in Lara's Shadow", "dlc2" },
    { 54,  50, "The Instrument of Vengeance", "Finish the Lara's Shadow storyline",             "dlc2" },
    { 55,  10, "Fast Recovery",             "Beat the Refinery speedrun",                       "dlc2" },
    { 56,  10, "Quick Vendetta",            "Beat the second speedrun in Lara's Shadow",        "dlc2" },
    { 57,  10, "Master of the Shadows",     "Clear the combat training in Lara's Shadow",       "dlc2" },
};

static const int kAchievementCount = (int)(sizeof(kAchievements) / sizeof(kAchievements[0]));

// Runtime metadata from the player's own Xbox 360 Title Update. Empty arrays
// fall back to the short labels/descriptions above; icon ids fall back to the
// row order when no TU image id is available (loose PNG folder only).
static char g_achName[kAchievementCount][128];
static char g_achDesc[kAchievementCount][256];
static int g_achScore[kAchievementCount];
static int g_achImageId[kAchievementCount];

static void ResetAchievementRuntimeMeta() {
    memset(g_achName, 0, sizeof(g_achName));
    memset(g_achDesc, 0, sizeof(g_achDesc));
    memset(g_achScore, 0, sizeof(g_achScore));
    memset(g_achImageId, 0, sizeof(g_achImageId));
}

static const char* AchName(int slot) {
    if (slot < 0 || slot >= kAchievementCount) return "?";
    return g_achName[slot][0] ? g_achName[slot] : kAchievements[slot].name;
}

static const char* AchDesc(int slot) {
    if (slot < 0 || slot >= kAchievementCount) return "";
    return g_achDesc[slot][0] ? g_achDesc[slot] : kAchievements[slot].desc;
}

static int AchScore(int slot) {
    if (slot < 0 || slot >= kAchievementCount) return 0;
    return g_achScore[slot] > 0 ? g_achScore[slot] : kAchievements[slot].score;
}

// Runtime fallback icons use a key range that cannot collide with Xbox XACH
// image ids (1..41 and 32768): loose row_01.png..row_41.png files.
static const int kFallbackIconKeyBase = 0x10000;

static int AchImageId(int slot) {
    if (slot < 0 || slot >= kAchievementCount) return 0;
    return g_achImageId[slot] > 0 ? g_achImageId[slot] : (kFallbackIconKeyBase + slot);
}

// PC/TU native index -> achievement id (from the 21 TU stubs, stride 0x68).
// Indices 0..7 are also the chapter order (level index -> chapter achievement).
static const int kAchievementIdByIndex[21] = {
    1, 40, 41, 42, 43, 44, 45, 46,
    2, 23, 24, 25, 27, 14, 17, 18,
    47, 54, 55, 56, 57
};

static const AchInfo* FindAchievement(int id) {
    for (int i = 0; i < kAchievementCount; ++i) {
        if (kAchievements[i].id == id) return &kAchievements[i];
    }
    return nullptr;
}

static int AchievementSlot(int id) {
    for (int i = 0; i < kAchievementCount; ++i) {
        if (kAchievements[i].id == id) return i;
    }
    return -1;
}

static const char* AchNameById(int id) {
    int slot = AchievementSlot(id);
    return slot >= 0 ? AchName(slot) : "?";
}

static int AchScoreById(int id) {
    int slot = AchievementSlot(id);
    return slot >= 0 ? AchScore(slot) : 0;
}

// ==================== GLOBALS ====================
char g_logPath[MAX_PATH];
char g_iniPath[MAX_PATH];
char g_statePath[MAX_PATH];
volatile LONG g_enabled = 0;
volatile LONG g_calls = 0;
volatile LONG g_events = 0;
volatile LONG g_regSeen = 0;
static volatile LONG g_initDone = 0;
volatile LONG g_regOther = 0;
volatile LONG g_hookInstalled = 0;
bool g_chapterAdvance = false;
static int g_sdMode = 2; // [Achievements] BaseSpeedDemon: 0 off, 1 probe/dry-run, 2 live award (default live once Enabled=1)
static int g_swMode = 0; // [Achievements] SwanDiver: 0 off, 1 probe/dry-run, 2 live award
static int g_swProxy = 0; // [Achievements] SwanDiverProxy: 0 off, 1 PC verified-spot count (diving check kept)
static int g_combatProxy = 2; // [Achievements] CombatProxy: 0 off, 1 dry-run (log only), 2 live award (default live once Enabled=1)
static int g_climbProxy = 2; // [Achievements] ClimberProxy: 0 off, 1 probe/dry-run (log only), 2 live award (default live once Enabled=1)
volatile LONG g_combatProbeCount = 0;
bool g_chapters = true;
bool g_persistEnabled = true;
volatile LONG g_seen[kAchievementCount] = {0};
// 1 = listed in TruAchievements.state (persisted across saves); ClearSeenId
// must never clear an earned slot just because an earlier-level save is loaded.
static volatile LONG g_earnedPersisted[kAchievementCount] = {0};
extern "C" void* g_trampoline = nullptr;
extern "C" void* g_stubTable[21] = {nullptr};

static CRITICAL_SECTION g_stateLock;
static bool g_stateLockInit = false;
struct PendingToast {
    char name[80];
    int score;
    int imageId;
    int soundKind;
};
static int ToastSoundKindForPack(const char* pack);
static PendingToast g_pendingToasts[32];
static int g_pendingHead = 0;
static int g_pendingTail = 0;
static CRITICAL_SECTION g_toastLock;
static bool g_toastLockInit = false;
static volatile LONG g_uiBaseTreasures = 0;
static volatile LONG g_uiBaseRelics = 0;
static volatile LONG g_uiDlc1Treasures = 0;
static volatile LONG g_uiDlc1Relic = 0;
static volatile LONG g_uiDlc2Treasures = 0;
static volatile LONG g_uiDlc2Relic = 0;
static volatile LONG g_uiProgressValid = 0;

// ==================== LOGGING ====================
void Log(const char* fmt, ...) {
    FILE* f = fopen(g_logPath, "a");
    if (!f) return;
    SYSTEMTIME st;
    GetLocalTime(&st);
    fprintf(f, "[%04u-%02u-%02u %02u:%02u:%02u] ", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    va_list ap;
    va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fputc('\n', f);
    fclose(f);
}

// ==================== PERSISTENT EARNED STATE ====================
static void BuildStatePath() {
    strcpy_s(g_statePath, sizeof(g_statePath), g_logPath);
    char* dot = strrchr(g_statePath, '.');
    if (dot) {
        size_t rem = sizeof(g_statePath) - (size_t)(dot - g_statePath);
        strcpy_s(dot, rem, ".state");
    } else {
        strcat_s(g_statePath, sizeof(g_statePath), ".state");
    }
}

static void LoadState() {
    if (!g_persistEnabled || !g_statePath[0]) return;
    FILE* f = nullptr;
    if (fopen_s(&f, g_statePath, "r") != 0 || !f) {
        Log("state: no existing state file yet (%s)", g_statePath);
        return;
    }
    char line[512];
    int lines = 0, loaded = 0;
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || line[0] == '\r' || line[0] == '\n') continue;
        int id = 0;
        char kind[32] = {0}, src[256] = {0}, ts[64] = {0};
        int n = sscanf_s(line, "%d %31s %255s %63s", &id,
            kind, (unsigned)sizeof(kind), src, (unsigned)sizeof(src), ts, (unsigned)sizeof(ts));
        ++lines;
        if (n < 1 || id <= 0) continue;
        int slot = AchievementSlot(id);
        if (slot >= 0) {
            InterlockedExchange(&g_earnedPersisted[slot], 1);
            if (!InterlockedExchange(&g_seen[slot], 1)) ++loaded;
        }
    }
    fclose(f);
    Log("state: loaded %d earned achievement(s) from %s (%d line(s))", loaded, g_statePath, lines);
}

static void SaveEarned(int id, const char* source, bool silent) {
    int slot = AchievementSlot(id);
    if (slot >= 0) InterlockedExchange(&g_earnedPersisted[slot], 1);
    if (!g_persistEnabled || !g_statePath[0]) return;
    SYSTEMTIME st;
    GetLocalTime(&st);
    if (g_stateLockInit) EnterCriticalSection(&g_stateLock);
    FILE* f = nullptr;
    if (fopen_s(&f, g_statePath, "a") == 0 && f) {
        fprintf(f, "%d\t%s\t%s\t%04u-%02u-%02uT%02u:%02u:%02u\n", id, silent ? "silent" : "live",
            source ? source : "", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        fclose(f);
    }
    if (g_stateLockInit) LeaveCriticalSection(&g_stateLock);
}

static void PushToast(const char* name, int score, int imageId, int soundKind) {
    if (!g_toastLockInit || !name) return;
    EnterCriticalSection(&g_toastLock);
    if (g_pendingTail - g_pendingHead < 32) {
        PendingToast& t = g_pendingToasts[g_pendingTail & 31];
        strcpy_s(t.name, sizeof(t.name), name);
        t.score = score;
        t.imageId = imageId;
        t.soundKind = soundKind;
        ++g_pendingTail;
    }
    LeaveCriticalSection(&g_toastLock);
}

// Announce an achievement at most once per session/profile.  silent = state was
// already met on baseline/load; record it as earned but do not show a toast.
static void MarkAchievement(int id, const char* source, const char* detail, bool silent) {
    int slot = AchievementSlot(id);
    if (slot < 0) {
        Log("ACHIEVEMENT (unknown id %d) via %s (%s)", id, source, detail ? detail : "");
        return;
    }
    if (InterlockedExchange(&g_seen[slot], 1)) return;
    const AchInfo* a = &kAchievements[slot];
    const char* achName = AchName(slot);
    int achScore = AchScore(slot);
    SaveEarned(a->id, source, silent);
    if (silent) {
        Log("ACHIEVEMENT already met (silent): %s (%d GS, id %d, %s) via %s%s%s",
            achName, achScore, a->id, a->pack, source,
            detail && detail[0] ? " - " : "", detail ? detail : "");
        return;
    }
    LONG n = InterlockedIncrement(&g_events);
    Log("ACHIEVEMENT #%ld: %s (%d GS, id %d, %s) via %s%s%s",
        (long)n, achName, achScore, a->id, a->pack, source,
        detail && detail[0] ? " - " : "", detail ? detail : "");
    PushToast(achName, achScore, AchImageId(slot), ToastSoundKindForPack(a->pack));
}

static void Announce(const char* source, int id, const char* detail) {
    MarkAchievement(id, source, detail, false);
}

// ==================== DLC CREDITS (ids 47/54) VIA BINKOPEN IAT ====================
// The DLC1 finale script (dlc_treasureroom script 23210) always plays the
// credits movie credits_DLC1 right before the Xbox achievement index 16 call
// (removed on PC by B281).  The DLC2 finale script (script 26418) always calls
// unlockablemovie("credits_DLC2") on PC (the Xbox index 17 call was neutralised
// by B281).  The engine opens movies through tru.exe's import of
// binkw32!_BinkOpen@8, so wrapping that IAT slot detects completion without
// touching any code.
typedef void* (__stdcall *BinkOpenFn)(const char* name, unsigned long flags);
static BinkOpenFn g_binkOpenOriginal = nullptr;
static volatile LONG g_binkHookInstalled = 0;
static volatile LONG g_binkCreditsSeen = 0;
static volatile LONG g_binkCreditsDlc2Seen = 0;

static bool ContainsNoCase(const char* s, const char* needle) {
    if (!s || !needle || !needle[0]) return false;
    size_t nl = strlen(needle);
    for (const char* p = s; *p; ++p) {
        if (_strnicmp(p, needle, nl) == 0) return true;
    }
    return false;
}

static void* __stdcall HookBinkOpen(const char* name, unsigned long flags) {
    if (name) {
        if (InterlockedCompareExchange(&g_binkCreditsSeen, 0, 0) == 0 &&
            ContainsNoCase(name, "credits_dlc1")) {
            InterlockedExchange(&g_binkCreditsSeen, 1);
            Log("bink: BinkOpen('%s', %#lx) -> DLC1 credits (mission complete)", name, (unsigned long)flags);
            Announce("credits-dlc1", 47, name);
        }
        if (InterlockedCompareExchange(&g_binkCreditsDlc2Seen, 0, 0) == 0 &&
            ContainsNoCase(name, "credits_dlc2")) {
            InterlockedExchange(&g_binkCreditsDlc2Seen, 1);
            Log("bink: BinkOpen('%s', %#lx) -> DLC2 credits (mission complete)", name, (unsigned long)flags);
            Announce("credits-dlc2", 54, name);
        }
    }
    return g_binkOpenOriginal ? g_binkOpenOriginal(name, flags) : nullptr;
}

static bool InstallBinkOpenHook() {
    HMODULE exe = GetModuleHandleA(nullptr);
    if (!exe) return false;
    const unsigned char* base = (const unsigned char*)exe;
    const IMAGE_DOS_HEADER* dos = (const IMAGE_DOS_HEADER*)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    const IMAGE_NT_HEADERS32* nt = (const IMAGE_NT_HEADERS32*)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
    DWORD impRva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    if (!impRva) { Log("bink hook: tru.exe has no import directory"); return false; }
    const IMAGE_IMPORT_DESCRIPTOR* desc = (const IMAGE_IMPORT_DESCRIPTOR*)(base + impRva);
    for (; desc->Name; ++desc) {
        const char* dll = (const char*)(base + desc->Name);
        if (!ContainsNoCase(dll, "binkw32")) continue;
        const IMAGE_THUNK_DATA32* intThunk = (const IMAGE_THUNK_DATA32*)(base + (desc->OriginalFirstThunk ? desc->OriginalFirstThunk : desc->FirstThunk));
        IMAGE_THUNK_DATA32* iat = (IMAGE_THUNK_DATA32*)(base + desc->FirstThunk);
        for (int i = 0; intThunk[i].u1.AddressOfData; ++i) {
            if (intThunk[i].u1.Ordinal & IMAGE_ORDINAL_FLAG32) continue;
            const IMAGE_IMPORT_BY_NAME* ibn = (const IMAGE_IMPORT_BY_NAME*)(base + intThunk[i].u1.AddressOfData);
            const char* fname = (const char*)ibn->Name;
            if (strcmp(fname, "_BinkOpen@8") != 0 && strcmp(fname, "BinkOpen") != 0) continue;
            g_binkOpenOriginal = (BinkOpenFn)(uintptr_t)iat[i].u1.Function;
            if (!g_binkOpenOriginal) { Log("bink hook: empty IAT slot at %p", &iat[i].u1.Function); return false; }
            DWORD oldProt = 0;
            if (!VirtualProtect(&iat[i].u1.Function, sizeof(void*), PAGE_READWRITE, &oldProt)) {
                Log("bink hook: VirtualProtect failed (%lu)", (unsigned long)GetLastError());
                return false;
            }
            iat[i].u1.Function = (DWORD)(uintptr_t)&HookBinkOpen;
            DWORD tmp = 0;
            VirtualProtect(&iat[i].u1.Function, sizeof(void*), oldProt, &tmp);
            Log("bink hook: tru.exe IAT %s.%s @%p wrapped (original %p, hook %p)",
                dll, fname, &iat[i].u1.Function, (void*)(uintptr_t)g_binkOpenOriginal, (void*)&HookBinkOpen);
            return true;
        }
        Log("bink hook: binkw32.dll imported but _BinkOpen@8 not found in its thunks");
        return false;
    }
    Log("bink hook: binkw32.dll import descriptor not found");
    return false;
}

// ==================== STANDALONE IN-GAME OVERLAY (own ImGui/D3D9 context) ====================
// Coexistence notes:
//  - TruXboxGamma hooks the exe's GetProcAddress("Direct3DCreate9"),
//    IDirect3D9::CreateDevice vt[16], and per-device Reset vt[16] /
//    SetGammaRamp vt[21].  We wrap the shared IDirect3D9::CreateDevice vt[16]
//    around whatever entry is already there (gamma's hook stays inner if it
//    was installed first; if gamma installs later it chains around ours).
//    Every device returned by CreateDevice then gets its own private device
//    vtable patched: EndScene vt[42] and Reset vt[16]; the existing Reset entry
//    is saved as inner target, so gamma's Reset hook stays in the chain and
//    keeps reapplying its ramp.  SetGammaRamp and Direct3DCreate9 are untouched.
//  - TR8-Menu-Hook hooks the game's own Present function, not vt[42]; each ASI
//    owns its ImGui context, and ours never writes imgui.ini.
typedef HRESULT (STDMETHODCALLTYPE *EndSceneFn)(IDirect3DDevice9*);
typedef HRESULT (STDMETHODCALLTYPE *ResetFn)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
typedef HRESULT (STDMETHODCALLTYPE *CreateDeviceFn)(IDirect3D9*, UINT, D3DDEVTYPE, HWND, DWORD,
    D3DPRESENT_PARAMETERS*, IDirect3DDevice9**);
typedef IDirect3D9* (WINAPI *Direct3DCreate9Fn)(UINT);
typedef DWORD (WINAPI *XInputGetStateFn)(DWORD, XINPUT_STATE*);

struct DeviceVtSlot {
    IDirect3DDevice9* dev;
    void** vtbl;
    EndSceneFn origEndScene;
    ResetFn origReset;
};
static DeviceVtSlot g_vtSlots[8];
static volatile LONG g_vtSlotCount = 0;
static LONG g_vtNextEvict = 0;
static CRITICAL_SECTION g_vtLock;
static bool g_vtLockInit = false;
static CreateDeviceFn g_createDeviceOrig = nullptr;
static EndSceneFn g_endSceneOrigFallback = nullptr;
static ResetFn g_resetOrigFallback = nullptr;
// tru.exe PCDeviceManager pointer (pattern A1? no: 8B 0D ?? ?? ?? ?? at VA 0x478640,
// operand -> 0xad75e4; manager + 0x20 = current IDirect3DDevice9*, same field
// TR8-Menu-Hook reads). Only used by the watchdog to avoid touching stale devices.
static const DWORD kAddrDeviceManagerGlobal = 0xad75e4;
static const DWORD kOffDeviceManagerDevice = 0x20;

static bool g_overlayEnabled = true;
static bool g_toastEnabled = true;
static bool g_toastSoundEnabled = true;
static int g_toastMs = 8000;
static bool g_padComboEnabled = true;
static bool g_overlayStartOpen = false;
static int g_overlayToggleVk = VK_F1; // F1 default: F6 is TruPhotoMode (#153)
static volatile LONG g_overlayHookInstalled = 0;
static volatile LONG g_overlayInited = 0;
static volatile LONG g_overlayInitFailed = 0;
static HMODULE g_xinputDll = nullptr;
static void* g_xinputGetState = nullptr;
static bool g_prevPadComboDown = false;
static LONG g_renderFrames = 0;
static DWORD g_lastFgPidLogged = 0xFFFFFFFFu;
static bool g_padConnected[4] = { false, false, false, false };
static ULONGLONG g_padNextProbe[4] = { 0, 0, 0, 0 };
static WORD g_lastPadButtons[4] = { 0, 0, 0, 0 };
static const ULONGLONG kPadProbeIntervalMs = 2000;
static IDirect3DDevice9* g_overlayDevice = nullptr;
static HWND g_overlayHwnd = nullptr;
static volatile bool g_menuOpen = false;
static bool g_prevToggleDown = false;
static int g_menuTab = 0; // 0 = Base, 1 = DLC1, 2 = DLC2
static bool g_prevTabLeft = false;
static bool g_prevTabRight = false;
static float g_panelScroll[3] = { 0.0f, 0.0f, 0.0f };
static const int kInputKeyboard = 0;
static const int kInputPad = 1;
static volatile LONG g_lastInputDevice = kInputKeyboard;
static volatile ULONGLONG g_lastInputActivityTick = 0;
static WNDPROC g_prevWndProc = nullptr;
static bool g_wndProcHooked = false;
static volatile LONG g_pendingWheelDelta = 0;
static float g_uiBuiltScale = 0.0f;
static ImFont* g_fontTitle = nullptr;
static ImFont* g_fontHeader = nullptr;
static ImFont* g_fontSub = nullptr;
static ImFont* g_fontBody = nullptr;
static ImFont* g_fontBodyDlc = nullptr;
static ImFont* g_fontBodyBold = nullptr;
static ImFont* g_fontSmall = nullptr;
static ImFont* g_fontDescDlc = nullptr;
static ImFont* g_fontScore = nullptr;
static ImFont* g_fontBadge = nullptr;
static ImFont* g_fontHint = nullptr;
static ImFont* g_fontKeycap = nullptr;
static ImFont* g_fontStatus = nullptr;
static ImFont* g_fontNote = nullptr;
static ImFont* g_fontToastSmall = nullptr;

// TRU menu font, loaded at runtime from the player's own mods\generalbank.drm
// (font metrics resource 46, texture page 0 id 109). Nothing from the game is
// embedded in this DLL; if the file cannot be read the Windows TTF fallback is used.
struct UiGameGlyph {
    uint16_t adv;
    uint16_t x;
    uint16_t y;
};
static UiGameGlyph g_uiGlyphs[128];
static bool g_uiGlyphOk[128];
static IDirect3DTexture9* g_uiFontTex = nullptr;
static IDirect3DDevice9* g_uiFontTexDev = nullptr;
static float g_uiFontCellH = 46.0f;
static float g_uiFontAtlasW = 1024.0f;
static float g_uiFontAtlasH = 256.0f;
static bool g_uiFontReady = false;
static volatile LONG g_uiFontLoading = 0;
static void ReleaseGameFontTexture();
static bool LoadGameFontAssets(IDirect3DDevice9* dev);
static void UiText(ImDrawList* dl, ImFont* fallback, ImVec2 pos, float cellPx, ImU32 col, const char* text);
static float UiTextWidth(ImFont* fallback, float cellPx, const char* text);
static float CalcScale(const ImVec2& disp);
static int UiDrawPx(float basePx, float s);
static void BuildUiFonts(float scale);
static void NoteInputDevice(int device);
static int EffectivePromptDevice(void);

// Achievement icons: 42 64x64 PNGs + XITB name table live in the Xbox 360 Title
// Update PE (OPEN-THIS.pe). Loaded at runtime from the path in [Overlay] XboxTU;
// no icon bytes are embedded in this DLL.
struct UiIconEntry {
    int id;
    float u0, v0, u1, v1;
    bool valid;
};
static UiIconEntry g_uiIcons[64];
static IDirect3DTexture9* g_uiIconTex = nullptr;
static IDirect3DDevice9* g_uiIconTexDev = nullptr;
static bool g_uiIconsReady = false;
static int g_uiIconCount = 0;
static char g_xboxTuPath[MAX_PATH];
static char g_iconDir[MAX_PATH];
static char g_toastSoundFile[MAX_PATH];
static volatile LONG g_uiIconsLoading = 0;
static void ReleaseAchievementIcons();
static bool LoadAchievementIcons(IDirect3DDevice9* dev);
static const UiIconEntry* FindUiIcon(int imageId);
static bool DrawAchievementIcon(ImDrawList* dl, int imageId, float x, float y, float size, ImU32 tint);

struct ActiveToast {
    char name[80];
    int score;
    int imageId;
    ULONGLONG start;
};
static ActiveToast g_activeToasts[4];
static int g_activeToastCount = 0;

static ImU32 Col(unsigned r, unsigned g, unsigned b, unsigned a) {
    return IM_COL32(r & 255u, g & 255u, b & 255u, a & 255u);
}

static void PlayToastSound(int kind);
static void DrainPendingToasts() {
    if (!g_toastLockInit) return;
    int playSoundKind = -1;
    EnterCriticalSection(&g_toastLock);
    while (g_pendingHead != g_pendingTail) {
        PendingToast& p = g_pendingToasts[g_pendingHead & 31];
        if (g_activeToastCount < 4) {
            ActiveToast& a = g_activeToasts[g_activeToastCount++];
            strcpy_s(a.name, sizeof(a.name), p.name);
            a.score = p.score;
            a.imageId = p.imageId;
            a.start = GetTickCount64();
        } else {
            memmove(&g_activeToasts[0], &g_activeToasts[1], sizeof(ActiveToast) * 3);
            ActiveToast& a = g_activeToasts[3];
            strcpy_s(a.name, sizeof(a.name), p.name);
            a.score = p.score;
            a.imageId = p.imageId;
            a.start = GetTickCount64();
        }
        if (p.soundKind >= 0) playSoundKind = p.soundKind;
        ++g_pendingHead;
    }
    LeaveCriticalSection(&g_toastLock);
    if (playSoundKind >= 0 && g_toastSoundEnabled) PlayToastSound(playSoundKind);
}

static void DiscardPendingToasts() {
    if (!g_toastLockInit) return;
    EnterCriticalSection(&g_toastLock);
    g_pendingHead = g_pendingTail;
    LeaveCriticalSection(&g_toastLock);
    g_activeToastCount = 0;
}

static void InitOverlayForDevice(IDirect3DDevice9* dev);
static void RenderOverlayFrame(IDirect3DDevice9* dev);
static HRESULT STDMETHODCALLTYPE HookReset(IDirect3DDevice9* dev, D3DPRESENT_PARAMETERS* pp);
static HRESULT STDMETHODCALLTYPE HookEndScene(IDirect3DDevice9* dev);
static HRESULT STDMETHODCALLTYPE HookCreateDevice(IDirect3D9* self, UINT Adapter, D3DDEVTYPE DeviceType,
    HWND hFocusWindow, DWORD BehaviorFlags, D3DPRESENT_PARAMETERS* pp, IDirect3DDevice9** ppDev);

// Caller must hold g_vtLock.
static DeviceVtSlot* FindVtSlotLocked(void** vt) {
    LONG n = g_vtSlotCount;
    for (LONG i = 0; i < n && i < 8; ++i) {
        if (g_vtSlots[i].vtbl == vt) return &g_vtSlots[i];
    }
    return nullptr;
}

static void EnsureDeviceSlotHooksLocked(DeviceVtSlot& slot);
static void InstallDeviceHooks(IDirect3DDevice9* dev);

static IDirect3DDevice9* GetActiveGameDevice() {
    uint32_t mgr = 0;
    if (IsBadReadPtr((const void*)(uintptr_t)kAddrDeviceManagerGlobal, sizeof(mgr))) return nullptr;
    memcpy(&mgr, (const void*)(uintptr_t)kAddrDeviceManagerGlobal, sizeof(mgr));
    if (!mgr) return nullptr;
    uint32_t dev = 0;
    if (IsBadReadPtr((const void*)(uintptr_t)(mgr + kOffDeviceManagerDevice), sizeof(dev))) return nullptr;
    memcpy(&dev, (const void*)(uintptr_t)(mgr + kOffDeviceManagerDevice), sizeof(dev));
    if (!dev) return nullptr;
    return (IDirect3DDevice9*)(uintptr_t)dev;
}

static bool AddressInModule(const void* p, HMODULE mod) {
    if (!mod || !p) return false;
    const unsigned char* base = (const unsigned char*)mod;
    const IMAGE_DOS_HEADER* dos = (const IMAGE_DOS_HEADER*)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    const IMAGE_NT_HEADERS32* nt = (const IMAGE_NT_HEADERS32*)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
    uintptr_t a = (uintptr_t)p, b = (uintptr_t)base;
    return a >= b && a < b + (uintptr_t)nt->OptionalHeader.SizeOfImage;
}

// Caller must hold g_vtLock.
static void EnsureDeviceSlotHooksLocked(DeviceVtSlot& slot) {
    if (!slot.dev || !slot.vtbl) return;
    if (IsBadReadPtr(slot.dev, sizeof(void*))) return;
    void** vt = *reinterpret_cast<void***>(slot.dev);
    if (!vt || vt != slot.vtbl) return;
    HMODULE d3d = GetModuleHandleA("d3d9.dll");
    if (vt[42] != reinterpret_cast<void*>(&HookEndScene)) {
        // Only re-wrap a pristine d3d9 entry. If another ASI wrapped EndScene
        // after us, its saved inner target may be our HookEndScene; wrapping it
        // again would make the two hooks call each other until stack overflow.
        if (d3d && AddressInModule(vt[42], d3d)) {
            void* cur = vt[42];
            Log("overlay watchdog: EndScene vt[42] restored to %p; re-hooking", cur);
            DWORD oldProt = 0, tmp = 0;
            if (VirtualProtect(&vt[42], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProt)) {
                slot.origEndScene = reinterpret_cast<EndSceneFn>(cur);
                g_endSceneOrigFallback = slot.origEndScene;
                vt[42] = reinterpret_cast<void*>(&HookEndScene);
                VirtualProtect(&vt[42], sizeof(void*), oldProt, &tmp);
            }
        }
    }
    // Reset vt[16]: same rule: only re-wrap a pristine d3d9 implementation.
    if (vt[16] != reinterpret_cast<void*>(&HookReset)) {
        if (d3d && AddressInModule(vt[16], d3d)) {
            void* cur = vt[16];
            Log("overlay watchdog: Reset vt[16] restored to d3d9 original %p; re-hooking", cur);
            DWORD oldProt = 0, tmp = 0;
            if (VirtualProtect(&vt[16], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProt)) {
                slot.origReset = reinterpret_cast<ResetFn>(cur);
                g_resetOrigFallback = slot.origReset;
                vt[16] = reinterpret_cast<void*>(&HookReset);
                VirtualProtect(&vt[16], sizeof(void*), oldProt, &tmp);
            }
        }
    }
}

static DWORD WINAPI OverlayWatchdogThread(LPVOID) {
    Sleep(200);
    for (;;) {
        IDirect3DDevice9* active = GetActiveGameDevice();
        // Never fall back to a previously seen device: a probe device created
        // and released by another plugin at start-up may already be freed.
        if (active && !IsBadReadPtr(active, sizeof(void*)) && g_vtLockInit) {
            bool found = false;
            EnterCriticalSection(&g_vtLock);
            LONG n = g_vtSlotCount;
            for (LONG i = 0; i < n && i < 8; ++i) {
                if (g_vtSlots[i].dev == active) {
                    EnsureDeviceSlotHooksLocked(g_vtSlots[i]);
                    found = true;
                    break;
                }
            }
            LeaveCriticalSection(&g_vtLock);
            if (!found) InstallDeviceHooks(active);
        }
        Sleep(100);
    }
}

static void InstallDeviceHooks(IDirect3DDevice9* dev) {
    if (!dev || !g_vtLockInit) return;
    if (IsBadReadPtr(dev, sizeof(void*))) return;
    void** vt = *reinterpret_cast<void***>(dev);
    if (!vt) return;
    EnterCriticalSection(&g_vtLock);
    DeviceVtSlot* existing = FindVtSlotLocked(vt);
    if (existing) {
        // Same vtable for a (new) device instance: rebind the slot to the
        // current device and repair hooks if they were wiped.
        existing->dev = dev;
        EnsureDeviceSlotHooksLocked(*existing);
        LeaveCriticalSection(&g_vtLock);
        return;
    }
    LONG slotCount = g_vtSlotCount;
    bool reuse = slotCount >= 8;
    LONG idx = reuse ? g_vtNextEvict : slotCount;
    EndSceneFn endOrig = reinterpret_cast<EndSceneFn>(vt[42]);
    ResetFn resetOrig = reinterpret_cast<ResetFn>(vt[16]);
    // If this vtable was hooked earlier and its slot was evicted, never chain
    // the new slot back to our own hook.
    if (vt[42] == reinterpret_cast<void*>(&HookEndScene)) {
        if (!g_endSceneOrigFallback) { LeaveCriticalSection(&g_vtLock); return; }
        endOrig = g_endSceneOrigFallback;
    }
    if (vt[16] == reinterpret_cast<void*>(&HookReset)) {
        if (!g_resetOrigFallback) { LeaveCriticalSection(&g_vtLock); return; }
        resetOrig = g_resetOrigFallback;
    }
    DWORD oldEnd = 0, oldReset = 0, tmp = 0;
    if (!VirtualProtect(&vt[42], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldEnd)) {
        Log("overlay: VirtualProtect failed for EndScene vt[42] (%lu)", (unsigned long)GetLastError());
        LeaveCriticalSection(&g_vtLock);
        return;
    }
    if (!VirtualProtect(&vt[16], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldReset)) {
        VirtualProtect(&vt[42], sizeof(void*), oldEnd, &tmp);
        Log("overlay: VirtualProtect failed for Reset vt[16] (%lu)", (unsigned long)GetLastError());
        LeaveCriticalSection(&g_vtLock);
        return;
    }
    DeviceVtSlot& slot = g_vtSlots[idx];
    IDirect3DDevice9* prevDev = slot.dev;
    void** prevVt = slot.vtbl;
    // Publish the slot BEFORE writing the vtable entries: a Reset/EndScene
    // fired right after the hook write finds a fully populated slot.
    slot.dev = dev;
    slot.vtbl = vt;
    slot.origEndScene = endOrig;
    slot.origReset = resetOrig;
    if (reuse) {
        g_vtNextEvict = (g_vtNextEvict + 1) % 8;
    } else {
        g_vtSlotCount = slotCount + 1;
    }
    vt[42] = reinterpret_cast<void*>(&HookEndScene);
    vt[16] = reinterpret_cast<void*>(&HookReset);
    VirtualProtect(&vt[42], sizeof(void*), oldEnd, &tmp);
    VirtualProtect(&vt[16], sizeof(void*), oldReset, &tmp);
    g_endSceneOrigFallback = endOrig;
    g_resetOrigFallback = resetOrig;
    LeaveCriticalSection(&g_vtLock);
    if (reuse) {
        Log("overlay: vtable slot table full (8); reused slot %ld for dev=%p vt=%p (was dev=%p vt=%p)",
            idx, (void*)dev, (void*)vt, (void*)prevDev, (void*)prevVt);
    }
    Log("overlay: device hooks dev=%p vt=%p EndScene[42] orig=%p Reset[16] inner=%p (existing Reset hook stays in chain)",
        (void*)dev, (void*)vt, (void*)endOrig, (void*)resetOrig);
}

static HRESULT STDMETHODCALLTYPE HookReset(IDirect3DDevice9* dev, D3DPRESENT_PARAMETERS* pp) {
    ResetFn orig = nullptr;
    if (dev) {
        EnterCriticalSection(&g_vtLock);
        void** vt = *reinterpret_cast<void***>(dev);
        DeviceVtSlot* slot = vt ? FindVtSlotLocked(vt) : nullptr;
        orig = (slot && slot->origReset) ? slot->origReset : g_resetOrigFallback;
        LeaveCriticalSection(&g_vtLock);
    }
    if (!orig) return D3DERR_INVALIDCALL;
    bool ready = InterlockedCompareExchange(&g_overlayInited, 0, 0) != 0;
    if (ready) ImGui_ImplDX9_InvalidateDeviceObjects();
    HRESULT hr = orig(dev, pp);
    if (SUCCEEDED(hr) && ready) ImGui_ImplDX9_CreateDeviceObjects();
    Log("overlay: device Reset hr=0x%08lX (ImGui objects %s)", (unsigned long)hr,
        SUCCEEDED(hr) ? "recreated" : "left invalid");
    return hr;
}

static HRESULT STDMETHODCALLTYPE HookEndScene(IDirect3DDevice9* dev) {
    EndSceneFn orig = nullptr;
    if (dev) {
        EnterCriticalSection(&g_vtLock);
        void** vt = *reinterpret_cast<void***>(dev);
        DeviceVtSlot* slot = vt ? FindVtSlotLocked(vt) : nullptr;
        orig = (slot && slot->origEndScene) ? slot->origEndScene : g_endSceneOrigFallback;
        LeaveCriticalSection(&g_vtLock);
    }
    if (!InterlockedCompareExchange(&g_overlayInited, 0, 0) &&
        !InterlockedCompareExchange(&g_overlayInitFailed, 0, 0)) {
        InitOverlayForDevice(dev);
    } else if (InterlockedCompareExchange(&g_overlayInited, 0, 0) && dev && dev != g_overlayDevice) {
        Log("overlay: device pointer changed %p -> %p, rebinding DX9 backend", (void*)g_overlayDevice, (void*)dev);
        ReleaseGameFontTexture();
        ReleaseAchievementIcons();
        ImGui_ImplDX9_Shutdown();
        if (ImGui_ImplDX9_Init(dev)) {
            g_overlayDevice = dev;
            LoadGameFontAssets(dev);
            LoadAchievementIcons(dev);
        } else {
            Log("overlay: DX9 backend rebind failed; overlay disabled");
            InterlockedExchange(&g_overlayInited, 0);
            InterlockedExchange(&g_overlayInitFailed, 1);
        }
    }
    if (InterlockedCompareExchange(&g_overlayInited, 0, 0)) RenderOverlayFrame(dev);
    return orig ? orig(dev) : D3D_OK;
}

static HRESULT STDMETHODCALLTYPE HookCreateDevice(IDirect3D9* self, UINT Adapter, D3DDEVTYPE DeviceType,
    HWND hFocusWindow, DWORD BehaviorFlags, D3DPRESENT_PARAMETERS* pp, IDirect3DDevice9** ppDev) {
    if (!g_createDeviceOrig) return D3DERR_INVALIDCALL;
    HRESULT hr = g_createDeviceOrig(self, Adapter, DeviceType, hFocusWindow, BehaviorFlags, pp, ppDev);
    if (SUCCEEDED(hr) && ppDev && *ppDev) InstallDeviceHooks(*ppDev);
    return hr;
}

static ImFont* AddFontOrFallback(const char* fileName, float pixelSize, ImFont* fallback) {
    char path[MAX_PATH];
    sprintf_s(path, sizeof(path), "C:\\Windows\\Fonts\\%s", fileName);
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) return fallback;
    ImFont* f = ImGui::GetIO().Fonts->AddFontFromFileTTF(path, pixelSize);
    return f ? f : fallback;
}

// Base pixel sizes at 1080p (scale 1.0). Descriptions are 22 px base / 24 px
// DLC, above the 22 px readability target; everything else scales from these.
static const float kUiTitlePx = 46.0f;
static const float kUiSubPx = 20.0f;
static const float kUiHeaderPx = 26.0f;
static const float kUiNamePx = 28.0f;
static const float kUiNameDlcPx = 30.0f;
static const float kUiDescPx = 22.0f;
static const float kUiDescDlcPx = 24.0f;
static const float kUiScorePx = 20.0f;
static const float kUiBadgePx = 18.0f;
static const float kUiHintPx = 20.0f;
static const float kUiKeycapPx = 18.0f;
static const float kUiStatusPx = 20.0f;
static const float kUiNotePx = 17.0f;
static const float kUiToastLabelPx = 18.0f;
static const float kUiToastNamePx = 24.0f;
static const SHORT kUiPadStickThreshold = 12000;

static int UiDrawPx(float basePx, float s) {
    int px = (int)(basePx * s + 0.5f);
    if (px < 8) px = 8;
    return px;
}

// Builds every fallback TTF at its actual drawn pixel size for this scale.
// ImGui fonts are fixed-size atlases, so the size passed here must match the
// size passed to UiText / UiTextWidth (both come from UiDrawPx).
static void BuildUiFonts(float scale) {
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->Clear();
    ImFont* def = io.Fonts->AddFontDefault();
    g_fontTitle = AddFontOrFallback("georgiab.ttf", (float)UiDrawPx(kUiTitlePx, scale), def);
    g_fontHeader = AddFontOrFallback("segoeuib.ttf", (float)UiDrawPx(kUiHeaderPx, scale), def);
    g_fontSub = AddFontOrFallback("segoeui.ttf", (float)UiDrawPx(kUiSubPx, scale), def);
    g_fontBody = AddFontOrFallback("segoeui.ttf", (float)UiDrawPx(kUiNamePx, scale), def);
    g_fontBodyDlc = AddFontOrFallback("segoeui.ttf", (float)UiDrawPx(kUiNameDlcPx, scale), g_fontBody);
    g_fontBodyBold = AddFontOrFallback("segoeuib.ttf", (float)UiDrawPx(kUiToastNamePx, scale), def);
    g_fontSmall = AddFontOrFallback("segoeui.ttf", (float)UiDrawPx(kUiDescPx, scale), def);
    g_fontDescDlc = AddFontOrFallback("segoeui.ttf", (float)UiDrawPx(kUiDescDlcPx, scale), def);
    g_fontScore = AddFontOrFallback("segoeuib.ttf", (float)UiDrawPx(kUiScorePx, scale), def);
    g_fontBadge = AddFontOrFallback("segoeuib.ttf", (float)UiDrawPx(kUiBadgePx, scale), def);
    g_fontHint = AddFontOrFallback("segoeuib.ttf", (float)UiDrawPx(kUiHintPx, scale), def);
    g_fontKeycap = AddFontOrFallback("segoeuib.ttf", (float)UiDrawPx(kUiKeycapPx, scale), def);
    g_fontStatus = AddFontOrFallback("segoeui.ttf", (float)UiDrawPx(kUiStatusPx, scale), def);
    g_fontNote = AddFontOrFallback("segoeui.ttf", (float)UiDrawPx(kUiNotePx, scale), def);
    g_fontToastSmall = AddFontOrFallback("segoeuib.ttf", (float)UiDrawPx(kUiToastLabelPx, scale), def);
    g_uiBuiltScale = scale;
}

static bool AnyPadConnected(void) {
    for (int i = 0; i < 4; ++i)
        if (g_padConnected[i]) return true;
    return false;
}

static void NoteInputDevice(int device) {
    if (device != kInputKeyboard && device != kInputPad) return;
    LONG prev = InterlockedExchange(&g_lastInputDevice, (LONG)device);
    g_lastInputActivityTick = GetTickCount64();
    if (prev != device)
        Log("overlay: prompt device %s", device == kInputPad ? "pad" : "keyboard");
}

static int EffectivePromptDevice(void) {
    if ((int)g_lastInputDevice == kInputPad && g_padComboEnabled && AnyPadConnected()) return kInputPad;
    return kInputKeyboard;
}

static LRESULT CALLBACK OverlayWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_MOUSEWHEEL:
        InterlockedExchangeAdd(&g_pendingWheelDelta, (LONG)(short)HIWORD(wParam));
        NoteInputDevice(kInputKeyboard);
        break;
    // Passive mouse moves (including the game recentering its cursor) must not
    // flip footer prompts away from a connected pad; buttons/wheel/keys do.
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
        NoteInputDevice(kInputKeyboard);
        break;
    default:
        break;
    }
    if (g_prevWndProc) {
        if (IsWindowUnicode(hwnd)) return CallWindowProcW(g_prevWndProc, hwnd, msg, wParam, lParam);
        return CallWindowProcA(g_prevWndProc, hwnd, msg, wParam, lParam);
    }
    if (IsWindowUnicode(hwnd)) return DefWindowProcW(hwnd, msg, wParam, lParam);
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

static bool InstallOverlayHook() {
    HMODULE d3d = GetModuleHandleA("d3d9.dll");
    if (!d3d) d3d = LoadLibraryA("d3d9.dll");
    if (!d3d) { Log("overlay: d3d9.dll not available"); return false; }
    Direct3DCreate9Fn create9 = reinterpret_cast<Direct3DCreate9Fn>(GetProcAddress(d3d, "Direct3DCreate9"));
    if (!create9) { Log("overlay: Direct3DCreate9 export not found"); return false; }
    IDirect3D9* api = create9(D3D_SDK_VERSION);
    if (!api) { Log("overlay: Direct3DCreate9 failed"); return false; }
    void** vt = *reinterpret_cast<void***>(api);
    if (!vt) { api->Release(); Log("overlay: IDirect3D9 vtable null"); return false; }
    CreateDeviceFn orig = reinterpret_cast<CreateDeviceFn>(vt[16]);
    DWORD oldProt = 0, tmp = 0;
    if (!VirtualProtect(&vt[16], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProt)) {
        api->Release();
        Log("overlay: VirtualProtect failed for IDirect3D9::CreateDevice vt[16] (%lu)", (unsigned long)GetLastError());
        return false;
    }
    g_createDeviceOrig = orig;
    vt[16] = reinterpret_cast<void*>(&HookCreateDevice);
    VirtualProtect(&vt[16], sizeof(void*), oldProt, &tmp);
    api->Release();
    Log("overlay: IDirect3D9::CreateDevice vt[16] wrapped at %p (inner=%p; gamma CreateDevice hook stays in chain)",
        (void*)&vt[16], (void*)orig);
    HANDLE wd = CreateThread(nullptr, 0, OverlayWatchdogThread, nullptr, 0, nullptr);
    if (wd) CloseHandle(wd);
    if (g_padComboEnabled) {
        const char* names[3] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" };
        for (int i = 0; i < 3 && !g_xinputGetState; ++i) {
            HMODULE x = LoadLibraryA(names[i]);
            if (!x) continue;
            FARPROC p = GetProcAddress(x, "XInputGetState");
            if (p) {
                g_xinputDll = x;
                g_xinputGetState = reinterpret_cast<void*>(p);
                Log("overlay: controller combo Back+Start enabled via %s", names[i]);
                break;
            }
            FreeLibrary(x);
        }
        if (!g_xinputGetState) Log("overlay: XInput not available; pad Back+Start combo disabled");
    }
    return orig != nullptr;
}

static void InitOverlayForDevice(IDirect3DDevice9* dev) {
    if (!dev) { InterlockedExchange(&g_overlayInitFailed, 1); return; }
    HWND hwnd = nullptr;
    D3DDEVICE_CREATION_PARAMETERS cp;
    ZeroMemory(&cp, sizeof(cp));
    if (SUCCEEDED(dev->GetCreationParameters(&cp))) hwnd = cp.hFocusWindow;
    if (!hwnd) hwnd = GetForegroundWindow();
    if (!hwnd) { Log("overlay: no game window for ImGui"); InterlockedExchange(&g_overlayInitFailed, 1); return; }
    g_overlayDevice = dev;
    g_overlayHwnd = hwnd;
    float uiScale = 1.0f;
    RECT initRc = {};
    if (GetClientRect(hwnd, &initRc)) {
        ImVec2 initDisp((float)(initRc.right - initRc.left), (float)(initRc.bottom - initRc.top));
        if (initDisp.x >= 320.0f && initDisp.y >= 240.0f) uiScale = CalcScale(initDisp);
    }
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    BuildUiFonts(uiScale);
    Log("overlay: UI scale=%.3f fonts title=%dpx header=%dpx name=%dpx desc=%dpx keycap=%dpx",
        uiScale, UiDrawPx(kUiTitlePx, uiScale), UiDrawPx(kUiHeaderPx, uiScale),
        UiDrawPx(kUiNamePx, uiScale), UiDrawPx(kUiDescPx, uiScale), UiDrawPx(kUiKeycapPx, uiScale));
    if (!ImGui_ImplWin32_Init(hwnd)) {
        Log("overlay: ImGui_ImplWin32_Init failed");
        InterlockedExchange(&g_overlayInitFailed, 1);
        return;
    }
    if (!ImGui_ImplDX9_Init(dev)) {
        Log("overlay: ImGui_ImplDX9_Init failed");
        ImGui_ImplWin32_Shutdown();
        InterlockedExchange(&g_overlayInitFailed, 1);
        return;
    }
    if (!g_wndProcHooked) {
        SetLastError(0);
        LONG_PTR prevProc = SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)&OverlayWndProc);
        if (prevProc) {
            g_prevWndProc = (WNDPROC)prevProc;
            g_wndProcHooked = true;
        } else {
            Log("overlay: WndProc subclass failed (err=%lu); mouse wheel scroll disabled",
                (unsigned long)GetLastError());
        }
    }
    LoadGameFontAssets(dev);
    LoadAchievementIcons(dev);
    InterlockedExchange(&g_overlayInited, 1);
    RECT rc;
    if (GetClientRect(hwnd, &rc)) {
        Log("overlay: ready dev=%p hwnd=%p client=%ldx%ld toggleVk=0x%02X toast=%d",
            (void*)dev, (void*)hwnd, (long)(rc.right - rc.left), (long)(rc.bottom - rc.top),
            g_overlayToggleVk, g_toastEnabled ? 1 : 0);
    } else {
        Log("overlay: ready dev=%p hwnd=%p toggleVk=0x%02X toast=%d", (void*)dev, (void*)hwnd,
            g_overlayToggleVk, g_toastEnabled ? 1 : 0);
    }
}

// ---- runtime load of the TRU menu font from the player's own generalbank.drm ----
static unsigned char* ReadWholeFileBounded(const char* path, size_t maxBytes, size_t* outLen) {
    *outLen = 0;
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f) return nullptr;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return nullptr; }
    long sz = ftell(f);
    if (sz <= 0 || (maxBytes != 0 && (size_t)sz > maxBytes) || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return nullptr;
    }
    unsigned char* buf = (unsigned char*)malloc((size_t)sz);
    if (!buf) { fclose(f); return nullptr; }
    size_t rd = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (rd != (size_t)sz) { free(buf); return nullptr; }
    *outLen = (size_t)sz;
    return buf;
}

static unsigned char* ReadWholeFile(const char* path, size_t* outLen) {
    return ReadWholeFileBounded(path, 0, outLen);
}

static bool AppendBytes(unsigned char*& out, size_t& used, size_t& cap, const void* data, size_t len) {
    if (used + len > cap) {
        size_t ncap = cap ? cap : 4u * 1024u * 1024u;
        while (ncap < used + len) ncap *= 2;
        unsigned char* nb = (unsigned char*)realloc(out, ncap);
        if (!nb) return false;
        out = nb;
        cap = ncap;
    }
    memcpy(out + used, data, len);
    used += len;
    return true;
}

static unsigned char* CdrmDecodeToMemory(const unsigned char* d, size_t len, size_t* outLen) {
    *outLen = 0;
    if (len < 16 || memcmp(d, "CDRM", 4) != 0) return nullptr;
    uint32_t n = 0;
    memcpy(&n, d + 8, 4);
    if (n == 0 || n > 100000) return nullptr;
    size_t pos = (16 + (size_t)n * 8 + 15) & ~(size_t)15;
    if (pos > len) return nullptr;
    unsigned char* out = nullptr;
    size_t used = 0, cap = 0;
    for (uint32_t i = 0; i < n; ++i) {
        uint32_t u = 0, c = 0;
        memcpy(&u, d + 16 + (size_t)i * 8, 4);
        memcpy(&c, d + 20 + (size_t)i * 8, 4);
        if (pos + c > len) { free(out); return nullptr; }
        const unsigned char* blk = d + pos;
        if ((u & 0xffu) == 2) {
            size_t olen = 0;
            void* dec = tinfl_decompress_mem_to_heap(blk, c, &olen, TINFL_FLAG_PARSE_ZLIB_HEADER);
            if (!dec) { free(out); return nullptr; }
            bool ok = AppendBytes(out, used, cap, dec, olen);
            free(dec);
            if (!ok) { free(out); return nullptr; }
        } else if (!AppendBytes(out, used, cap, blk, c)) {
            free(out);
            return nullptr;
        }
        pos = (pos + c + 15) & ~(size_t)15;
    }
    *outLen = used;
    return out;
}

// ---- unlock toast chime: runtime decode from the player's own DRMs or WAV ----
// Nothing from the game's audio or any user sound file is embedded. The default
// chime is read from mods\dlc2_checkpoint.drm (or generalbank.drm as fallback)
// at runtime, decoded from mono FMOD IMA ADPCM FSB4 into 16-bit PCM. An optional
// [Overlay] ToastSoundFile= WAV (the player's own file) replaces it for all
// unlocks when present and valid. Both routes play through WinMM waveOut.
struct ToastPcm {
    short* samples;
    int count;      // sample frames (per channel)
    int rate;
    int channels;
};

static bool IsToastSoundPathAbsolute(const char* path) {
    if (!path || !path[0]) return false;
    if (path[0] == '\\' || path[0] == '/') return true;
    if (((path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z')) &&
        path[1] == ':') return true;
    return false;
}

static void CleanToastSoundFileSetting(const char* in, char* out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = 0;
    if (!in) return;
    const char* s = in;
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') ++s;
    const char* e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n')) --e;
    if (e - s >= 2 && s[0] == '"' && e[-1] == '"') {
        ++s;
        --e;
        while (s < e && (*s == ' ' || *s == '\t')) ++s;
        while (e > s && (e[-1] == ' ' || e[-1] == '\t')) --e;
    }
    size_t n = (size_t)(e - s);
    if (n >= cap) n = cap - 1;
    if (n) memcpy(out, s, n);
    out[n] = 0;
}

static bool ResolveToastSoundFilePath(const char* configured, const char* gameDir,
                                      char* out, size_t cap) {
    if (!out || cap == 0) return false;
    out[0] = 0;
    char cleaned[MAX_PATH];
    CleanToastSoundFileSetting(configured, cleaned, sizeof(cleaned));
    if (!cleaned[0]) return false;
    if (IsToastSoundPathAbsolute(cleaned)) {
        if (strlen(cleaned) >= cap) return false;
        strcpy_s(out, cap, cleaned);
        return true;
    }
    if (!gameDir || !gameDir[0]) return false;
    size_t gl = strlen(gameDir);
    size_t pl = strlen(cleaned);
    if (gl + 1u + pl + 1u > cap) return false;
    if (gameDir[gl - 1] == '\\' || gameDir[gl - 1] == '/')
        sprintf_s(out, cap, "%s%s", gameDir, cleaned);
    else
        sprintf_s(out, cap, "%s\\%s", gameDir, cleaned);
    return true;
}
struct ToastSoundSource {
    const char* fileName;
    uint32_t waveId;
};

static int ToastSoundKindForPack(const char* pack) {
    return (pack && strcmp(pack, "dlc2") == 0) ? 1 : 0;
}

static int ToastSoundCandidates(int kind, ToastSoundSource* out, int maxOut) {
    if (!out || maxOut <= 0) return 0;
    int n = 0;
    if (kind == 1) {
        out[n++] = { "dlc2_checkpoint.drm", 926u };
        if (n < maxOut) out[n++] = { "generalbank.drm", 926u };
    } else {
        out[n++] = { "dlc2_checkpoint.drm", 4545u };
        if (n < maxOut) out[n++] = { "dlc2_checkpoint.drm", 926u };
        if (n < maxOut) out[n++] = { "generalbank.drm", 926u };
    }
    return n;
}

static const unsigned char* FindDrmSectionData(const unsigned char* drm, size_t dlen,
                                               unsigned char wantType, uint32_t wantId, size_t* outLen) {
    if (outLen) *outLen = 0;
    if (!drm || dlen < 24) return nullptr;
    int32_t namesz = 0, padsz = 0;
    uint32_t nsec = 0;
    memcpy(&namesz, drm + 4, 4);
    memcpy(&padsz, drm + 8, 4);
    memcpy(&nsec, drm + 20, 4);
    if (namesz < 0 || padsz < 0 || nsec == 0 || nsec > 100000) return nullptr;
    size_t p = 24u + (size_t)nsec * 20u;
    if (p > dlen) return nullptr;
    size_t namepad = (size_t)namesz + (size_t)padsz;
    if (namepad > dlen - p) return nullptr;
    p += namepad;
    for (uint32_t i = 0; i < nsec; ++i) {
        const unsigned char* rec = drm + 24u + (size_t)i * 20u;
        int32_t ssize = 0;
        uint32_t packed = 0, sid = 0;
        memcpy(&ssize, rec, 4);
        uint8_t stype = rec[4];
        memcpy(&packed, rec + 8, 4);
        memcpy(&sid, rec + 12, 4);
        if (ssize < 0) return nullptr;
        size_t reloc = (size_t)(packed >> 8);
        if (reloc > dlen - p) return nullptr;
        p += reloc;
        if ((size_t)ssize > dlen - p) return nullptr;
        if (stype == wantType && sid == wantId) {
            if (outLen) *outLen = (size_t)ssize;
            return drm + p;
        }
        p += (size_t)ssize;
    }
    return nullptr;
}

static const int kImaStepTable[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31,
    34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
    157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658,
    724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024,
    3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899,
    15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767,
};
static const int kImaIndexTable[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };

static bool DecodeFsb4ImaToPcm(const unsigned char* fsb, size_t len,
                               short** outSamples, int* outCount, int* outRate) {
    if (outSamples) *outSamples = nullptr;
    if (outCount) *outCount = 0;
    if (outRate) *outRate = 0;
    if (!fsb || len < 0x30u || memcmp(fsb, "FSB4", 4) != 0) return false;
    uint32_t n = 0, shsz = 0, dsz = 0;
    memcpy(&n, fsb + 4, 4);
    memcpy(&shsz, fsb + 8, 4);
    memcpy(&dsz, fsb + 12, 4);
    if (n != 1 || shsz < 72u) return false;
    if ((size_t)shsz > len - 0x30u) return false;
    const unsigned char* h = fsb + 0x30u;
    uint32_t length = 0, deffreq = 0;
    uint16_t nch = 0;
    memcpy(&length, h + 32, 4);
    memcpy(&deffreq, h + 52, 4);
    memcpy(&nch, h + 62, 2);
    if (length == 0 || length > 2000000u || nch != 1 || deffreq < 8000 || deffreq > 96000) return false;
    size_t dataOff = 0x30u + (size_t)shsz;
    if ((size_t)dsz > len - dataOff) return false;
    size_t nblocks = ((size_t)length + 63u) / 64u;
    size_t need = nblocks * 36u;
    if (need > (size_t)dsz || (size_t)dsz - need >= 36u) return false;
    short* pcm = (short*)malloc((size_t)length * sizeof(short));
    if (!pcm) return false;
    const unsigned char* data = fsb + dataOff;
    size_t oi = 0;
    for (size_t bi = 0; bi < nblocks && oi < (size_t)length; ++bi) {
        const unsigned char* b = data + bi * 36u;
        int pred = (int)(int16_t)(uint16_t)((unsigned)b[0] | ((unsigned)b[1] << 8));
        int idx = b[2] > 88u ? 88 : (int)b[2];
        pcm[oi++] = (short)pred;
        const unsigned char* nib = b + 4;
        for (int k = 0; k < 63 && oi < (size_t)length; ++k) {
            int code = (k & 1) ? (nib[k >> 1] >> 4) : (nib[k >> 1] & 15);
            int step = kImaStepTable[idx];
            int diff = step >> 3;
            if (code & 1) diff += step >> 2;
            if (code & 2) diff += step >> 1;
            if (code & 4) diff += step;
            pred += (code & 8) ? -diff : diff;
            if (pred > 32767) pred = 32767;
            else if (pred < -32768) pred = -32768;
            idx += kImaIndexTable[code & 7];
            if (idx < 0) idx = 0;
            else if (idx > 88) idx = 88;
            pcm[oi++] = (short)pred;
        }
    }
    if (outSamples) *outSamples = pcm; else free(pcm);
    if (outCount) *outCount = (int)length;
    if (outRate) *outRate = (int)deffreq;
    return true;
}

static bool DecodeWaveSectionToPcm(const unsigned char* sec, size_t secLen,
                                   short** outSamples, int* outCount, int* outRate) {
    if (outSamples) *outSamples = nullptr;
    if (outCount) *outCount = 0;
    if (outRate) *outRate = 0;
    if (!sec || secLen <= 16u) return false;
    uint32_t preRate = 0;
    memcpy(&preRate, sec, 4);
    if (!DecodeFsb4ImaToPcm(sec + 16u, secLen - 16u, outSamples, outCount, outRate)) return false;
    if (preRate != 0 && outRate && (uint32_t)*outRate != preRate) {
        if (outSamples) { free(*outSamples); *outSamples = nullptr; }
        if (outCount) *outCount = 0;
        if (outRate) *outRate = 0;
        return false;
    }
    return true;
}

static const unsigned int kToastSoundMaxFileBytes = 32u * 1024u * 1024u;
static const unsigned int kToastSoundMaxSeconds = 30u;

struct WavFormatInfo {
    uint16_t channels;
    uint32_t rate;
    uint16_t blockAlign;
    uint16_t bits;
    bool isFloat;
};

static uint16_t ReadLe16(const unsigned char* p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t ReadLe32(const unsigned char* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static bool ParseWavFormat(const unsigned char* p, size_t size, WavFormatInfo* out) {
    if (!p || size < 16u || !out) return false;
    memset(out, 0, sizeof(*out));
    uint16_t tag = ReadLe16(p);
    uint16_t channels = ReadLe16(p + 2u);
    uint32_t rate = ReadLe32(p + 4u);
    uint16_t align = ReadLe16(p + 12u);
    uint16_t bits = ReadLe16(p + 14u);
    bool isFloat = false;
    if (tag == 1u) {
        isFloat = false;
    } else if (tag == 3u) {
        isFloat = true;
    } else if (tag == 0xFFFEu) {
        if (size < 40u) return false;
        uint16_t cb = ReadLe16(p + 16u);
        if (cb < 22u || size < 18u + (size_t)cb) return false;
        uint32_t subTag = ReadLe32(p + 24u);
        static const unsigned char kSubformatTail[12] = {
            0x00, 0x00, 0x10, 0x00, 0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71
        };
        if (memcmp(p + 28u, kSubformatTail, sizeof(kSubformatTail)) != 0) return false;
        if (subTag == 1u) isFloat = false;
        else if (subTag == 3u) isFloat = true;
        else return false;
    } else {
        return false;
    }
    if (channels < 1u || channels > 2u) return false;
    if (rate < 8000u || rate > 192000u) return false;
    if (isFloat) {
        if (bits != 32u) return false;
    } else {
        if (!(bits == 8u || bits == 16u || bits == 24u || bits == 32u)) return false;
    }
    uint16_t expectAlign = (uint16_t)(channels * (bits / 8u));
    if (align != expectAlign) return false;
    out->channels = channels;
    out->rate = rate;
    out->blockAlign = align;
    out->bits = bits;
    out->isFloat = isFloat;
    return true;
}

static bool DecodeWavToPcm(const unsigned char* data, size_t len,
                           short** outSamples, int* outFrames, int* outRate, int* outChannels) {
    if (outSamples) *outSamples = nullptr;
    if (outFrames) *outFrames = 0;
    if (outRate) *outRate = 0;
    if (outChannels) *outChannels = 0;
    if (!data || len < 12u) return false;
    if (memcmp(data, "RIFF", 4) != 0 || memcmp(data + 8u, "WAVE", 4) != 0) return false;
    uint32_t riffSize = ReadLe32(data + 4u);
    if (riffSize < 4u) return false;
    if ((uint64_t)riffSize + 8ULL > (uint64_t)len) return false;
    size_t limit = (size_t)riffSize + 8u;
    WavFormatInfo fmt;
    memset(&fmt, 0, sizeof(fmt));
    bool haveFmt = false, haveData = false;
    size_t dataOff = 0, dataLen = 0;
    size_t pos = 12u;
    while (limit - pos >= 8u) {
        const unsigned char* cid = data + pos;
        uint32_t csz = ReadLe32(data + pos + 4u);
        size_t body = pos + 8u;
        if ((uint64_t)csz > (uint64_t)(limit - body)) return false;
        if (memcmp(cid, "fmt ", 4) == 0) {
            if (!ParseWavFormat(data + body, (size_t)csz, &fmt)) return false;
            haveFmt = true;
        } else if (memcmp(cid, "data", 4) == 0) {
            if (!haveData) {
                dataOff = body;
                dataLen = (size_t)csz;
                haveData = true;
            }
        }
        size_t next = body + (size_t)csz;
        if ((csz & 1u) != 0u && next < limit) ++next;
        pos = next;
    }
    if (!haveFmt || !haveData || dataLen == 0) return false;
    size_t bytesPerSample = (size_t)fmt.bits / 8u;
    size_t align = (size_t)fmt.channels * bytesPerSample;
    if (align == 0 || (dataLen % align) != 0) return false;
    size_t frames = dataLen / align;
    if (frames == 0) return false;
    if ((uint64_t)frames > (uint64_t)fmt.rate * (uint64_t)kToastSoundMaxSeconds) return false;
    if (frames > 0x7FFFFFFFu) return false;
    if (frames > ((size_t)-1) / ((size_t)fmt.channels * sizeof(short))) return false;
    size_t total = frames * (size_t)fmt.channels;
    short* pcm = (short*)malloc(total * sizeof(short));
    if (!pcm) return false;
    const unsigned char* src = data + dataOff;
    size_t si = 0, oi = 0;
    if (!fmt.isFloat) {
        if (fmt.bits == 8u) {
            for (size_t i = 0; i < total; ++i)
                pcm[oi++] = (short)(((int)src[i] - 128) * 256);
        } else if (fmt.bits == 16u) {
            for (; si + 2u <= dataLen; si += 2u)
                pcm[oi++] = (short)(int16_t)ReadLe16(src + si);
        } else if (fmt.bits == 24u) {
            for (; si + 3u <= dataLen; si += 3u) {
                int32_t v = (int32_t)((uint32_t)src[si] |
                                      ((uint32_t)src[si + 1u] << 8) |
                                      ((uint32_t)src[si + 2u] << 16));
                if (v & 0x800000) v -= 0x1000000;
                pcm[oi++] = (short)(v >> 8);
            }
        } else {
            for (; si + 4u <= dataLen; si += 4u) {
                int32_t v = (int32_t)ReadLe32(src + si);
                pcm[oi++] = (short)(v >> 16);
            }
        }
    } else {
        for (; si + 4u <= dataLen; si += 4u) {
            uint32_t u = ReadLe32(src + si);
            float f = 0.0f;
            memcpy(&f, &u, sizeof(f));
            int s;
            if (f != f) s = 0;
            else if (f >= 1.0f) s = 32767;
            else if (f <= -1.0f) s = -32768;
            else {
                float x = f * 32768.0f;
                s = (int)(x >= 0.0f ? x + 0.5f : x - 0.5f);
                if (s > 32767) s = 32767;
                else if (s < -32768) s = -32768;
            }
            pcm[oi++] = (short)s;
        }
    }
    if (oi != total) { free(pcm); return false; }
    if (outSamples) *outSamples = pcm; else free(pcm);
    if (outFrames) *outFrames = (int)frames;
    if (outRate) *outRate = (int)fmt.rate;
    if (outChannels) *outChannels = (int)fmt.channels;
    return true;
}

static ToastPcm g_toastPcm[2] = { { nullptr, 0, 0, 1 }, { nullptr, 0, 0, 1 } };
static int g_toastPcmState[2] = { 0, 0 }; // 0 = not tried, 1 = ready, -1 = unavailable
static ToastPcm g_customToastPcm = { nullptr, 0, 0, 0 };
static volatile LONG g_customToastState = 0; // 0 = not tried, 1 = ready, -1 = unavailable
static CRITICAL_SECTION g_toastSoundLock;
static bool g_toastSoundLockInit = false;
static volatile LONG g_toastAudioFailLogged = 0;
static volatile LONG g_customToastFallbackLogged = 0;

static bool GetToastGameDir(char* out, size_t cap) {
    if (!out || cap == 0) return false;
    out[0] = 0;
    if (!g_logPath[0]) return false;
    char dir[MAX_PATH];
    strcpy_s(dir, sizeof(dir), g_logPath);
    char* slash = strrchr(dir, '\\');
    if (!slash) slash = strrchr(dir, '/');
    if (!slash) return false;
    *slash = 0;
    if (!dir[0] || strlen(dir) >= cap) return false;
    strcpy_s(out, cap, dir);
    return true;
}

static int ToastDurationMs(int frames, int rate) {
    if (frames <= 0 || rate <= 0) return 0;
    return (int)((ULONGLONG)frames * 1000ULL / (ULONGLONG)rate);
}

static bool LoadToastSoundPcm(int kind) {
    if (kind < 0 || kind > 1) return false;
    char dir[MAX_PATH];
    if (!GetToastGameDir(dir, sizeof(dir))) {
        Log("toast sound: cannot derive game folder from log path");
        return false;
    }
    ToastSoundSource cand[4];
    int nc = ToastSoundCandidates(kind, cand, 4);
    for (int i = 0; i < nc; ++i) {
        char path[MAX_PATH];
        sprintf_s(path, sizeof(path), "%s\\mods\\%s", dir, cand[i].fileName);
        size_t flen = 0;
        unsigned char* file = ReadWholeFile(path, &flen);
        if (!file) {
            Log("toast sound: cannot read %s (wave %u)", path, (unsigned)cand[i].waveId);
            continue;
        }
        size_t dlen = 0;
        unsigned char* drm = CdrmDecodeToMemory(file, flen, &dlen);
        free(file);
        if (!drm) {
            Log("toast sound: CDRM decode failed: %s", path);
            continue;
        }
        size_t secLen = 0;
        const unsigned char* sec = FindDrmSectionData(drm, dlen, 6, cand[i].waveId, &secLen);
        if (!sec) {
            free(drm);
            Log("toast sound: wave %u not found in %s", (unsigned)cand[i].waveId, path);
            continue;
        }
        short* pcm = nullptr;
        int count = 0, rate = 0;
        bool ok = DecodeWaveSectionToPcm(sec, secLen, &pcm, &count, &rate);
        free(drm);
        if (!ok || !pcm || count <= 0) {
            free(pcm);
            Log("toast sound: wave %u in %s is not a supported mono IMA ADPCM FSB4 wave",
                (unsigned)cand[i].waveId, path);
            continue;
        }
        g_toastPcm[kind].samples = pcm;
        g_toastPcm[kind].count = count;
        g_toastPcm[kind].rate = rate;
        g_toastPcm[kind].channels = 1;
        Log("toast sound: wave %u loaded from mods\\%s (samples=%d, rate=%d, %d ms)",
            (unsigned)cand[i].waveId, cand[i].fileName, count, rate, ToastDurationMs(count, rate));
        return true;
    }
    Log("toast sound: no usable wave for kind %d; unlock toasts stay silent", kind);
    return false;
}

static bool LoadCustomToastSoundPcm(void) {
    if (!g_toastSoundFile[0]) return false;
    char dir[MAX_PATH];
    if (!GetToastGameDir(dir, sizeof(dir))) {
        Log("toast sound: cannot derive game folder from log path");
        return false;
    }
    char path[MAX_PATH];
    if (!ResolveToastSoundFilePath(g_toastSoundFile, dir, path, sizeof(path))) {
        Log("toast sound: custom file path is invalid or too long: %s", g_toastSoundFile);
        return false;
    }
    size_t flen = 0;
    unsigned char* file = ReadWholeFileBounded(path, kToastSoundMaxFileBytes, &flen);
    if (!file) {
        Log("toast sound: cannot read custom file %s (missing, empty or over %u MB)", path,
            (unsigned)(kToastSoundMaxFileBytes / (1024u * 1024u)));
        return false;
    }
    short* pcm = nullptr;
    int frames = 0, rate = 0, channels = 0;
    bool ok = DecodeWavToPcm(file, flen, &pcm, &frames, &rate, &channels);
    free(file);
    if (!ok || !pcm || frames <= 0 || rate <= 0 || channels < 1 || channels > 2) {
        free(pcm);
        Log("toast sound: custom file %s is not a supported WAV (PCM 8/16/24/32-bit or 32-bit float, mono/stereo, max %u s)",
            path, (unsigned)kToastSoundMaxSeconds);
        return false;
    }
    g_customToastPcm.samples = pcm;
    g_customToastPcm.count = frames;
    g_customToastPcm.rate = rate;
    g_customToastPcm.channels = channels;
    Log("toast sound: custom file loaded from %s (rate=%d, channels=%d, frames=%d, %d ms)",
        path, rate, channels, frames, ToastDurationMs(frames, rate));
    return true;
}

static void EnsureToastSoundLoaded(int kind) {
    if (kind < 0 || kind > 1) return;
    if (g_toastSoundFile[0]) {
        if (g_customToastState == 1) return;
        if (g_customToastState == -1 && g_toastPcmState[kind] != 0) return;
    } else if (g_toastPcmState[kind] != 0) {
        return;
    }
    if (g_toastSoundLockInit) EnterCriticalSection(&g_toastSoundLock);
    if (g_toastSoundFile[0] && g_customToastState == 0) {
        bool ok = LoadCustomToastSoundPcm();
        InterlockedExchange(&g_customToastState, ok ? 1 : -1);
        if (!ok && InterlockedExchange(&g_customToastFallbackLogged, 1) == 0)
            Log("toast sound: custom sound unavailable; falling back to game chime");
    }
    bool customReady = g_toastSoundFile[0] && g_customToastState == 1;
    if (!customReady && g_toastPcmState[kind] == 0) {
        g_toastPcmState[kind] = LoadToastSoundPcm(kind) ? 1 : -1;
    }
    if (g_toastSoundLockInit) LeaveCriticalSection(&g_toastSoundLock);
}

static ToastPcm* ActiveToastPcm(int kind) {
    if (g_toastSoundFile[0] && g_customToastState == 1) return &g_customToastPcm;
    return &g_toastPcm[kind & 1];
}

static DWORD WINAPI ToastSoundThread(LPVOID param) {
    int kind = (int)(intptr_t)param;
    EnsureToastSoundLoaded(kind);
    ToastPcm* p = ActiveToastPcm(kind);
    if (!p->samples || p->count <= 0 || p->rate <= 0) return 0;
    int channels = (p->channels == 1 || p->channels == 2) ? p->channels : 1;
    WAVEFORMATEX wfx;
    ZeroMemory(&wfx, sizeof(wfx));
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = (WORD)channels;
    wfx.nSamplesPerSec = (DWORD)p->rate;
    wfx.wBitsPerSample = 16;
    wfx.nBlockAlign = (WORD)(channels * 2);
    wfx.nAvgBytesPerSec = (DWORD)((uint64_t)p->rate * (uint64_t)channels * 2ULL);
    HWAVEOUT h = nullptr;
    MMRESULT mr = waveOutOpen(&h, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL);
    if (mr != MMSYSERR_NOERROR || !h) {
        if (InterlockedExchange(&g_toastAudioFailLogged, 1) == 0)
            Log("toast sound: waveOutOpen failed (mmres=%lu); chime unavailable", (unsigned long)mr);
        return 0;
    }
    WAVEHDR hdr;
    ZeroMemory(&hdr, sizeof(hdr));
    hdr.lpData = (LPSTR)p->samples;
    hdr.dwBufferLength = (DWORD)((size_t)p->count * (size_t)channels * sizeof(short));
    mr = waveOutPrepareHeader(h, &hdr, sizeof(hdr));
    if (mr == MMSYSERR_NOERROR) {
        mr = waveOutWrite(h, &hdr, sizeof(hdr));
        if (mr == MMSYSERR_NOERROR) {
            DWORD durMs = (DWORD)ToastDurationMs(p->count, p->rate);
            ULONGLONG start = GetTickCount64();
            while ((hdr.dwFlags & WHDR_DONE) == 0 && GetTickCount64() - start < (ULONGLONG)durMs + 2000ULL)
                Sleep(20);
        }
        waveOutUnprepareHeader(h, &hdr, sizeof(hdr));
    }
    waveOutClose(h);
    return 0;
}

static void PlayToastSound(int kind) {
    if (!g_toastSoundEnabled) return;
    HANDLE th = CreateThread(nullptr, 0, ToastSoundThread, (LPVOID)(intptr_t)(kind & 1), 0, nullptr);
    if (th) CloseHandle(th);
}

static bool LoadGameFontFromDrm(const unsigned char* drm, size_t dlen, IDirect3DDevice9* dev) {
    if (dlen < 24) return false;
    int32_t namesz = 0, padsz = 0;
    uint32_t nsec = 0;
    memcpy(&namesz, drm + 4, 4);
    memcpy(&padsz, drm + 8, 4);
    memcpy(&nsec, drm + 20, 4);
    if (namesz < 0 || padsz < 0 || nsec == 0 || nsec > 100000) return false;
    size_t p = 24 + (size_t)nsec * 20 + (size_t)namesz + (size_t)padsz;
    if (p > dlen) return false;
    const unsigned char* fontData = nullptr;
    size_t fontLen = 0;
    const unsigned char* texData = nullptr;
    size_t texLen = 0;
    for (uint32_t i = 0; i < nsec; ++i) {
        const unsigned char* rec = drm + 24 + (size_t)i * 20;
        int32_t ssize = 0;
        memcpy(&ssize, rec, 4);
        uint8_t stype = rec[4];
        uint32_t packed = 0, sid = 0;
        memcpy(&packed, rec + 8, 4);
        memcpy(&sid, rec + 12, 4);
        if (ssize < 0) return false;
        size_t relocBytes = (size_t)(packed >> 8);
        if (p + relocBytes > dlen) return false;
        p += relocBytes;
        if (p + (size_t)ssize > dlen) return false;
        if (stype == 7 && sid == 46) { fontData = drm + p; fontLen = (size_t)ssize; }
        else if (stype == 5 && sid == 109) { texData = drm + p; texLen = (size_t)ssize; }
        p += (size_t)ssize;
    }
    if (!fontData || !texData) {
        Log("overlay font: resources 7:46 / 5:109 not found in generalbank");
        return false;
    }
    if (fontLen < 0x30 || texLen < 24 || memcmp(texData, "PCD9", 4) != 0) {
        Log("overlay font: unexpected font/texture resource header");
        return false;
    }
    uint16_t tw = 0, th = 0;
    uint32_t bpp = 0;
    memcpy(&tw, texData + 0x10, 2);
    memcpy(&th, texData + 0x12, 2);
    memcpy(&bpp, texData + 0x14, 4);
    if (tw == 0 || th == 0 || bpp != 32 || 24u + (size_t)tw * th * 4u > texLen) {
        Log("overlay font: unsupported page 0 texture (w=%u h=%u bpp=%u)", (unsigned)tw, (unsigned)th, (unsigned)bpp);
        return false;
    }
    uint8_t cellH = fontData[8];
    uint32_t gcount = 0;
    memcpy(&gcount, fontData + 0x0c, 4);
    size_t recStart = 0x30;
    size_t avail = (fontLen > recStart) ? (fontLen - recStart) / 12u : 0;
    if ((size_t)gcount < avail) avail = (size_t)gcount;
    memset(g_uiGlyphOk, 0, sizeof(g_uiGlyphOk));
    for (size_t i = 0; i < avail; ++i) {
        const unsigned char* r = fontData + recStart + i * 12;
        uint32_t ch = 0;
        memcpy(&ch, r, 4);
        if (ch < 0x20 || ch >= 0x7f) continue;
        uint16_t adv = 0, x = 0, y = 0;
        memcpy(&adv, r + 4, 2);
        memcpy(&x, r + 6, 2);
        memcpy(&y, r + 8, 2);
        if ((uint32_t)x + adv > tw || (uint32_t)y + cellH > th) continue;
        g_uiGlyphs[ch].adv = adv;
        g_uiGlyphs[ch].x = x;
        g_uiGlyphs[ch].y = y;
        g_uiGlyphOk[ch] = true;
    }
    IDirect3DTexture9* tex = nullptr;
    HRESULT hr = dev->CreateTexture(tw, th, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex, nullptr);
    if (FAILED(hr) || !tex) {
        Log("overlay font: CreateTexture %ux%u failed hr=0x%08lX", (unsigned)tw, (unsigned)th, (unsigned long)hr);
        return false;
    }
    D3DLOCKED_RECT lr;
    ZeroMemory(&lr, sizeof(lr));
    if (FAILED(tex->LockRect(0, &lr, nullptr, 0))) {
        tex->Release();
        Log("overlay font: LockRect failed");
        return false;
    }
    const unsigned char* px = texData + 24;
    for (uint32_t y = 0; y < th; ++y) {
        unsigned char* dst = (unsigned char*)lr.pBits + (size_t)y * (size_t)lr.Pitch;
        const unsigned char* src = px + (size_t)y * tw * 4u;
        for (uint32_t x = 0; x < tw; ++x) {
            dst[(size_t)x * 4u + 0] = 255;
            dst[(size_t)x * 4u + 1] = 255;
            dst[(size_t)x * 4u + 2] = 255;
            dst[(size_t)x * 4u + 3] = src[(size_t)x * 4u + 3];
        }
    }
    tex->UnlockRect(0);
    g_uiFontAtlasW = (float)tw;
    g_uiFontAtlasH = (float)th;
    g_uiFontCellH = (float)cellH;
    g_uiFontTex = tex;
    g_uiFontTexDev = dev;
    g_uiFontReady = true;
    int ascii = 0;
    for (int c = 0x20; c < 0x7f; ++c) if (g_uiGlyphOk[c]) ++ascii;
    Log("overlay font: TRU menu font loaded from mods\\generalbank.drm (tex=%ux%u, cellH=%u, ASCII glyphs=%d)",
        (unsigned)tw, (unsigned)th, (unsigned)cellH, ascii);
    return true;
}

static void ReleaseGameFontTexture() {
    if (g_uiFontTex) { g_uiFontTex->Release(); g_uiFontTex = nullptr; }
    g_uiFontTexDev = nullptr;
    g_uiFontReady = false;
}

static bool LoadGameFontAssets(IDirect3DDevice9* dev) {
    if (InterlockedExchange(&g_uiFontLoading, 1)) return false;
    ReleaseGameFontTexture();
    bool ok = false;
    char dir[MAX_PATH];
    strcpy_s(dir, sizeof(dir), g_logPath);
    char* slash = strrchr(dir, '\\');
    if (!slash) slash = strrchr(dir, '/');
    if (!slash) {
        Log("overlay font: cannot derive game folder from log path");
    } else {
        *slash = 0;
        char path[MAX_PATH];
        sprintf_s(path, sizeof(path), "%s\\mods\\generalbank.drm", dir);
        size_t flen = 0;
        unsigned char* file = ReadWholeFile(path, &flen);
        if (!file) {
            Log("overlay font: cannot read %s; using Windows TTF fallback", path);
        } else {
            size_t dlen = 0;
            unsigned char* drm = CdrmDecodeToMemory(file, flen, &dlen);
            free(file);
            if (!drm) {
                Log("overlay font: CDRM decode failed; using Windows TTF fallback");
            } else {
                ok = LoadGameFontFromDrm(drm, dlen, dev);
                free(drm);
            }
        }
    }
    if (!ok) Log("overlay font: TRU menu font not loaded; using Windows TTF fallback");
    InterlockedExchange(&g_uiFontLoading, 0);
    return ok;
}

static float GameTextWidthPx(const char* text, float cellPx) {
    float units = 0.0f;
    for (const unsigned char* p = (const unsigned char*)text; *p; ++p) {
        if (*p >= 0x20 && *p < 0x7f && g_uiGlyphOk[*p]) units += (float)g_uiGlyphs[*p].adv;
        else units += 12.0f;
    }
    return units * (cellPx / g_uiFontCellH);
}

static void GameTextDraw(ImDrawList* dl, ImVec2 pos, float cellPx, ImU32 col, const char* text) {
    if (!g_uiFontTex) return;
    float k = cellPx / g_uiFontCellH;
    float cx = pos.x, cy = pos.y;
    ImTextureID tid = (ImTextureID)(intptr_t)g_uiFontTex;
    for (const unsigned char* p = (const unsigned char*)text; *p; ++p) {
        unsigned char c = *p;
        const UiGameGlyph* g = (c >= 0x20 && c < 0x7f && g_uiGlyphOk[c]) ? &g_uiGlyphs[c] : nullptr;
        if (!g) { cx += 12.0f * k; continue; }
        if (g->adv) {
            // Inset by half a texel: glyphs are packed edge to edge in the
            // atlas, so sampling the cell border with linear filtering would
            // blend in the neighbouring glyph's first column (a stray |).
            float u0 = ((float)g->x + 0.5f) / g_uiFontAtlasW;
            float v0 = ((float)g->y + 0.5f) / g_uiFontAtlasH;
            float u1 = ((float)(g->x + g->adv) - 0.5f) / g_uiFontAtlasW;
            float v1 = ((float)((uint32_t)g->y + (uint32_t)g_uiFontCellH) - 0.5f) / g_uiFontAtlasH;
            dl->AddImage(tid, ImVec2(cx, cy), ImVec2(cx + (float)g->adv * k, cy + cellPx), ImVec2(u0, v0), ImVec2(u1, v1), col);
        }
        cx += (float)g->adv * k;
    }
}

// Achievement panel text uses the TRU menu font loaded at runtime from the
// player's own mods\generalbank.drm whenever it is available, like earlier
// builds. The bitmap atlas has fixed 46 px cells and is drawn scaled to the
// larger target sizes; the TTF fonts built at exact drawn pixel sizes are the
// fallback only when the player's game font cannot be loaded.
static bool UseGameFont(void) {
    return g_uiFontReady && g_uiFontTex != nullptr;
}

static float UiTextWidth(ImFont* fallback, float cellPx, const char* text) {
    if (UseGameFont()) return GameTextWidthPx(text, cellPx);
    return fallback ? fallback->CalcTextSizeA(cellPx, FLT_MAX, 0.0f, text).x : 0.0f;
}

static void UiText(ImDrawList* dl, ImFont* fallback, ImVec2 pos, float cellPx, ImU32 col, const char* text) {
    if (UseGameFont()) { GameTextDraw(dl, pos, cellPx, col, text); return; }
    if (fallback) dl->AddText(fallback, cellPx, pos, col, text);
}

// Draw fixed-column text clipped with an ellipsis when runtime Title Update
// strings are wider than their cell.
static void UiTextFitted(ImDrawList* dl, ImFont* fallback, ImVec2 pos, float cellPx, ImU32 col,
                         const char* text, float maxW) {
    if (!text || !text[0]) return;
    if (maxW <= 0.0f || UiTextWidth(fallback, cellPx, text) <= maxW) {
        UiText(dl, fallback, pos, cellPx, col, text);
        return;
    }
    char buf[640];
    size_t len = strlen(text);
    if (len >= sizeof(buf) - 4) len = sizeof(buf) - 4;
    memcpy(buf, text, len);
    buf[len] = 0;
    const char* ell = "...";
    float ellW = UiTextWidth(fallback, cellPx, ell);
    while (len > 0) {
        --len;
        buf[len] = 0;
        if (UiTextWidth(fallback, cellPx, buf) + ellW <= maxW) break;
    }
    if (len == 0) {
        UiText(dl, fallback, pos, cellPx, col, ell);
        return;
    }
    strcat_s(buf, sizeof(buf), ell);
    UiText(dl, fallback, pos, cellPx, col, buf);
}

// ---- achievement icons from the Xbox 360 Title Update PE (player-supplied path) ----
static uint32_t ReadBe32(const unsigned char* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static uint16_t ReadBe16(const unsigned char* p) {
    return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

static int PaethPredictor(int a, int b, int c) {
    int p = a + b - c;
    int pa = p - a; if (pa < 0) pa = -pa;
    int pb = p - b; if (pb < 0) pb = -pb;
    int pc = p - c; if (pc < 0) pc = -pc;
    if (pa <= pb && pa <= pc) return a;
    if (pb <= pc) return b;
    return c;
}

static unsigned char* DecodePngRgba(const unsigned char* png, size_t len, int* outW, int* outH) {
    *outW = 0; *outH = 0;
    static const unsigned char kSig[8] = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
    if (len < 8 || memcmp(png, kSig, 8) != 0) return nullptr;
    size_t pos = 8;
    uint32_t w = 0, h = 0;
    int bitDepth = 0, colorType = 0, interlace = 0;
    unsigned char* idat = nullptr;
    size_t idatLen = 0, idatCap = 0;
    while (pos + 12 <= len) {
        uint32_t clen = ReadBe32(png + pos);
        const unsigned char* ctype = png + pos + 4;
        const unsigned char* cdata = png + pos + 8;
        if ((size_t)clen + 12 > len - pos) break;
        if (memcmp(ctype, "IHDR", 4) == 0 && clen >= 13) {
            w = ReadBe32(cdata); h = ReadBe32(cdata + 4);
            bitDepth = cdata[8]; colorType = cdata[9]; interlace = cdata[12];
        } else if (memcmp(ctype, "IDAT", 4) == 0) {
            if (!AppendBytes(idat, idatLen, idatCap, cdata, clen)) { free(idat); return nullptr; }
        } else if (memcmp(ctype, "IEND", 4) == 0) {
            break;
        }
        pos += 12 + clen;
    }
    if (w == 0 || h == 0 || w > 256 || h > 256 || bitDepth != 8 ||
        (colorType != 2 && colorType != 6) || interlace != 0 || !idat) {
        free(idat);
        return nullptr;
    }
    size_t rawLen = 0;
    void* raw = tinfl_decompress_mem_to_heap(idat, idatLen, &rawLen, TINFL_FLAG_PARSE_ZLIB_HEADER);
    free(idat);
    if (!raw) return nullptr;
    int channels = (colorType == 6) ? 4 : 3;
    size_t stride = (size_t)w * (size_t)channels;
    size_t need = (stride + 1) * (size_t)h;
    if (rawLen < need) { free(raw); return nullptr; }
    unsigned char* out = (unsigned char*)malloc((size_t)w * h * 4);
    unsigned char* prev = (unsigned char*)calloc(stride, 1);
    unsigned char* cur = (unsigned char*)malloc(stride);
    if (!out || !prev || !cur) { free(raw); free(out); free(prev); free(cur); return nullptr; }
    const unsigned char* src = (const unsigned char*)raw;
    for (uint32_t y = 0; y < h; ++y) {
        unsigned char filter = src[(size_t)y * (stride + 1)];
        const unsigned char* row = src + (size_t)y * (stride + 1) + 1;
        for (size_t i = 0; i < stride; ++i) {
            int a = (i >= (size_t)channels) ? cur[i - channels] : 0;
            int b = (y > 0) ? prev[i] : 0;
            int c = (y > 0 && i >= (size_t)channels) ? prev[i - channels] : 0;
            int v = row[i];
            switch (filter) {
                case 1: v += a; break;
                case 2: v += b; break;
                case 3: v += (a + b) >> 1; break;
                case 4: v += PaethPredictor(a, b, c); break;
                default: break;
            }
            cur[i] = (unsigned char)(v & 255);
        }
        unsigned char* dst = out + (size_t)y * w * 4;
        for (uint32_t x = 0; x < w; ++x) {
            if (channels == 4) {
                dst[x * 4 + 0] = cur[x * 4 + 0];
                dst[x * 4 + 1] = cur[x * 4 + 1];
                dst[x * 4 + 2] = cur[x * 4 + 2];
                dst[x * 4 + 3] = cur[x * 4 + 3];
            } else {
                dst[x * 4 + 0] = cur[x * 3 + 0];
                dst[x * 4 + 1] = cur[x * 3 + 1];
                dst[x * 4 + 2] = cur[x * 3 + 2];
                dst[x * 4 + 3] = 255;
            }
        }
        memcpy(prev, cur, stride);
    }
    free(raw); free(prev); free(cur);
    *outW = (int)w; *outH = (int)h;
    return out;
}

static void ReleaseAchievementIcons() {
    if (g_uiIconTex) { g_uiIconTex->Release(); g_uiIconTex = nullptr; }
    g_uiIconTexDev = nullptr;
    g_uiIconsReady = false;
    g_uiIconCount = 0;
    memset(g_uiIcons, 0, sizeof(g_uiIcons));
}

static const UiIconEntry* FindUiIcon(int imageId) {
    if (!g_uiIconsReady) return nullptr;
    for (int i = 0; i < g_uiIconCount && i < 64; ++i) {
        if (g_uiIcons[i].valid && g_uiIcons[i].id == imageId) return &g_uiIcons[i];
    }
    return nullptr;
}

static bool DrawAchievementIcon(ImDrawList* dl, int imageId, float x, float y, float size, ImU32 tint) {
    const UiIconEntry* e = FindUiIcon(imageId);
    if (!e || !g_uiIconTex) return false;
    dl->AddImage((ImTextureID)(intptr_t)g_uiIconTex, ImVec2(x, y), ImVec2(x + size, y + size),
        ImVec2(e->u0, e->v0), ImVec2(e->u1, e->v1), tint);
    return true;
}

struct DecodedUiIcon {
    int id;
    unsigned char* rgba;
};

static int AddDecodedIconFromFile(const char* path, int id, DecodedUiIcon* list, int max, int count) {
    if (count >= max) return count;
    size_t flen = 0;
    unsigned char* file = ReadWholeFile(path, &flen);
    if (!file) return count;
    int w = 0, h = 0;
    unsigned char* rgba = DecodePngRgba(file, flen, &w, &h);
    free(file);
    if (!rgba) return count;
    if (w != 64 || h != 64) {
        Log("overlay icons: skipping %s (expected 64x64, got %dx%d)", path, w, h);
        free(rgba);
        return count;
    }
    list[count].id = id;
    list[count].rgba = rgba;
    return count + 1;
}

// Loose PNG names: "<xbox image id>.png" for Title Update mode, or
// "row_01.png".."row_41.png" for the no-TU fallback rows. The row keys sit in
// a separate range so an official image number cannot show on the wrong row.
static bool ParseLooseIconName(const char* base, int* outKey) {
    if (!base || !base[0]) return false;
    if (_strnicmp(base, "row_", 4) == 0) {
        const char* p = base + 4;
        if (*p == 0) return false;
        int n = 0;
        for (; *p; ++p) {
            if (*p < '0' || *p > '9') return false;
            n = n * 10 + (*p - '0');
            if (n > 41) return false;
        }
        if (n < 1) return false;
        if (outKey) *outKey = kFallbackIconKeyBase + (n - 1);
        return true;
    }
    for (const char* p = base; *p; ++p) {
        if (*p < '0' || *p > '9') return false;
    }
    int id = atoi(base);
    if (id != 32768 && (id < 1 || id > 41)) return false;
    if (outKey) *outKey = id;
    return true;
}

static int ScanLooseIconDir(const char* dir, DecodedUiIcon* list, int max) {
    char pattern[MAX_PATH];
    sprintf_s(pattern, sizeof(pattern), "%s\\*.png", dir);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    int count = 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        const char* fname = fd.cFileName;
        char base[128];
        strcpy_s(base, sizeof(base), fname);
        char* dot = strrchr(base, '.');
        if (dot) *dot = 0;
        int key = 0;
        if (ParseLooseIconName(base, &key)) {
            char full[MAX_PATH];
            sprintf_s(full, sizeof(full), "%s\\%s", dir, fname);
            count = AddDecodedIconFromFile(full, key, list, max, count);
        }
    } while (FindNextFileA(h, &fd) && count < max);
    FindClose(h);
    return count;
}

static bool FindXboxTuPath(char* out, size_t cap) {
    if (!out || cap == 0) return false;
    out[0] = 0;
    if (g_xboxTuPath[0]) {
        strcpy_s(out, cap, g_xboxTuPath);
        return true;
    }
    char dir[MAX_PATH];
    strcpy_s(dir, sizeof(dir), g_logPath);
    char* slash = strrchr(dir, '\\');
    if (!slash) slash = strrchr(dir, '/');
    if (!slash) return false;
    *slash = 0;
    const char* cands[5] = { "OPEN-THIS.pe", "TitleUpdate.pe", "XboxTU.pe", "tu\\OPEN-THIS.pe", "mods\\OPEN-THIS.pe" };
    for (int i = 0; i < 5; ++i) {
        char path[MAX_PATH];
        sprintf_s(path, sizeof(path), "%s\\%s", dir, cands[i]);
        if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) {
            strcpy_s(out, cap, path);
            return true;
        }
    }
    return false;
}

static void EnsureIconFolder(const char* dir) {
    if (!dir || !dir[0]) return;
    DWORD attr = GetFileAttributesA(dir);
    if (attr == INVALID_FILE_ATTRIBUTES) {
        if (CreateDirectoryA(dir, nullptr)) {
            Log("overlay icons: created empty folder %s (drop 64x64 PNG icons there)", dir);
        } else {
            return;
        }
    }
    char readme[MAX_PATH];
    sprintf_s(readme, sizeof(readme), "%s\\README.txt", dir);
    if (GetFileAttributesA(readme) != INVALID_FILE_ATTRIBUTES) return;
    HANDLE h = CreateFileA(readme, GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    const char* text =
        "TruAchievements achievement icons\r\n"
        "\r\n"
        "Drop 64x64 PNG files in this folder.\r\n"
        "With your own Title Update: numeric files 1.png .. 41.png and\r\n"
        "32768.png use the image ids read from its XACH block at runtime.\r\n"
        "Without a Title Update: row_01.png .. row_41.png in overall slot\r\n"
        "order (base 01-31, then DLC1 32-34, then DLC2 35-41).\r\n"
        "Icons are loaded automatically on the next game start.\r\n"
        "No game data is included or redistributed by TruAchievements.\r\n"
        "You can also set [Overlay] IconDir=... or XboxTU=... in TruAchievements.ini.\r\n";
    DWORD written = 0;
    WriteFile(h, text, (DWORD)strlen(text), &written, nullptr);
    CloseHandle(h);
}

static bool BuildIconAtlas(IDirect3DDevice9* dev, DecodedUiIcon* list, int count, const char* source) {
    if (count <= 0) return false;
    const int cols = 7;
    int rows = (count + cols - 1) / cols;
    int atlasW = cols * 64, atlasH = rows * 64;
    IDirect3DTexture9* tex = nullptr;
    HRESULT hr = dev->CreateTexture((UINT)atlasW, (UINT)atlasH, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex, nullptr);
    if (FAILED(hr) || !tex) {
        Log("overlay icons: CreateTexture %dx%d failed hr=0x%08lX", atlasW, atlasH, (unsigned long)hr);
        for (int i = 0; i < count; ++i) free(list[i].rgba);
        return false;
    }
    D3DLOCKED_RECT lr;
    ZeroMemory(&lr, sizeof(lr));
    if (FAILED(tex->LockRect(0, &lr, nullptr, 0))) {
        tex->Release();
        Log("overlay icons: LockRect failed");
        for (int i = 0; i < count; ++i) free(list[i].rgba);
        return false;
    }
    memset(lr.pBits, 0, (size_t)lr.Pitch * (size_t)atlasH);
    int loaded = 0;
    for (int k = 0; k < count; ++k) {
        unsigned char* rgba = list[k].rgba;
        if (rgba) {
            int cx = (k % cols) * 64, cy = (k / cols) * 64;
            for (int y = 0; y < 64; ++y) {
                unsigned char* dst = (unsigned char*)lr.pBits + (size_t)(cy + y) * (size_t)lr.Pitch + (size_t)cx * 4u;
                const unsigned char* src = rgba + (size_t)y * 64u * 4u;
                for (int x = 0; x < 64; ++x) {
                    dst[x * 4 + 0] = src[x * 4 + 2];
                    dst[x * 4 + 1] = src[x * 4 + 1];
                    dst[x * 4 + 2] = src[x * 4 + 0];
                    dst[x * 4 + 3] = src[x * 4 + 3];
                }
            }
            UiIconEntry& e = g_uiIcons[k];
            e.id = list[k].id;
            e.u0 = ((float)cx + 0.25f) / (float)atlasW;
            e.v0 = ((float)cy + 0.25f) / (float)atlasH;
            e.u1 = ((float)(cx + 64) - 0.25f) / (float)atlasW;
            e.v1 = ((float)(cy + 64) - 0.25f) / (float)atlasH;
            e.valid = true;
            ++loaded;
        }
        free(rgba);
        list[k].rgba = nullptr;
    }
    tex->UnlockRect(0);
    if (loaded > 0) {
        g_uiIconTex = tex;
        g_uiIconTexDev = dev;
        g_uiIconsReady = true;
        g_uiIconCount = count;
        Log("overlay icons: loaded %d achievement icons from %s (atlas %dx%d)", loaded, source, atlasW, atlasH);
        return true;
    }
    tex->Release();
    Log("overlay icons: no valid 64x64 icons in %s", source);
    return false;
}

static bool LoadAchievementIcons(IDirect3DDevice9* dev) {
    if (InterlockedExchange(&g_uiIconsLoading, 1)) return false;
    ReleaseAchievementIcons();
    bool ok = false;
    DecodedUiIcon list[64];
    ZeroMemory(list, sizeof(list));
    int n = 0;

    // 1) loose PNG folder (works for everyone; no title update needed if files are provided)
    char dirs[4][MAX_PATH];
    int nd = 0;
    if (g_iconDir[0]) {
        strcpy_s(dirs[nd++], sizeof(dirs[0]), g_iconDir);
    } else {
        char dir[MAX_PATH];
        strcpy_s(dir, sizeof(dir), g_logPath);
        char* slash = strrchr(dir, '\\');
        if (!slash) slash = strrchr(dir, '/');
        if (slash) {
            *slash = 0;
            sprintf_s(dirs[nd++], sizeof(dirs[0]), "%s\\achievement_icons", dir);
            sprintf_s(dirs[nd++], sizeof(dirs[0]), "%s\\mods\\achievement_icons", dir);
        }
    }
    for (int i = 0; i < nd && n == 0; ++i) {
        if (!g_iconDir[0] && i == 0) EnsureIconFolder(dirs[i]);
        n = ScanLooseIconDir(dirs[i], list, 64);
        if (n > 0) {
            Log("overlay icons: loose PNG folder %s (%d file(s))", dirs[i], n);
            ok = BuildIconAtlas(dev, list, n, dirs[i]);
        }
    }

    // 2) optional Xbox 360 Title Update PE (OPEN-THIS.pe)
    if (!ok && n == 0) {
        char path[MAX_PATH];
        path[0] = 0;
        size_t flen = 0;
        unsigned char* file = nullptr;
        if (FindXboxTuPath(path, sizeof(path))) {
            file = ReadWholeFile(path, &flen);
            if (!file) Log("overlay icons: cannot read XboxTU path %s", path);
        }
        if (file) {
            static const unsigned char kPngSig[8] = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
            size_t pngStart[64];
            size_t pngEnd[64];
            int nPng = 0;
            for (size_t i = 0; i + 8 <= flen && nPng < 64; ++i) {
                if (memcmp(file + i, kPngSig, 8) == 0) {
                    const unsigned char* iend = nullptr;
                    for (size_t j = i + 8; j + 4 <= flen; ++j) {
                        if (file[j] == 'I' && file[j + 1] == 'E' && file[j + 2] == 'N' && file[j + 3] == 'D') {
                            iend = file + j;
                            break;
                        }
                    }
                    if (!iend) break;
                    size_t endOff = (size_t)(iend - file) + 8;
                    if (endOff > flen) break;
                    pngStart[nPng] = i;
                    pngEnd[nPng] = endOff;
                    ++nPng;
                    i = endOff - 1;
                }
            }
            size_t xo = 0;
            if (nPng > 0) {
                size_t scanFrom = pngEnd[nPng - 1];
                size_t scanTo = scanFrom + 0x400000;
                if (scanTo > flen) scanTo = flen;
                for (size_t i = scanFrom; i + 16 <= scanTo; ++i) {
                    if (memcmp(file + i, "XITB", 4) == 0) { xo = i; break; }
                }
            }
            int ids[64];
            int nIds = 0;
            bool parsed = false;
            if (xo) {
                uint32_t count = ReadBe32(file + xo + 0x0c);
                if (count > 0 && count <= 64 && (int)count == nPng) {
                    size_t pos = xo + 0x10;
                    parsed = true;
                    for (uint32_t k = 0; k < count; ++k) {
                        if (pos + 8 > flen) { parsed = false; break; }
                        uint32_t id = ReadBe32(file + pos);
                        uint32_t nlen = ReadBe32(file + pos + 4);
                        if (pos + 8 + nlen > flen) { parsed = false; break; }
                        ids[k] = (int)id;
                        pos += 8 + nlen;
                    }
                    nIds = (int)count;
                }
            }
            if (parsed) {
                for (int k = 0; k < nIds && n < 64; ++k) {
                    int w = 0, h = 0;
                    unsigned char* rgba = DecodePngRgba(file + pngStart[k], pngEnd[k] - pngStart[k], &w, &h);
                    if (rgba && w == 64 && h == 64) {
                        list[n].id = ids[k];
                        list[n].rgba = rgba;
                        ++n;
                    } else {
                        free(rgba);
                    }
                }
                if (n > 0) ok = BuildIconAtlas(dev, list, n, path);
            } else {
                Log("overlay icons: PNG/XITB table not found in %s", path);
            }
            free(file);
        }
    }

    if (!ok) {
        Log("overlay icons: no loose PNG icons and no usable Xbox TU file (use [Overlay] IconDir=... or XboxTU=...); using diamond markers");
    }
    InterlockedExchange(&g_uiIconsLoading, 0);
    return ok;
}

// ---- runtime achievement text from the player's own Title Update (XACH + XSTR) ----
static bool IsAsciiAlphaByte(unsigned char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static int CountEnglishStopwords(const unsigned char* s, size_t len) {
    static const char* const kStops[] = {
        "the", "and", "of", "to", "in", "with", "from", "under", "all", "by", "or",
        "for", "is", "are", "you", "your", "one", "two", "three", "not", "on", "at",
        "this", "that", "it"
    };
    int score = 0;
    char word[16];
    size_t wl = 0;
    for (size_t i = 0; i <= len; ++i) {
        unsigned char c = (i < len) ? s[i] : (unsigned char)' ';
        if (IsAsciiAlphaByte(c)) {
            if (wl < sizeof(word) - 1) {
                if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
                word[wl++] = (char)c;
            }
        } else if (wl > 0) {
            word[wl] = 0;
            for (size_t k = 0; k < sizeof(kStops) / sizeof(kStops[0]); ++k) {
                if (strcmp(word, kStops[k]) == 0) { ++score; break; }
            }
            wl = 0;
        }
    }
    return score;
}

struct TuXstrBlock {
    size_t offset;
    uint32_t count;
};

// Validate every record and compute a small English stopword score so a TU
// with several language XSTR blocks selects the English one.
static bool ValidateXstrBlock(const unsigned char* file, size_t flen, size_t off,
                              TuXstrBlock* out, int* outScore) {
    if (!file || off + 14 > flen) return false;
    if (memcmp(file + off, "XSTR", 4) != 0) return false;
    if (ReadBe32(file + off + 4) != 1) return false;
    uint32_t length = ReadBe32(file + off + 8);
    if (length < 10) return false;
    size_t blockEnd = off + 4 + (size_t)length;
    if (blockEnd > flen || blockEnd < off + 14) return false;
    uint32_t count = ReadBe16(file + off + 12);
    if (count == 0 || count > 4096) return false;
    size_t pos = off + 14;
    int score = 0;
    for (uint32_t r = 0; r < count; ++r) {
        if (pos + 4 > blockEnd) return false;
        uint16_t len = ReadBe16(file + pos + 2);
        pos += 4;
        if (pos + len > blockEnd) return false;
        for (size_t k = 0; k < len; ++k) {
            if (file[pos + k] == 0) return false;
        }
        score += CountEnglishStopwords(file + pos, len);
        pos += len;
    }
    if (pos != blockEnd) return false;
    if (out) { out->offset = off; out->count = count; }
    if (outScore) *outScore = score;
    return true;
}

static bool FindEnglishXstr(const unsigned char* file, size_t flen, TuXstrBlock* out) {
    bool found = false;
    int bestScore = -1;
    TuXstrBlock best = { 0, 0 };
    for (size_t i = 0; i + 14 <= flen; ++i) {
        if (file[i] != 'X' || file[i + 1] != 'S' || file[i + 2] != 'T' || file[i + 3] != 'R') continue;
        TuXstrBlock cand;
        int score = 0;
        if (!ValidateXstrBlock(file, flen, i, &cand, &score)) continue;
        if (score > bestScore) {
            bestScore = score;
            best = cand;
            found = true;
        }
    }
    if (!found || bestScore < 8) return false;
    if (out) *out = best;
    return true;
}

static bool FindXstrString(const unsigned char* file, size_t flen, const TuXstrBlock& block,
                           uint16_t wantId, char* out, size_t cap) {
    if (!out || cap == 0) return false;
    out[0] = 0;
    if (block.offset + 14 > flen) return false;
    size_t pos = block.offset + 14;
    for (uint32_t r = 0; r < block.count; ++r) {
        if (pos + 4 > flen) return false;
        uint16_t id = ReadBe16(file + pos);
        uint16_t len = ReadBe16(file + pos + 2);
        pos += 4;
        if (pos + len > flen) return false;
        if (id == wantId) {
            size_t n = (size_t)len < cap - 1 ? (size_t)len : cap - 1;
            memcpy(out, file + pos, n);
            out[n] = 0;
            // Clean control whitespace and trim for a single-line row.
            char* d = out;
            for (size_t k = 0; k < n; ++k) {
                unsigned char c = (unsigned char)out[k];
                if (c == '\r' || c == '\n' || c == '\t') c = ' ';
                if (c < 0x20) continue;
                *d++ = (char)c;
            }
            while (d > out && d[-1] == ' ') --d;
            char* s = out;
            while (*s == ' ') ++s;
            *d = 0;
            if (s != out) memmove(out, s, strlen(s) + 1);
            return out[0] != 0;
        }
        pos += len;
    }
    return false;
}

struct TuXachBlock {
    size_t offset;
    uint32_t count;
};

static bool ValidateXachBlock(const unsigned char* file, size_t flen, size_t off,
                              TuXachBlock* out, int* outMatched) {
    if (!file || off + 14 > flen) return false;
    if (memcmp(file + off, "XACH", 4) != 0) return false;
    if (ReadBe32(file + off + 4) != 1) return false;
    uint32_t length = ReadBe32(file + off + 8);
    if (length < 10) return false;
    size_t blockEnd = off + 4 + (size_t)length;
    if (blockEnd > flen || blockEnd < off + 14) return false;
    uint32_t count = ReadBe16(file + off + 12);
    if (count == 0 || count > 256) return false;
    size_t end = off + 14 + (size_t)count * 36u;
    if (end != blockEnd) return false;
    int matched = 0;
    for (uint32_t r = 0; r < count; ++r) {
        int id = (int)ReadBe16(file + off + 14 + (size_t)r * 36u);
        if (AchievementSlot(id) >= 0) ++matched;
    }
    if (matched <= 0) return false;
    if (out) { out->offset = off; out->count = count; }
    if (outMatched) *outMatched = matched;
    return true;
}

static bool FindBestXach(const unsigned char* file, size_t flen, TuXachBlock* out) {
    bool found = false;
    int bestMatched = 0;
    TuXachBlock best = { 0, 0 };
    for (size_t i = 0; i + 14 <= flen; ++i) {
        if (file[i] != 'X' || file[i + 1] != 'A' || file[i + 2] != 'C' || file[i + 3] != 'H') continue;
        TuXachBlock cand;
        int matched = 0;
        if (!ValidateXachBlock(file, flen, i, &cand, &matched)) continue;
        if (matched > bestMatched) {
            bestMatched = matched;
            best = cand;
            found = true;
        }
    }
    if (!found) return false;
    if (out) *out = best;
    return true;
}

static bool ParseTuAchievementMetadataBuffer(const unsigned char* file, size_t flen) {
    ResetAchievementRuntimeMeta();
    if (!file || flen < 64) return false;
    TuXachBlock xach = { 0, 0 };
    if (!FindBestXach(file, flen, &xach)) return false;
    TuXstrBlock xstr = { 0, 0 };
    bool haveXstr = FindEnglishXstr(file, flen, &xstr);
    int names = 0, descs = 0, records = 0;
    for (uint32_t r = 0; r < xach.count; ++r) {
        const unsigned char* rec = file + xach.offset + 14 + (size_t)r * 36u;
        int id = (int)ReadBe16(rec + 0);
        int slot = AchievementSlot(id);
        if (slot < 0) continue;
        ++records;
        uint16_t nameId = ReadBe16(rec + 2);
        uint16_t descId = ReadBe16(rec + 4);
        // XACH fields (big-endian u16): [5] = image id, [6] = gamerscore.
        uint16_t imageId = ReadBe16(rec + 10);
        uint16_t score = ReadBe16(rec + 12);
        if (score > 0) g_achScore[slot] = (int)score;
        if (imageId > 0) g_achImageId[slot] = (int)imageId;
        if (haveXstr) {
            if (nameId && FindXstrString(file, flen, xstr, nameId, g_achName[slot], sizeof(g_achName[slot])))
                ++names;
            if (descId && FindXstrString(file, flen, xstr, descId, g_achDesc[slot], sizeof(g_achDesc[slot])))
                ++descs;
        }
    }
    if (records <= 0) return false;
    Log("overlay text: TU XACH %d record(s), %d name(s), %d description(s) %s",
        records, names, descs, haveXstr ? "from English XSTR" : "from built-in short labels/descriptions (no English XSTR)");
    return true;
}

static bool LoadRuntimeAchievementMetadata() {
    ResetAchievementRuntimeMeta();
    char path[MAX_PATH];
    if (!FindXboxTuPath(path, sizeof(path))) {
        Log("overlay text: no Title Update found; using built-in short labels/descriptions");
        return false;
    }
    size_t flen = 0;
    unsigned char* file = ReadWholeFile(path, &flen);
    if (!file) {
        Log("overlay text: cannot read XboxTU path %s; using built-in short labels/descriptions", path);
        return false;
    }
    bool ok = ParseTuAchievementMetadataBuffer(file, flen);
    free(file);
    if (!ok) {
        Log("overlay text: no usable XACH + English XSTR in %s; using built-in short labels/descriptions", path);
    }
    return ok;
}

static float CalcScale(const ImVec2& disp) {
    float s = disp.y / 1080.0f;
    float sx = disp.x / 1920.0f;
    if (sx < s) s = sx;
    if (s < 0.70f) s = 0.70f;
    if (s > 2.00f) s = 2.00f;
    return s;
}

struct PanelLayout {
    float px, py, W, H;
    float titlePx, subPx, headerPx, tabPx;
    float yTitle, ySub, ySum, barY, tabY, tabLineY;
    float rowsTop, rowsBottom, footerLineY, footerHintY, footerNoteY;
    float listX, listW, scrollX, scrollW;
};

static PanelLayout ComputePanelLayout(const ImVec2& disp, float s) {
    PanelLayout L = {};
    L.W = 1500.0f * s;
    L.H = 980.0f * s;
    L.px = (disp.x - L.W) * 0.5f;
    L.py = (disp.y - L.H) * 0.5f;
    L.titlePx = (float)UiDrawPx(kUiTitlePx, s);
    L.subPx = (float)UiDrawPx(kUiSubPx, s);
    L.headerPx = (float)UiDrawPx(kUiHeaderPx, s);
    L.tabPx = L.headerPx;
    L.yTitle = L.py + 12.0f * s;
    L.ySub = L.yTitle + L.titlePx + 2.0f * s;
    L.ySum = L.ySub + L.subPx + 8.0f * s;
    L.barY = L.ySum + L.headerPx + 8.0f * s;
    L.tabY = L.barY + 8.0f * s + 14.0f * s;
    L.tabLineY = L.tabY + L.tabPx + 6.0f * s;
    L.rowsTop = L.tabLineY + 12.0f * s;
    L.footerLineY = L.py + L.H - 122.0f * s;
    L.rowsBottom = L.footerLineY - 8.0f * s;
    L.footerHintY = L.footerLineY + 42.0f * s;
    L.footerNoteY = L.footerLineY + 76.0f * s;
    L.listX = L.px + 50.0f * s;
    L.listW = L.W - 124.0f * s;
    L.scrollX = L.listX + L.listW + 14.0f * s;
    L.scrollW = 8.0f * s;
    return L;
}

static int PanelTabRowCount(int tab) {
    const char* pack = (tab == 0) ? "base" : (tab == 1 ? "dlc1" : "dlc2");
    int n = 0;
    for (int i = 0; i < kAchievementCount; ++i) {
        if (strcmp(kAchievements[i].pack, pack) == 0) ++n;
    }
    return n;
}

static float PanelRowHeight(int tab, float s) {
    return (tab == 0 ? 92.0f : 104.0f) * s;
}

static float PanelMaxScroll(int tab, float s, float viewH) {
    if (viewH <= 0.0f) return 0.0f;
    float totalH = (float)PanelTabRowCount(tab) * PanelRowHeight(tab, s);
    if (totalH <= viewH) return 0.0f;
    return totalH - viewH;
}

static float ClampPanelScroll(float scroll, float maxScroll) {
    if (maxScroll < 0.0f) maxScroll = 0.0f;
    if (scroll < 0.0f) scroll = 0.0f;
    if (scroll > maxScroll) scroll = maxScroll;
    return scroll;
}

struct UiKeyRepeatState {
    bool down;
    ULONGLONG nextAt;
};

static bool PanelKeyRepeat(UiKeyRepeatState* st, bool isDown, ULONGLONG now,
                           ULONGLONG firstDelayMs, ULONGLONG repeatMs) {
    if (!isDown) { st->down = false; return false; }
    if (!st->down) {
        st->down = true;
        st->nextAt = now + firstDelayMs;
        return true;
    }
    if (now >= st->nextAt) {
        st->nextAt = now + repeatMs;
        return true;
    }
    return false;
}

static float TextWidth(ImFont* font, float sizePx, const char* text) {
    return UiTextWidth(font, sizePx, text);
}

static void DrawCentered(ImDrawList* dl, ImFont* font, float sizePx, float cx, float y, ImU32 col, const char* text) {
    float w = TextWidth(font, sizePx, text);
    UiText(dl, font, ImVec2(cx - w * 0.5f, y), sizePx, col, text);
}

static void DrawPadBackIcon(ImDrawList* dl, float x, float y, float s, ImU32 col) {
    dl->AddRectFilled(ImVec2(x + 5.0f * s, y + 1.0f * s), ImVec2(x + 15.0f * s, y + 11.0f * s), Col(5, 50, 80, 255), 2.0f * s);
    dl->AddRect(ImVec2(x + 5.0f * s, y + 1.0f * s), ImVec2(x + 15.0f * s, y + 11.0f * s), col, 2.0f * s, 0, 1.2f * s);
    dl->AddRectFilled(ImVec2(x, y + 5.0f * s), ImVec2(x + 10.0f * s, y + 15.0f * s), Col(2, 6, 10, 255), 2.0f * s);
    dl->AddRect(ImVec2(x, y + 5.0f * s), ImVec2(x + 10.0f * s, y + 15.0f * s), col, 2.0f * s, 0, 1.2f * s);
}

static void DrawPadStartIcon(ImDrawList* dl, float x, float y, float s, ImU32 col) {
    dl->AddRectFilled(ImVec2(x, y + 1.0f * s), ImVec2(x + 16.0f * s, y + 15.0f * s), Col(5, 50, 80, 255), 3.0f * s);
    dl->AddRect(ImVec2(x, y + 1.0f * s), ImVec2(x + 16.0f * s, y + 15.0f * s), col, 3.0f * s, 0, 1.2f * s);
    for (int k = 0; k < 3; ++k) {
        float ly = y + (5.0f + (float)k * 3.6f) * s;
        dl->AddLine(ImVec2(x + 4.0f * s, ly), ImVec2(x + 12.0f * s, ly), col, 1.4f * s);
    }
}

static void DrawKeycap(ImDrawList* dl, float x, float y, float w, float h, float s, const char* label,
                       ImFont* font, float cellPx, ImU32 border, ImU32 textCol) {
    dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), Col(5, 50, 80, 255), 4.0f * s);
    dl->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), border, 4.0f * s, 0, 1.2f * s);
    float tw = UiTextWidth(font, cellPx, label);
    UiText(dl, font, ImVec2(x + (w - tw) * 0.5f, y + (h - cellPx) * 0.5f), cellPx, textCol, label);
}

static float KeycapWidth(const char* label, float cellPx, float s) {
    float w = UiTextWidth(g_fontKeycap, cellPx, label) + 16.0f * s;
    if (w < 30.0f * s) w = 30.0f * s;
    return w;
}

static void ToggleKeyLabel(char* out, size_t n) {
    if (!out || n == 0) return;
    out[0] = 0;
    UINT vk = (UINT)(g_overlayToggleVk & 0xFF);
    if (vk >= VK_F1 && vk <= VK_F24) {
        sprintf_s(out, n, "F%u", (unsigned)(vk - VK_F1 + 1));
        return;
    }
    UINT sc = MapVirtualKeyA(vk, MAPVK_VK_TO_VSC);
    bool extended = vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN ||
        vk == VK_INSERT || vk == VK_DELETE || vk == VK_HOME || vk == VK_END ||
        vk == VK_PRIOR || vk == VK_NEXT;
    LONG lparam = (LONG)(sc << 16);
    if (extended) lparam |= 1L << 24;
    if (sc && GetKeyNameTextA(lparam, out, (int)n) > 0 && out[0]) return;
    sprintf_s(out, n, "0x%02X", (unsigned)vk);
}

static void DrawFooterHint(ImDrawList* dl, float x, float y, float maxW, float s, bool scrollable) {
    const ImU32 gold = Col(110, 165, 200, 255);
    const ImU32 ivory = Col(255, 249, 249, 255);
    const float hintPx = (float)UiDrawPx(kUiHintPx, s);
    const float keyPx = (float)UiDrawPx(kUiKeycapPx, s);
    const float keyH = 30.0f * s;
    const float gap = 6.0f * s;
    const float groupGap = 24.0f * s;
    const float iconW = 16.0f * s;
    char toggleLabel[32];
    ToggleKeyLabel(toggleLabel, sizeof(toggleLabel));
    const float textYOff = (keyH - hintPx) * 0.5f;

    if (EffectivePromptDevice() == kInputPad) {
        const float kwLB = KeycapWidth("LB", keyPx, s);
        const float kwRB = KeycapWidth("RB", keyPx, s);
        const float kwDpad = KeycapWidth("D-PAD", keyPx, s);
        const float twTabs = UiTextWidth(g_fontHint, hintPx, "TABS");
        const float twClose = UiTextWidth(g_fontHint, hintPx, "CLOSE");
        const float twPlus = UiTextWidth(g_fontHint, hintPx, "+");
        const float twScroll = UiTextWidth(g_fontHint, hintPx, "SCROLL");
        const float tabsW = kwLB + gap + kwRB + gap + twTabs;
        const float closeW = iconW + gap + twPlus + gap + iconW + gap + twClose;
        const float scrollW = kwDpad + gap + twScroll;
        bool showScroll = scrollable;
        if (tabsW + groupGap + closeW + (showScroll ? groupGap + scrollW : 0.0f) > maxW) showScroll = false;
        float cx = x;
        DrawKeycap(dl, cx, y, kwLB, keyH, s, "LB", g_fontKeycap, keyPx, gold, ivory);
        cx += kwLB + gap;
        DrawKeycap(dl, cx, y, kwRB, keyH, s, "RB", g_fontKeycap, keyPx, gold, ivory);
        cx += kwRB + gap;
        UiText(dl, g_fontHint, ImVec2(cx, y + textYOff), hintPx, gold, "TABS");
        cx += twTabs + groupGap;
        DrawPadBackIcon(dl, cx, y + (keyH - 15.0f * s) * 0.5f, s, gold);
        cx += iconW + gap;
        UiText(dl, g_fontHint, ImVec2(cx, y + textYOff), hintPx, gold, "+");
        cx += twPlus + gap;
        DrawPadStartIcon(dl, cx, y + (keyH - 15.0f * s) * 0.5f, s, gold);
        cx += iconW + gap;
        UiText(dl, g_fontHint, ImVec2(cx, y + textYOff), hintPx, gold, "CLOSE");
        if (showScroll) {
            cx += twClose + groupGap;
            DrawKeycap(dl, cx, y, kwDpad, keyH, s, "D-PAD", g_fontKeycap, keyPx, gold, ivory);
            cx += kwDpad + gap;
            UiText(dl, g_fontHint, ImVec2(cx, y + textYOff), hintPx, gold, "SCROLL");
        }
        return;
    }

    const float kwQ = KeycapWidth("Q", keyPx, s);
    const float kwE = KeycapWidth("E", keyPx, s);
    const float kwLeft = KeycapWidth("LEFT", keyPx, s);
    const float kwRight = KeycapWidth("RIGHT", keyPx, s);
    const float kwToggle = KeycapWidth(toggleLabel, keyPx, s);
    const float kwUp = KeycapWidth("UP", keyPx, s);
    const float kwDown = KeycapWidth("DOWN", keyPx, s);
    const float twOr = UiTextWidth(g_fontHint, hintPx, "or");
    const float twTabs = UiTextWidth(g_fontHint, hintPx, "TABS");
    const float twClose = UiTextWidth(g_fontHint, hintPx, "CLOSE");
    const float twScroll = UiTextWidth(g_fontHint, hintPx, "SCROLL");
    const float tabsSimple = kwQ + gap + kwE + gap + twTabs;
    const float tabsArrows = kwQ + gap + kwE + gap + twOr + gap + kwLeft + gap + kwRight + gap + twTabs;
    const float toggleW = kwToggle + gap + twClose;
    const float scrollW = kwUp + gap + kwDown + gap + twScroll;
    bool showArrows = true, showScroll = scrollable;
    if (tabsArrows + groupGap + toggleW + (showScroll ? groupGap + scrollW : 0.0f) > maxW) showArrows = false;
    if (tabsSimple + groupGap + toggleW + (showScroll ? groupGap + scrollW : 0.0f) > maxW) showScroll = false;
    float cx = x;
    DrawKeycap(dl, cx, y, kwQ, keyH, s, "Q", g_fontKeycap, keyPx, gold, ivory);
    cx += kwQ + gap;
    DrawKeycap(dl, cx, y, kwE, keyH, s, "E", g_fontKeycap, keyPx, gold, ivory);
    cx += kwE + gap;
    if (showArrows) {
        UiText(dl, g_fontHint, ImVec2(cx, y + textYOff), hintPx, gold, "or");
        cx += twOr + gap;
        DrawKeycap(dl, cx, y, kwLeft, keyH, s, "LEFT", g_fontKeycap, keyPx, gold, ivory);
        cx += kwLeft + gap;
        DrawKeycap(dl, cx, y, kwRight, keyH, s, "RIGHT", g_fontKeycap, keyPx, gold, ivory);
        cx += kwRight + gap;
    }
    UiText(dl, g_fontHint, ImVec2(cx, y + textYOff), hintPx, gold, "TABS");
    cx += twTabs + groupGap;
    DrawKeycap(dl, cx, y, kwToggle, keyH, s, toggleLabel, g_fontKeycap, keyPx, gold, ivory);
    cx += kwToggle + gap;
    UiText(dl, g_fontHint, ImVec2(cx, y + textYOff), hintPx, gold, "CLOSE");
    cx += twClose;
    if (showScroll) {
        cx += groupGap;
        DrawKeycap(dl, cx, y, kwUp, keyH, s, "UP", g_fontKeycap, keyPx, gold, ivory);
        cx += kwUp + gap;
        DrawKeycap(dl, cx, y, kwDown, keyH, s, "DOWN", g_fontKeycap, keyPx, gold, ivory);
        cx += kwDown + gap;
        UiText(dl, g_fontHint, ImVec2(cx, y + textYOff), hintPx, gold, "SCROLL");
    }
}

static const char* AchievementUnavailableRequirement(int slot);

static void DrawAchievementRowSteam(ImDrawList* dl, int slot, float x, float y, float width, float rowH,
                                    float iconSize, float nameCell, float descCell, bool dlcStyle, float s) {
    const char* achName = AchName(slot);
    const char* achDesc = AchDesc(slot);
    int achScore = AchScore(slot);
    bool earned = InterlockedCompareExchange(&g_seen[slot], 0, 0) != 0;
    const char* unavailableReq = earned ? nullptr : AchievementUnavailableRequirement(slot);
    const ImU32 gold = Col(110, 165, 200, 255);
    const ImU32 ivory = Col(255, 249, 249, 255);
    const ImU32 sub = Col(160, 180, 196, 255);
    const ImU32 locked = Col(115, 115, 115, 255);
    const ImU32 lockedDim = Col(84, 90, 98, 255);
    const ImU32 lockedDesc = Col(104, 106, 110, 255);

    const ImFont* nameFont = dlcStyle ? g_fontBodyDlc : g_fontBody;
    ImFont* nameDrawFont = const_cast<ImFont*>(nameFont);
    ImFont* descDrawFont = dlcStyle ? g_fontDescDlc : g_fontSmall;
    const float scorePx = (float)UiDrawPx(kUiScorePx, s);
    const float badgePx = (float)UiDrawPx(kUiBadgePx, s);
    const float padTop = (dlcStyle ? 12.0f : 10.0f) * s;
    const float gap1 = 4.0f * s;
    const float gap2 = 3.0f * s;

    float iconY = y + (rowH - iconSize) * 0.5f;
    DrawAchievementIcon(dl, AchImageId(slot), x, iconY, iconSize,
        earned ? Col(255, 255, 255, 255) : Col(110, 116, 124, 200));
    float textX = x + iconSize + 14.0f * s;
    float nameY = y + padTop;
    float descY = nameY + nameCell + gap1;
    float badgeY = descY + descCell + gap2;

    char gs[24];
    sprintf_s(gs, sizeof(gs), "%d GS", achScore);
    float gw = UiTextWidth(g_fontScore, scorePx, gs);
    float nameMaxW = width - (iconSize + 14.0f * s) - gw - 12.0f * s;
    UiTextFitted(dl, nameDrawFont, ImVec2(textX, nameY), nameCell, earned ? ivory : locked, achName, nameMaxW);
    UiText(dl, g_fontScore, ImVec2(x + width - gw, nameY + 2.0f * s), scorePx, earned ? gold : lockedDim, gs);
    if (unavailableReq) {
        UiText(dl, g_fontBadge, ImVec2(textX, badgeY), badgePx, Col(196, 150, 86, 255), unavailableReq);
    }

    // The CURRENT SAVE footer already shows the live treasure/relic counts, so
    // rows show only the achievement description.
    float descMaxW = width - (iconSize + 14.0f * s) - 8.0f * s;
    UiTextFitted(dl, descDrawFont, ImVec2(textX, descY), descCell, earned ? sub : (unavailableReq ? lockedDim : lockedDesc), achDesc, descMaxW);
}

static void DrawAchievementsPanel(ImDrawList* dl, const ImVec2& disp, float s) {
    // Colours sampled from TRU's own UI tables (ui_catalog_base.tsv):
    // 0xff6ea5c8 light blue, 0xff0f5f96 menu blue, 0xff053250 deep blue,
    // 0xfffff9f9 text white, 0xff737373 disabled grey.
    const ImU32 gold = Col(110, 165, 200, 255);
    const ImU32 dimGold = Col(15, 95, 150, 255);
    const ImU32 deepBlue = Col(5, 50, 80, 255);
    const ImU32 ivory = Col(255, 249, 249, 255);
    const ImU32 sub = Col(160, 180, 196, 255);
    const ImU32 lockedDim = Col(84, 90, 98, 255);
    PanelLayout L = ComputePanelLayout(disp, s);
    const float px = L.px, py = L.py, W = L.W, H = L.H;
    if (px < 0 || py < 0) return;
    // shadow + panel + double rounded blue frame
    dl->AddRectFilled(ImVec2(px + 5.0f * s, py + 7.0f * s), ImVec2(px + W + 5.0f * s, py + H + 7.0f * s),
        Col(0, 0, 0, 120), 14.0f * s);
    dl->AddRectFilled(ImVec2(px, py), ImVec2(px + W, py + H), Col(2, 6, 10, 250), 14.0f * s);
    dl->AddRect(ImVec2(px, py), ImVec2(px + W, py + H), gold, 14.0f * s, 0, 1.8f * s);
    dl->AddRect(ImVec2(px + 7.0f * s, py + 7.0f * s), ImVec2(px + W - 7.0f * s, py + H - 7.0f * s),
        dimGold, 8.0f * s, 0, 1.0f * s);

    const float cx = px + W * 0.5f;
    DrawCentered(dl, g_fontTitle, L.titlePx, cx, L.yTitle, ivory, "ACHIEVEMENTS");
    DrawCentered(dl, g_fontSub, L.subPx, cx, L.ySub, sub,
        "TOMB RAIDER: UNDERWORLD   -   LOCAL ACHIEVEMENT PARITY");

    int earnedCount = 0, earnedScore = 0, totalScore = 0, unavailableCount = 0;
    int packEarned[3] = { 0, 0, 0 }, packTotal[3] = { 0, 0, 0 };
    for (int i = 0; i < kAchievementCount; ++i) {
        totalScore += AchScore(i);
        bool e = InterlockedCompareExchange(&g_seen[i], 0, 0) != 0;
        int pk = strcmp(kAchievements[i].pack, "base") == 0 ? 0 : (strcmp(kAchievements[i].pack, "dlc1") == 0 ? 1 : 2);
        ++packTotal[pk];
        if (e) {
            ++earnedCount;
            earnedScore += AchScore(i);
            ++packEarned[pk];
        } else if (AchievementUnavailableRequirement(i)) {
            ++unavailableCount;
        }
    }
    char summary[200];
    if (unavailableCount > 0) {
        sprintf_s(summary, sizeof(summary), "%d / %d ACHIEVEMENTS      %d / %d GS      %d UNAVAILABLE",
            earnedCount, kAchievementCount, earnedScore, totalScore, unavailableCount);
    } else {
        sprintf_s(summary, sizeof(summary), "%d / %d ACHIEVEMENTS      %d / %d GS",
            earnedCount, kAchievementCount, earnedScore, totalScore);
    }
    DrawCentered(dl, g_fontHeader, L.headerPx, cx, L.ySum, earnedCount > 0 ? gold : sub, summary);

    // overall progress bar (Steam-like)
    float barX0 = px + 80.0f * s, barX1 = px + W - 80.0f * s;
    float barH = 8.0f * s;
    dl->AddRectFilled(ImVec2(barX0, L.barY), ImVec2(barX1, L.barY + barH), deepBlue, barH * 0.5f);
    float frac = kAchievementCount > 0 ? (float)earnedCount / (float)kAchievementCount : 0.0f;
    if (frac > 0.0f) {
        float fillW = (barX1 - barX0) * frac;
        if (fillW < barH) fillW = barH;
        dl->AddRectFilled(ImVec2(barX0, L.barY), ImVec2(barX0 + fillW, L.barY + barH), gold, barH * 0.5f);
    }

    // tabs (Steam-like tab strip)
    char tabLabel[3][64];
    sprintf_s(tabLabel[0], sizeof(tabLabel[0]), "BASE GAME   %d / %d", packEarned[0], packTotal[0]);
    sprintf_s(tabLabel[1], sizeof(tabLabel[1]), "BENEATH THE ASHES   %d / %d", packEarned[1], packTotal[1]);
    sprintf_s(tabLabel[2], sizeof(tabLabel[2]), "LARA'S SHADOW   %d / %d", packEarned[2], packTotal[2]);
    float tabCell = L.tabPx;
    float tabGap = 46.0f * s;
    float tabW[3];
    float tabsTotal = 0.0f;
    for (int t = 0; t < 3; ++t) {
        tabW[t] = UiTextWidth(g_fontHeader, tabCell, tabLabel[t]);
        tabsTotal += tabW[t];
    }
    tabsTotal += tabGap * 2.0f;
    float tx = px + (W - tabsTotal) * 0.5f;
    for (int t = 0; t < 3; ++t) {
        bool active = (t == g_menuTab);
        UiText(dl, g_fontHeader, ImVec2(tx, L.tabY), tabCell, active ? ivory : sub, tabLabel[t]);
        if (active) {
            dl->AddRectFilled(ImVec2(tx, L.tabLineY), ImVec2(tx + tabW[t], L.tabLineY + 3.0f * s), gold, 1.0f * s);
        }
        tx += tabW[t] + tabGap;
    }
    dl->AddLine(ImVec2(px + 50.0f * s, L.tabLineY + 4.0f * s), ImVec2(px + W - 50.0f * s, L.tabLineY + 4.0f * s),
        dimGold, 1.0f * s);

    const float rowH = PanelRowHeight(g_menuTab, s);
    const float viewH = L.rowsBottom - L.rowsTop;
    const float maxScroll = PanelMaxScroll(g_menuTab, s, viewH);
    float scroll = ClampPanelScroll(g_panelScroll[g_menuTab], maxScroll);
    g_panelScroll[g_menuTab] = scroll;

    const char* pack = (g_menuTab == 0) ? "base" : (g_menuTab == 1 ? "dlc1" : "dlc2");
    int slots[48];
    int n = 0;
    for (int i = 0; i < kAchievementCount && n < 48; ++i) {
        if (strcmp(kAchievements[i].pack, pack) == 0) slots[n++] = i;
    }
    dl->PushClipRect(ImVec2(L.listX, L.rowsTop), ImVec2(L.listX + L.listW, L.rowsBottom), true);
    for (int r = 0; r < n; ++r) {
        float y = L.rowsTop - scroll + (float)r * rowH;
        if (y + rowH <= L.rowsTop || y >= L.rowsBottom) continue;
        if (g_menuTab == 0) {
            DrawAchievementRowSteam(dl, slots[r], L.listX, y, L.listW, rowH,
                48.0f * s, (float)UiDrawPx(kUiNamePx, s), (float)UiDrawPx(kUiDescPx, s), false, s);
        } else {
            DrawAchievementRowSteam(dl, slots[r], L.listX, y, L.listW, rowH,
                56.0f * s, (float)UiDrawPx(kUiNameDlcPx, s), (float)UiDrawPx(kUiDescDlcPx, s), true, s);
        }
    }
    dl->PopClipRect();

    if (maxScroll > 0.0f) {
        float totalH = (float)n * rowH;
        float thumbH = viewH * (viewH / totalH);
        if (thumbH < 36.0f * s) thumbH = 36.0f * s;
        if (thumbH > viewH) thumbH = viewH;
        float thumbY = L.rowsTop + (viewH - thumbH) * (scroll / maxScroll);
        dl->AddRectFilled(ImVec2(L.scrollX, L.rowsTop), ImVec2(L.scrollX + L.scrollW, L.rowsBottom),
            Col(15, 45, 70, 255), L.scrollW * 0.5f);
        dl->AddRectFilled(ImVec2(L.scrollX, thumbY), ImVec2(L.scrollX + L.scrollW, thumbY + thumbH),
            gold, L.scrollW * 0.5f);
    }

    dl->AddLine(ImVec2(px + 50.0f * s, L.footerLineY), ImVec2(px + W - 50.0f * s, L.footerLineY), dimGold, 1.0f * s);
    char prog[512];
    if (InterlockedCompareExchange(&g_uiProgressValid, 0, 0)) {
        sprintf_s(prog, sizeof(prog),
            "CURRENT SAVE   Base treasures %lu/179  -  relics %lu/6     DLC 1 treasures %lu/28  -  relic %lu/1     DLC 2 treasures %lu/20  -  relic %lu/1",
            (unsigned long)InterlockedCompareExchange(&g_uiBaseTreasures, 0, 0),
            (unsigned long)InterlockedCompareExchange(&g_uiBaseRelics, 0, 0),
            (unsigned long)InterlockedCompareExchange(&g_uiDlc1Treasures, 0, 0),
            (unsigned long)InterlockedCompareExchange(&g_uiDlc1Relic, 0, 0),
            (unsigned long)InterlockedCompareExchange(&g_uiDlc2Treasures, 0, 0),
            (unsigned long)InterlockedCompareExchange(&g_uiDlc2Relic, 0, 0));
    } else {
        sprintf_s(prog, sizeof(prog), "CURRENT SAVE   waiting for the progress object...");
    }
    const float statusPx = (float)UiDrawPx(kUiStatusPx, s);
    UiText(dl, g_fontStatus, ImVec2(L.listX, L.footerLineY + 8.0f * s), statusPx, sub, prog);
    DrawFooterHint(dl, L.listX, L.footerHintY, L.listW, s, maxScroll > 0.0f);
    char footerNote[320];
    if (unavailableCount > 0) {
        sprintf_s(footerNote, sizeof(footerNote),
            "Earned state kept in TruAchievements.state  -  UNAVAILABLE = cannot be earned with current [Achievements] options");
    } else {
        sprintf_s(footerNote, sizeof(footerNote),
            "Earned state kept in TruAchievements.state");
    }
    const float notePx = (float)UiDrawPx(kUiNotePx, s);
    UiText(dl, g_fontNote, ImVec2(L.listX, L.footerNoteY), notePx, lockedDim, footerNote);
}

static void DrawToasts(ImDrawList* dl, const ImVec2& disp, float s) {
    ULONGLONG now = GetTickCount64();
    const ULONGLONG dur = (ULONGLONG)(g_toastMs > 0 ? g_toastMs : 8000);
    const ULONGLONG fade = 500ULL;
    for (int i = g_activeToastCount - 1; i >= 0; --i) {
        if (now - g_activeToasts[i].start > dur) {
            g_activeToasts[i] = g_activeToasts[g_activeToastCount - 1];
            --g_activeToastCount;
        }
    }
    const float W = 540.0f * s;
    const float H = 100.0f * s;
    const float margin = 24.0f * s;
    const float gap = 12.0f * s;
    const float labelPx = (float)UiDrawPx(kUiToastLabelPx, s);
    const float namePx = (float)UiDrawPx(kUiToastNamePx, s);
    for (int i = 0; i < g_activeToastCount; ++i) {
        const ActiveToast& t = g_activeToasts[i];
        ULONGLONG el = now - t.start;
        float alpha = 1.0f;
        if (el < 300ULL) alpha = (float)el / 300.0f;
        else if (el > dur - fade) alpha = 1.0f - (float)(el - (dur - fade)) / (float)fade;
        if (alpha < 0.0f) alpha = 0.0f;
        if (alpha > 1.0f) alpha = 1.0f;
        float slide = (el < 300ULL) ? (1.0f - (float)el / 300.0f) : 0.0f;
        float x = disp.x - margin - W + slide * (W + margin);
        float y = margin + (float)i * (H + gap);
        int a = (int)(alpha * 255.0f);
        ImU32 line = Col(110, 165, 200, (unsigned)a);
        ImU32 ivory = Col(255, 249, 249, (unsigned)a);
        dl->AddRectFilled(ImVec2(x + 3.0f * s, y + 4.0f * s), ImVec2(x + W + 3.0f * s, y + H + 4.0f * s),
            Col(0, 0, 0, (unsigned)(110.0f * alpha)), 11.0f * s);
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + W, y + H), Col(2, 6, 10, (unsigned)(246.0f * alpha)), 11.0f * s);
        dl->AddRect(ImVec2(x, y), ImVec2(x + W, y + H), line, 11.0f * s, 0, 1.6f * s);
        dl->AddRect(ImVec2(x + 6.0f * s, y + 6.0f * s), ImVec2(x + W - 6.0f * s, y + H - 6.0f * s),
            Col(15, 95, 150, (unsigned)(alpha * 220.0f)), 6.0f * s, 0, 1.0f * s);
        bool drewIcon = DrawAchievementIcon(dl, t.imageId, x + 14.0f * s, y + 18.0f * s, 64.0f * s,
            Col(255, 255, 255, (unsigned)a));
        if (!drewIcon) {
            ImVec2 c(x + 46.0f * s, y + H * 0.5f);
            dl->AddCircleFilled(c, 20.0f * s, Col(5, 50, 80, (unsigned)a));
            dl->AddCircle(c, 20.0f * s, line, 0, 2.0f * s);
            float d = 8.0f * s;
            dl->AddQuadFilled(ImVec2(c.x, c.y - d), ImVec2(c.x + d, c.y), ImVec2(c.x, c.y + d),
                ImVec2(c.x - d, c.y), Col(110, 165, 200, (unsigned)a));
        }
        float textX = x + (drewIcon ? 92.0f : 84.0f) * s;
        UiText(dl, g_fontToastSmall, ImVec2(textX, y + 14.0f * s), labelPx,
            Col(110, 165, 200, (unsigned)a), "ACHIEVEMENT UNLOCKED");
        UiText(dl, g_fontBodyBold, ImVec2(textX, y + 38.0f * s), namePx, ivory, t.name);
        char sbuf[32];
        sprintf_s(sbuf, sizeof(sbuf), "%d GS", t.score);
        float sw = TextWidth(g_fontToastSmall, labelPx, sbuf);
        UiText(dl, g_fontToastSmall, ImVec2(x + W - 18.0f * s - sw, y + 14.0f * s), labelPx, line, sbuf);
    }
}

static UiKeyRepeatState g_keyRepeatUp = { false, 0 };
static UiKeyRepeatState g_keyRepeatDown = { false, 0 };
static UiKeyRepeatState g_keyRepeatPgUp = { false, 0 };
static UiKeyRepeatState g_keyRepeatPgDn = { false, 0 };
static UiKeyRepeatState g_keyRepeatHome = { false, 0 };
static UiKeyRepeatState g_keyRepeatEnd = { false, 0 };
static UiKeyRepeatState g_keyRepeatPadUp = { false, 0 };
static UiKeyRepeatState g_keyRepeatPadDown = { false, 0 };

static bool PadSlotNeedsPoll(bool connected, ULONGLONG now, ULONGLONG nextProbeTick) {
    if (connected) return true;
    return now >= nextProbeTick;
}

static void ResetPanelScrollKeys(void) {
    g_keyRepeatUp.down = false;
    g_keyRepeatDown.down = false;
    g_keyRepeatPgUp.down = false;
    g_keyRepeatPgDn.down = false;
    g_keyRepeatHome.down = false;
    g_keyRepeatEnd.down = false;
    g_keyRepeatPadUp.down = false;
    g_keyRepeatPadDown.down = false;
}

static void RenderOverlayFrame(IDirect3DDevice9* dev) {
    (void)dev;
    HWND fg = GetForegroundWindow();
    DWORD fgPid = 0;
    if (fg) GetWindowThreadProcessId(fg, &fgPid);
    DWORD ourPid = GetCurrentProcessId();
    bool gameForeground = (fgPid == ourPid);
    LONG frameNo = InterlockedIncrement(&g_renderFrames);
    if (frameNo == 2 || (frameNo % 600) == 0) {
        Log("overlay: render frame=%ld fg=%p fgPid=%lu ourPid=%lu fgOurs=%d menu=%d",
            (long)frameNo, (void*)fg, (unsigned long)fgPid, (unsigned long)ourPid, gameForeground ? 1 : 0, g_menuOpen ? 1 : 0);
    }
    if (fgPid != g_lastFgPidLogged) {
        g_lastFgPidLogged = fgPid;
        Log("overlay: foreground now fg=%p fgPid=%lu ourPid=%lu fgOurs=%d",
            (void*)fg, (unsigned long)fgPid, (unsigned long)ourPid, gameForeground ? 1 : 0);
    }
    bool down = (GetAsyncKeyState(g_overlayToggleVk) & 0x8000) != 0;
    if (gameForeground && down) NoteInputDevice(kInputKeyboard);
    if (gameForeground && down && !g_prevToggleDown) {
        Log("overlay: toggle key 0x%02X down (fgOurs=%d)", g_overlayToggleVk, gameForeground ? 1 : 0);
        g_menuOpen = !g_menuOpen;
        g_panelScroll[g_menuTab] = 0.0f;
        Log("overlay: achievements panel %s (key 0x%02X)", g_menuOpen ? "opened" : "closed", g_overlayToggleVk);
    }
    g_prevToggleDown = down;
    bool lbDown = false, rbDown = false, comboDown = false;
    bool dpadUp = false, dpadDown = false, stickUp = false, stickDown = false;
    if (g_padComboEnabled && g_xinputGetState) {
        bool padActivity = false;
        bool stickActive = false;
        XInputGetStateFn getState = reinterpret_cast<XInputGetStateFn>(g_xinputGetState);
        const WORD want = XINPUT_GAMEPAD_BACK | XINPUT_GAMEPAD_START;
        const ULONGLONG now = GetTickCount64();
        for (DWORD u = 0; u < 4; ++u) {
            // Poll connected pads every frame. An empty/errored slot is probed
            // only every 2 s, so XInputGetState does not burn time on absent pads.
            if (!PadSlotNeedsPoll(g_padConnected[u], now, g_padNextProbe[u])) continue;
            XINPUT_STATE st;
            ZeroMemory(&st, sizeof(st));
            DWORD res = getState(u, &st);
            bool connected = (res == ERROR_SUCCESS);
            if (connected != g_padConnected[u]) {
                g_padConnected[u] = connected;
                if (connected) {
                    g_padNextProbe[u] = 0;
                    padActivity = true;
                } else {
                    g_lastPadButtons[u] = 0;
                    g_padNextProbe[u] = now + kPadProbeIntervalMs;
                }
                Log("overlay: pad user=%lu %s (XInputGetState result=%lu)", (unsigned long)u,
                    connected ? "connected" : "disconnected", (unsigned long)res);
            } else if (!connected) {
                g_padNextProbe[u] = now + kPadProbeIntervalMs;
            }
            if (connected) {
                WORD b = st.Gamepad.wButtons;
                if (b != g_lastPadButtons[u]) {
                    g_lastPadButtons[u] = b;
                    padActivity = true;
                }
                if ((b & want) == want) comboDown = true;
                if (b & XINPUT_GAMEPAD_LEFT_SHOULDER) lbDown = true;
                if (b & XINPUT_GAMEPAD_RIGHT_SHOULDER) rbDown = true;
                if (b & XINPUT_GAMEPAD_DPAD_UP) dpadUp = true;
                if (b & XINPUT_GAMEPAD_DPAD_DOWN) dpadDown = true;
                SHORT lx = st.Gamepad.sThumbLX;
                SHORT ly = st.Gamepad.sThumbLY;
                SHORT rx = st.Gamepad.sThumbRX;
                SHORT ry = st.Gamepad.sThumbRY;
                if (lx > kUiPadStickThreshold || lx < -kUiPadStickThreshold ||
                    ly > kUiPadStickThreshold || ly < -kUiPadStickThreshold ||
                    rx > kUiPadStickThreshold || rx < -kUiPadStickThreshold ||
                    ry > kUiPadStickThreshold || ry < -kUiPadStickThreshold ||
                    st.Gamepad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD ||
                    st.Gamepad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD)
                    stickActive = true;
                if (ly > kUiPadStickThreshold) stickUp = true;
                if (ly < -kUiPadStickThreshold) stickDown = true;
            }
        }
        static bool s_prevPadStickActive = false;
        if (stickActive != s_prevPadStickActive) {
            padActivity = true;
            s_prevPadStickActive = stickActive;
        }
        if (gameForeground && padActivity) NoteInputDevice(kInputPad);
        if (gameForeground && !AnyPadConnected() && (int)g_lastInputDevice == kInputPad)
            NoteInputDevice(kInputKeyboard);
        if (gameForeground && comboDown && !g_prevPadComboDown) {
            g_menuOpen = !g_menuOpen;
            g_panelScroll[g_menuTab] = 0.0f;
            Log("overlay: achievements panel %s (pad Back+Start)", g_menuOpen ? "opened" : "closed");
        }
        g_prevPadComboDown = comboDown;
    } else {
        g_prevPadComboDown = false;
    }
    bool kbTabLeft = ((GetAsyncKeyState(VK_LEFT) & 0x8000) != 0) || ((GetAsyncKeyState('Q') & 0x8000) != 0);
    bool kbTabRight = ((GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0) || ((GetAsyncKeyState('E') & 0x8000) != 0);
    bool tabLeft = lbDown || kbTabLeft;
    bool tabRight = rbDown || kbTabRight;
    if (gameForeground && (kbTabLeft || kbTabRight)) NoteInputDevice(kInputKeyboard);
    if (gameForeground && (lbDown || rbDown)) NoteInputDevice(kInputPad);
    if (g_menuOpen && gameForeground) {
        if (tabLeft && !g_prevTabLeft) {
            if (lbDown) NoteInputDevice(kInputPad); else if (kbTabLeft) NoteInputDevice(kInputKeyboard);
            g_menuTab = (g_menuTab + 2) % 3;
            g_panelScroll[g_menuTab] = 0.0f;
            Log("overlay: tab -> %d", g_menuTab);
        }
        if (tabRight && !g_prevTabRight) {
            if (rbDown) NoteInputDevice(kInputPad); else if (kbTabRight) NoteInputDevice(kInputKeyboard);
            g_menuTab = (g_menuTab + 1) % 3;
            g_panelScroll[g_menuTab] = 0.0f;
            Log("overlay: tab -> %d", g_menuTab);
        }
    }
    g_prevTabLeft = tabLeft;
    g_prevTabRight = tabRight;

    LONG wheelDelta = InterlockedExchange(&g_pendingWheelDelta, 0);

    ImGui_ImplWin32_NewFrame();
    ImVec2 disp = ImGui::GetIO().DisplaySize;
    const bool validDisp = (disp.x >= 320.0f && disp.y >= 240.0f);
    float s = validDisp ? CalcScale(disp) : 1.0f;
    if (validDisp && (s > g_uiBuiltScale + 0.01f || s < g_uiBuiltScale - 0.01f)) {
        BuildUiFonts(s);
        ImGui_ImplDX9_InvalidateDeviceObjects();
        Log("overlay: UI scale %.3f -> %.3f, rebuilt fonts (desc=%dpx name=%dpx)",
            g_uiBuiltScale, s, UiDrawPx(kUiDescPx, s), UiDrawPx(kUiNamePx, s));
    }
    ImGui_ImplDX9_NewFrame();
    ImGui::NewFrame();

    if (validDisp) {
        PanelLayout L = ComputePanelLayout(disp, s);
        if (L.px >= 0.0f && L.py >= 0.0f) {
            const float viewH = L.rowsBottom - L.rowsTop;
            const float rowH = PanelRowHeight(g_menuTab, s);
            const float maxScroll = PanelMaxScroll(g_menuTab, s, viewH);
            if (g_menuOpen && gameForeground) {
                float delta = 0.0f;
                if (wheelDelta != 0) {
                    delta -= ((float)wheelDelta / 120.0f) * 3.0f * rowH;
                    NoteInputDevice(kInputKeyboard);
                }
                ULONGLONG now = GetTickCount64();
                bool up = (GetAsyncKeyState(VK_UP) & 0x8000) != 0;
                bool dn = (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0;
                bool pgup = (GetAsyncKeyState(VK_PRIOR) & 0x8000) != 0;
                bool pgdn = (GetAsyncKeyState(VK_NEXT) & 0x8000) != 0;
                bool home = (GetAsyncKeyState(VK_HOME) & 0x8000) != 0;
                bool end = (GetAsyncKeyState(VK_END) & 0x8000) != 0;
                if (up || dn || pgup || pgdn || home || end) NoteInputDevice(kInputKeyboard);
                if (PanelKeyRepeat(&g_keyRepeatUp, up, now, 350, 70)) delta -= rowH;
                if (PanelKeyRepeat(&g_keyRepeatDown, dn, now, 350, 70)) delta += rowH;
                if (PanelKeyRepeat(&g_keyRepeatPgUp, pgup, now, 350, 90)) delta -= viewH * 0.85f;
                if (PanelKeyRepeat(&g_keyRepeatPgDn, pgdn, now, 350, 90)) delta += viewH * 0.85f;
                if (PanelKeyRepeat(&g_keyRepeatHome, home, now, 1000000, 1000000)) delta = -1.0e9f;
                if (PanelKeyRepeat(&g_keyRepeatEnd, end, now, 1000000, 1000000)) delta = 1.0e9f;
                bool pdUp = (g_padComboEnabled && (dpadUp || stickUp));
                bool pdDown = (g_padComboEnabled && (dpadDown || stickDown));
                if (pdUp || pdDown) NoteInputDevice(kInputPad);
                if (PanelKeyRepeat(&g_keyRepeatPadUp, pdUp, now, 350, 80)) delta -= rowH;
                if (PanelKeyRepeat(&g_keyRepeatPadDown, pdDown, now, 350, 80)) delta += rowH;
                g_panelScroll[g_menuTab] = ClampPanelScroll(g_panelScroll[g_menuTab] + delta, maxScroll);
            } else {
                ResetPanelScrollKeys();
                g_panelScroll[g_menuTab] = ClampPanelScroll(g_panelScroll[g_menuTab], maxScroll);
            }
        }
    }

    if (validDisp) {
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        if (g_menuOpen) DrawAchievementsPanel(dl, disp, s);
        if (g_toastEnabled) {
            DrainPendingToasts();
            DrawToasts(dl, disp, s);
        } else if (g_activeToastCount > 0 || g_pendingTail != g_pendingHead) {
            DiscardPendingToasts();
        }
    }
    ImGui::EndFrame();
    ImGui::Render();
    ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
}

// ==================== INI ====================
static int ReadIniInt(const char* section, const char* key, int def) {
    char buf[32] = {0};
    GetPrivateProfileStringA(section, key, "", buf, (DWORD)sizeof(buf), g_iniPath);
    if (!buf[0]) return def;
    char* end = nullptr;
    long v = strtol(buf, &end, 0);
    if (end == buf) return def;
    return (int)v;
}
static bool ReadIniBool(const char* section, const char* key, bool def) {
    char buf[32] = {0};
    GetPrivateProfileStringA(section, key, def ? "1" : "0", buf, (DWORD)sizeof(buf), g_iniPath);
    char c = buf[0];
    return !(c == '0' || c == 'f' || c == 'F' || c == 'n' || c == 'N' || c == 0);
}

// ==================== MEMORY UTILITIES ====================
static bool BytesAt(DWORD rva, const unsigned char* want, size_t n) {
    HMODULE exe = GetModuleHandleA(nullptr);
    if (!exe) return false;
    const unsigned char* p = (const unsigned char*)exe + rva;
    MEMORY_BASIC_INFORMATION mbi;
    if (VirtualQuery(p, &mbi, sizeof(mbi)) != sizeof(mbi)) return false;
    if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
    return memcmp(p, want, n) == 0;
}

static bool SafeRead(const void* p, void* dst, size_t n) {
    if (!p || !n) return false;
    MEMORY_BASIC_INFORMATION mbi;
    if (VirtualQuery(p, &mbi, sizeof(mbi)) != sizeof(mbi)) return false;
    if (mbi.State != MEM_COMMIT) return false;
    if (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) return false;
    if (!(mbi.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ |
                         PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) return false;
    uintptr_t end = (uintptr_t)p + n;
    uintptr_t rend = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
    if (end > rend) return false;
    memcpy(dst, p, n);
    return true;
}

static bool RU32(const void* p, uint32_t& v) { return SafeRead(p, &v, 4); }
static bool RU16(const void* p, int16_t& v) { return SafeRead(p, &v, 2); }
static bool RU8(const void* p, uint8_t& v) { return SafeRead(p, &v, 1); }

// ==================== ACHIEVEMENT NATIVE REGISTRATION HOOK ====================
extern "C" void OnAchievementCall(int index, DWORD retAddr) {
    HMODULE exe = GetModuleHandleA(nullptr);
    DWORD rva = exe ? (DWORD)(retAddr - (DWORD)(uintptr_t)exe) : 0;
    int id = (index >= 0 && index < 21) ? kAchievementIdByIndex[index] : -1;
    LONG n = InterlockedIncrement(&g_calls);
    const AchInfo* a = FindAchievement(id);
    if (a) {
        Log("NATIVE-CALL #%ld: index=%d id=%d %s (%d GS) ret=%#lx rva=%#lx",
            (long)n, index, id, AchNameById(id), AchScoreById(id),
            (unsigned long)retAddr, (unsigned long)rva);
        if (g_sdMode == 1 && index >= 9 && index <= 12) {
            Log("base speedrun: DRY-RUN native achievement call index=%d id=%d reached (mode=1 no award)", index, id);
            return;
        }
        if (g_swMode == 1 && index >= 13 && index <= 15) {
            Log("swan diver: DRY-RUN native achievement call index=%d id=%d reached (mode=1 no award)", index, id);
            return;
        }
        char detail[512];
        if (index <= 8) {
            // Prologue/chapter finale scripts (indices 0..7 -> ids 1/40-46) and
            // hardest-difficulty achievement (index 8 -> id 2) only reach their native
            // award call after the in-memory f16 guard un-gate (v0.8.19).  Award
            // at the real in-game moment instead of waiting for the next level
            // load (poller fallback stays idempotent).
            if (!g_chapters) {
                Log("chapter: native achievement call index=%d id=%d ignored (Chapters=off)", index, id);
                return;
            }
            sprintf_s(detail, sizeof(detail), "chapter finale script native index %d ret rva %#lx (in-memory f16 guard un-gated)",
                index, (unsigned long)rva);
            MarkAchievement(id, "native-call-chapter", detail, false);
            return;
        }
        if (g_swProxy && g_swMode >= 2 && index >= 13 && index <= 15) {
            // v0.8.22: with SwanDiverProxy live, the verified distinct-spot count
            // is the sole source for 14/17/18.  The script's own script5 count is
            // per-level and can disagree with the cross-level spot count (one real
            // Kraken dive awarded 14 via proxy, then its native index 14 wanted 17).
            // Log the script call only; never award a second swan ID from it.
            Log("swan diver: script native achievement call index=%d id=%d (%s) observed; "
                "SwanDiverProxy verified-spot count owns 14/17/18 (native call logged only)",
                index, id, AchNameById(id));
        } else {
            sprintf_s(detail, sizeof(detail), "script native index %d ret rva %#lx", index, (unsigned long)rva);
            MarkAchievement(id, "native-call", detail, false);
        }
        if (g_sdMode >= 2 && (index == 9 || index == 10 || index == 11)) {
            int s23 = AchievementSlot(23), s24 = AchievementSlot(24), s25 = AchievementSlot(25);
            if (s23 >= 0 && s24 >= 0 && s25 >= 0 && g_seen[s23] && g_seen[s24] && g_seen[s25]) {
                MarkAchievement(27, "state-speed-demon-master",
                    "all three Base Speed Demon challenges completed (Xibalba/Valgrind/Valhalla Maze)", false);
            }
        }
    } else {
        Log("NATIVE-CALL #%ld: index=%d id=%d (unknown) ret=%#lx rva=%#lx",
            (long)n, index, id, (unsigned long)retAddr, (unsigned long)rva);
    }
}

// Stub layout (per index):  push imm8 index ; jmp StubCommon
// StubCommon must drop that pushed index before returning.
__declspec(naked) void StubCommon() {
    __asm {
        pushfd
        pushad
        mov eax, dword ptr [esp + 40]   // return address
        mov edx, dword ptr [esp + 36]   // index
        push eax
        push edx
        call OnAchievementCall
        add esp, 8
        popad
        popfd
        pop ecx                          // discard pushed index (ecx is caller-clobberable)
        ret
    }
}

__declspec(naked) void HookRegister() {
    __asm {
        cmp dword ptr [esp + 8], 0x796620
        jne hr_pass
        mov eax, dword ptr [esp + 4]
        cmp eax, 20
        ja hr_pass
        mov eax, dword ptr [eax*4 + g_stubTable]
        mov dword ptr [esp + 8], eax
        inc dword ptr [g_regSeen]
        jmp hr_go
    hr_pass:
        inc dword ptr [g_regOther]
    hr_go:
        jmp dword ptr [g_trampoline]
    }
}

static bool InstallRegisterHook() {
    HMODULE exe = GetModuleHandleA(nullptr);
    if (!exe) return false;
    if (!BytesAt(kRvaNativeRegister, kNativeRegisterHead, sizeof(kNativeRegisterHead))) {
        Log("native register prologue mismatch at %#lx", (unsigned long)((DWORD)(uintptr_t)exe + kRvaNativeRegister));
        return false;
    }
    unsigned char* mem = (unsigned char*)VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!mem) { Log("VirtualAlloc failed for register hook"); return false; }
    unsigned char* tramp = mem;
    memcpy(tramp, kNativeRegisterHead, 6);
    DWORD back = (DWORD)(uintptr_t)exe + kRvaNativeRegister + 6;
    tramp[6] = 0xE9;
    *(int32_t*)(tramp + 7) = (int32_t)(back - ((DWORD)(uintptr_t)tramp + 11));
    g_trampoline = tramp;
    for (int k = 0; k < 21; ++k) {
        unsigned char* st = mem + 0x20 + k * 16;
        st[0] = 0x6A; st[1] = (unsigned char)k;   // push imm8 k
        st[2] = 0xE9;                             // jmp StubCommon
        *(int32_t*)(st + 3) = (int32_t)((DWORD)(uintptr_t)&StubCommon - ((DWORD)(uintptr_t)st + 7));
        st[7] = 0xCC;
        g_stubTable[k] = st;
    }
    DWORD target = (DWORD)(uintptr_t)exe + kRvaNativeRegister;
    DWORD old = 0;
    if (!VirtualProtect((void*)target, 6, PAGE_EXECUTE_READWRITE, &old)) { Log("VirtualProtect failed for native register hook"); return false; }
    unsigned char patch[6]; patch[0] = 0xE9;
    *(int32_t*)(patch + 1) = (int32_t)((DWORD)(uintptr_t)&HookRegister - (target + 5));
    patch[5] = 0x90;
    memcpy((void*)target, patch, 6);
    VirtualProtect((void*)target, 6, old, &old);
    Log("hooked native register at %#lx -> %p tramp=%p stubs=%p", (unsigned long)target, (void*)&HookRegister, tramp, (void*)(mem + 0x20));
    return true;
}

// ==================== COMBAT 28/29/30/31/37/38 PROXY (v0.8.17) ====================
// PC tru.exe 0x63aaa0 is the counterpart of Xbox TU tracker 0x822f6a50, called
// from enemy-hit handler 0x63ad50 at 0x63afda.  The PC build removed the whole
// profile/counter/award block; these hooks capture the victim state health
// (+0x2c64) before/after the score call and mirror the Xbox rules in CombatProxyStep.
static const DWORD kRvaCombatTracker = 0x63aaa0 - 0x400000;
static const unsigned char kCombatTrackerHead[6] = { 0x53, 0x55, 0x8b, 0x6c, 0x24, 0x0c };
static const DWORD kRvaCombatAfter = 0x63ab6b - 0x400000;
static const unsigned char kCombatAfterHead[6] = { 0x8b, 0x4e, 0x30, 0x83, 0xc4, 0x1c };
extern "C" void* g_combatTrampoline = nullptr;
extern "C" void* g_combatAfterTrampoline = nullptr;
static volatile LONG g_combatHookInstalled = 0;
static volatile LONG g_combatAfterHookInstalled = 0;
static volatile LONG g_combatLastSeq = 0;

static DWORD SafeObjField(DWORD obj, DWORD off) {
    DWORD v = 0;
    if (obj) SafeRead((const void*)(uintptr_t)(obj + off), &v, 4);
    return v;
}

// ==================== COMBAT PROXY (v0.8.16): XBOX TRACKER MIRROR + SIDECAR ====================
struct CombatProxyVars {
    int weapons;            // adrenaline headshot kills (Xbox tracker +0x20)
    int weaponsDone;        // Weapons Master done flag (Xbox tracker +0x24)
    DWORD grenadeObj;       // last grenade/explosion object (Xbox tracker +0x0c)
    DWORD grenadeSerial;    // [obj+0x44] (Xbox tracker +0x10)
    int grenadeCount;       // Xbox tracker +0x00 list count (same obj+serial kills)
    int grenadierDone;      // Master Grenadier done flag (Xbox tracker +0x14)
    int roadkill;           // motorcycle roadkills (Xbox tracker +0x18)
    int roadkillDone;       // Master Roadkiller done flag (Xbox tracker +0x1c)
};
struct CombatProxyEvent {
    DWORD inst;             // ev+0x34
    DWORD instSerial;       // [ev+0x34 + 0x44]
    int grenadeCheck;       // Xbox [[inst+0x11c](inst,0x3a) + 0x28] == 2
    int headshot;           // byte[ev+0x6e] != 0
    float h64Before;        // victim state+0x2c64 before score call
    float h64After;         // victim state+0x2c64 after score call
    DWORD bikeObj;          // [[0xfadb58]+0xf00]
};
struct CombatProxyResult {
    int kill;               // 1 if victim health crossed >0 -> <=0
    int action;             // 0 none, 1 weapons, 2 grenade, 3 roadkill
    int count;              // resulting counter value for the action
    int awardId;            // 37/30/28 or 0
    int masterId;           // 38/31/29 or 0
};
static CombatProxyVars g_combat = {0};
static char g_combatPath[MAX_PATH] = {0};
static bool g_combatSidecarLoaded = false;

// Pure mirror of the Xbox tracker state machine (0x822f6a50) evaluated on a
// lethal hit event.  Caller fills mode/sidecar handling.
static void CombatProxyStep(CombatProxyVars* v, const CombatProxyEvent* e, CombatProxyResult* r) {
    memset(r, 0, sizeof(*r));
    int kill = (e->h64Before > 0.0f) && (e->h64After <= 0.0f);
    r->kill = kill ? 1 : 0;
    if (!kill) return;
    if (e->inst != 0) {
        // Xbox 0x822f6c5c..: grenade combo branch first (while not done)
        if (!v->grenadierDone && e->grenadeCheck == 2) {
            r->action = 2;
            if (v->grenadeObj != 0 && v->grenadeSerial == e->instSerial && e->inst == v->grenadeObj) {
                int c = v->grenadeCount + 1;
                r->count = c;
                if (c == 2) {
                    v->grenadeCount = c;
                    r->awardId = 30;
                } else if (c == 3) {
                    r->awardId = 31;
                    r->masterId = 31;
                    v->grenadierDone = 1;
                    v->grenadeCount = 0;
                } else {
                    v->grenadeCount = c;
                }
            } else {
                // new object: count=0, remember obj+serial, append {0,0} -> count 1
                v->grenadeCount = 1;
                v->grenadeObj = e->inst;
                v->grenadeSerial = e->instSerial;
                r->count = 1;
            }
            return;
        }
        // Xbox 0x822f6de0: roadkill branch (reached only when the grenade check did not match)
        if (!v->roadkillDone && e->bikeObj != 0 && e->inst == e->bikeObj) {
            int c = v->roadkill + 1;
            v->roadkill = c;
            r->action = 3;
            r->count = c;
            if (c == 1) r->awardId = 28;
            else if (c == 5) { r->awardId = 29; r->masterId = 29; v->roadkillDone = 1; }
        }
        return;
    }
    // Xbox 0x822f6e88: Weapons branch (ev+0x34 == 0, byte[ev+0x6e] != 0)
    if (v->weaponsDone) return;
    if (!e->headshot) return;
    int c = v->weapons + 1;
    v->weapons = c;
    r->action = 1;
    r->count = c;
    if (c == 1) r->awardId = 37;
    else if (c == 10) { r->awardId = 38; r->masterId = 38; v->weaponsDone = 1; }
}

// Achievement ids already reached by saved sidecar counts (0 = none).
static int CombatProxySeedAwards(const CombatProxyVars* v, int* ids, int maxIds) {
    int n = 0;
    if (!v || !ids) return 0;
    if (v->weapons >= 1 && n < maxIds) ids[n++] = 37;
    if (v->weapons >= 10 && n < maxIds) ids[n++] = 38;
    if (v->grenadierDone && n < maxIds) ids[n++] = 30;
    if (v->grenadierDone && n < maxIds) ids[n++] = 31;
    if (v->roadkill >= 1 && n < maxIds) ids[n++] = 28;
    if (v->roadkill >= 5 && n < maxIds) ids[n++] = 29;
    return n;
}

static void BuildCombatSidecarPath() {
    strcpy_s(g_combatPath, sizeof(g_combatPath), g_statePath);
    if (!g_combatPath[0]) return;
    char* dot = strrchr(g_combatPath, '.');
    if (dot) {
        size_t rem = sizeof(g_combatPath) - (size_t)(dot - g_combatPath);
        strcpy_s(dot, rem, ".combat");
    } else {
        strcat_s(g_combatPath, sizeof(g_combatPath), ".combat");
    }
}

static void LoadCombatSidecar() {
    BuildCombatSidecarPath();
    memset(&g_combat, 0, sizeof(g_combat));
    g_combatSidecarLoaded = false;
    if (!g_combatPath[0]) return;
    FILE* f = nullptr;
    if (fopen_s(&f, g_combatPath, "r") == 0 && f) {
        char line[160];
        while (fgets(line, sizeof(line), f)) {
            char* eq = strchr(line, '=');
            if (!eq) continue;
            *eq = 0;
            int v = atoi(eq + 1);
            if (v < 0) v = 0;
            if (strcmp(line, "weapons") == 0) g_combat.weapons = v;
            else if (strcmp(line, "weapons_done") == 0) g_combat.weaponsDone = v ? 1 : 0;
            else if (strcmp(line, "grenade_obj") == 0) g_combat.grenadeObj = (DWORD)v;
            else if (strcmp(line, "grenade_serial") == 0) g_combat.grenadeSerial = (DWORD)v;
            else if (strcmp(line, "grenade_count") == 0) g_combat.grenadeCount = v;
            else if (strcmp(line, "grenadier_done") == 0) g_combat.grenadierDone = v ? 1 : 0;
            else if (strcmp(line, "roadkill") == 0) g_combat.roadkill = v;
            else if (strcmp(line, "roadkill_done") == 0) g_combat.roadkillDone = v ? 1 : 0;
        }
        fclose(f);
        g_combatSidecarLoaded = true;
        Log("combat proxy: loaded sidecar %s: weapons=%d done=%d grenadeObj=%#lx serial=%#lx grenadeCount=%d grenadierDone=%d roadkill=%d done=%d",
            g_combatPath, g_combat.weapons, g_combat.weaponsDone, (unsigned long)g_combat.grenadeObj,
            (unsigned long)g_combat.grenadeSerial, g_combat.grenadeCount, g_combat.grenadierDone,
            g_combat.roadkill, g_combat.roadkillDone);
        return;
    }
    // No sidecar yet: infer from earned state (same fallback idea as swan mask)
    int s37 = AchievementSlot(37), s38 = AchievementSlot(38), s30 = AchievementSlot(30), s31 = AchievementSlot(31), s28 = AchievementSlot(28), s29 = AchievementSlot(29);
    (void)s30;
    if (s38 >= 0 && g_seen[s38]) { g_combat.weapons = 10; g_combat.weaponsDone = 1; }
    else if (s37 >= 0 && g_seen[s37]) g_combat.weapons = 1;
    if (s31 >= 0 && g_seen[s31]) g_combat.grenadierDone = 1;
    if (s29 >= 0 && g_seen[s29]) { g_combat.roadkill = 5; g_combat.roadkillDone = 1; }
    else if (s28 >= 0 && g_seen[s28]) g_combat.roadkill = 1;
    Log("combat proxy: no sidecar file yet (%s); inferred weapons=%d grenadierDone=%d roadkill=%d from saved state",
        g_combatPath, g_combat.weapons, g_combat.grenadierDone, g_combat.roadkill);
}

static void SaveCombatSidecar() {
    BuildCombatSidecarPath();
    if (!g_combatPath[0]) return;
    FILE* f = nullptr;
    if (fopen_s(&f, g_combatPath, "w") == 0 && f) {
        fprintf(f, "weapons=%d\nweapons_done=%d\ngrenade_obj=%lu\ngrenade_serial=%lu\ngrenade_count=%d\ngrenadier_done=%d\nroadkill=%d\nroadkill_done=%d\n",
            g_combat.weapons, g_combat.weaponsDone, (unsigned long)g_combat.grenadeObj,
            (unsigned long)g_combat.grenadeSerial, g_combat.grenadeCount, g_combat.grenadierDone,
            g_combat.roadkill, g_combat.roadkillDone);
        fclose(f);
    }
}

static DWORD SafeCombatState(DWORD game) {
    DWORD p = 0, vt = 0, state = 0;
    if (!game || !SafeRead((const void*)(uintptr_t)(game + 0x2d0), &p, 4) || !p) return 0;
    if (!SafeRead((const void*)(uintptr_t)p, &vt, 4) || !vt) return 0;
    if (!SafeRead((const void*)(uintptr_t)(vt + 0x2ec), &state, 4)) return 0;
    return state;
}

static volatile LONG g_combatCurSeq = 0;
static DWORD g_combatCurEv = 0;
static DWORD g_combatCurVictim = 0;
static DWORD g_combatCurState = 0;
static DWORD g_combatCurH64Before = 0;

extern "C" void OnCombatProbeEntry(const DWORD* args) {
    LONG seq = InterlockedIncrement(&g_combatProbeCount);
    InterlockedExchange(&g_combatLastSeq, seq);
    DWORD game = args ? args[1] : 0;
    DWORD state = SafeCombatState(game);
    DWORD h64 = 0;
    if (state) SafeRead((const void*)(uintptr_t)(state + 0x2c64), &h64, 4);
    g_combatCurSeq = seq;
    g_combatCurEv = args ? args[3] : 0;
    g_combatCurVictim = game;
    g_combatCurState = state;
    g_combatCurH64Before = h64;
}

// Combat proxy evaluation on the after-score hook (health after the score call
// is known).  Mirrors Xbox 0x822f6a50 rules; mode 1 = dry-run, 2 = live.
static void CombatProxyHandle(LONG seq, DWORD ev, DWORD victim, DWORD state, float h64Before, float h64After, float delta) {
    (void)victim;
    DWORD inst = 0, instSerial = 0, inst50 = 0, inst11c = 0, chk = 0;
    unsigned b6e = 0;
    long d64 = 0, d50 = 0;
    if (ev) {
        SafeRead((const void*)(uintptr_t)(ev + 0x34), &inst, 4);
        DWORD w = 0;
        if (SafeRead((const void*)(uintptr_t)(ev + 0x6c), &w, 4)) b6e = (w >> 16) & 0xffu;
        if (SafeRead((const void*)(uintptr_t)(ev + 0x64), &w, 4)) d64 = (long)(int32_t)w;
        if (SafeRead((const void*)(uintptr_t)(ev + 0x50), &w, 4)) d50 = (long)(int32_t)w;
    }
    if (inst) {
        SafeRead((const void*)(uintptr_t)(inst + 0x44), &instSerial, 4);
        SafeRead((const void*)(uintptr_t)(inst + 0x50), &inst50, 4);
        SafeRead((const void*)(uintptr_t)(inst + 0x11c), &inst11c, 4);
    }
    DWORD st54 = 0;
    if (state) SafeRead((const void*)(uintptr_t)(state + 0x54), &st54, 4);
    if (inst && inst11c == 0x6b6d10u && inst50) {
        DWORD off = (st54 & 4u) ? 0xb0u : 0x44u;
        SafeRead((const void*)(uintptr_t)(inst50 + off), &chk, 4);
    }
    DWORD bike = 0, gm = 0;
    if (SafeRead((const void*)0xfadb58u, &gm, 4) && gm) SafeRead((const void*)(uintptr_t)(gm + 0xf00), &bike, 4);
    CombatProxyEvent e;
    memset(&e, 0, sizeof(e));
    e.inst = inst;
    e.instSerial = instSerial;
    e.grenadeCheck = (int)(int32_t)chk;
    e.headshot = b6e ? 1 : 0;
    e.h64Before = h64Before;
    e.h64After = h64After;
    e.bikeObj = bike;
    int kill = (h64Before > 0.0f) && (h64After <= 0.0f);
    if (!kill) {
        if (inst && bike && inst == bike) {
            Log("combat proxy #%ld: inst==bike but hit not lethal (h64=%.2f->%.2f); ignored",
                (long)seq, (double)h64Before, (double)h64After);
        }
        return;
    }
    Log("combat proxy #%ld: KILL inst=%#lx ser=%#lx chk=%ld b6e=%u d64=%ld d50=%ld h64=%.2f->%.2f delta=%.2f bike=%#lx mode=%d",
        (long)seq, (unsigned long)inst, (unsigned long)instSerial, (long)(int32_t)chk, b6e, d64, d50,
        (double)h64Before, (double)h64After, (double)delta, (unsigned long)bike, g_combatProxy);
    if (inst && !(g_combat.grenadierDone == 0 && chk == 2)) {
        Log("combat proxy #%ld: non-grenade instigator: inst=%#lx ser=%#lx inst50=%#lx inst11c=%#lx chk=%ld st54=%#lx bike=%#lx%s",
            (long)seq, (unsigned long)inst, (unsigned long)instSerial, (unsigned long)inst50,
            (unsigned long)inst11c, (long)(int32_t)chk, (unsigned long)st54, (unsigned long)bike,
            (bike && inst == bike) ? " (inst==bike)" : "");
    }
    CombatProxyResult r;
    CombatProxyStep(&g_combat, &e, &r);
    if (r.action == 0) {
        Log("combat proxy #%ld: lethal hit not counted by Xbox tracker rules (inst=%#lx b6e=%u chk=%ld)",
            (long)seq, (unsigned long)inst, b6e, (long)(int32_t)chk);
        return;
    }
    char d[512];
    if (r.action == 1) {
        sprintf_s(d, sizeof(d), "adrenaline headshot kills=%d/10 (PC combat proxy: ev+0x34=0, ev+0x6e!=0, lethal hit)",
            g_combat.weapons);
        Log("combat proxy #%ld: weapons kill count=%d/10 mode=%d", (long)seq, g_combat.weapons, g_combatProxy);
    } else if (r.action == 2) {
        sprintf_s(d, sizeof(d), "kills with one grenade=%d/3 (PC combat proxy: obj=%#lx serial=%#lx; 2 kills=id 30, 3 kills=id 31)",
            r.count, (unsigned long)inst, (unsigned long)instSerial);
        Log("combat proxy #%ld: grenade kill obj=%#lx serial=%#lx count=%d/3%s mode=%d", (long)seq,
            (unsigned long)inst, (unsigned long)instSerial, r.count,
            r.masterId == 31 ? " (Master Grenadier reached)" : "", g_combatProxy);
    } else {
        sprintf_s(d, sizeof(d), "motorcycle roadkills=%d/5 (PC combat proxy: inst=%#lx serial=%#lx, inst==[[0xfadb58]+0xf00])",
            g_combat.roadkill, (unsigned long)inst, (unsigned long)instSerial);
        Log("combat proxy #%ld: roadkill count=%d/5 inst=%#lx serial=%#lx%s mode=%d", (long)seq,
            g_combat.roadkill, (unsigned long)inst, (unsigned long)instSerial,
            r.masterId == 29 ? " (Master Roadkiller reached)" : "", g_combatProxy);
    }
    if (r.awardId || r.masterId) {
        if (g_combatProxy >= 2) {
            if (r.awardId) MarkAchievement(r.awardId, "state-combat-proxy-count", d, false);
            if (r.masterId && r.masterId != r.awardId) MarkAchievement(r.masterId, "state-combat-proxy-count", d, false);
            SaveCombatSidecar();
        } else {
            Log("combat proxy #%ld: DRY-RUN would award id %d%s (mode=1: no award, no sidecar write)",
                (long)seq, r.awardId, (r.masterId && r.masterId != r.awardId) ? " + master" : "");
            if (r.masterId && r.masterId != r.awardId)
                Log("combat proxy #%ld: DRY-RUN would also award master id %d (mode=1)", (long)seq, r.masterId);
        }
    } else if (g_combatProxy >= 2) {
        SaveCombatSidecar();
    }
}

// After-score callback: called at 0x63ab6b right after call 0x637590 / add esp,0x1c.
// ebx = world/victim state pointer, ebp = out float* (hit delta), esi = event, edi = victim entity.
extern "C" void OnCombatAfter(DWORD state, DWORD outPtr, DWORD ev, DWORD victim) {
    LONG seq = InterlockedCompareExchange(&g_combatLastSeq, 0, 0);
    DWORD bits = 0;
    if (state) SafeRead((const void*)(uintptr_t)(state + 0x2c64), &bits, 4);
    float h64 = 0.0f, delta = 0.0f;
    memcpy(&h64, &bits, 4);
    if (outPtr) SafeRead((const void*)(uintptr_t)outPtr, &delta, 4);
    if (g_combatProxy > 0) {
        DWORD useState = state ? state : g_combatCurState;
        if (!useState) return;
        float h64Before = 0.0f;
        DWORD beforeBits = g_combatCurH64Before;
        memcpy(&h64Before, &beforeBits, 4);
        DWORD useEv = ev ? ev : g_combatCurEv;
        DWORD useVictim = victim ? victim : g_combatCurVictim;
        CombatProxyHandle(seq, useEv, useVictim, useState, h64Before, h64, delta);
    }
}

__declspec(naked) void HookCombatTracker() {
    __asm {
        pushfd
        pushad
        lea eax, [esp + 40]
        push eax
        call OnCombatProbeEntry
        add esp, 4
        popad
        popfd
        jmp dword ptr [g_combatTrampoline]
    }
}

__declspec(naked) void HookCombatAfter() {
    __asm {
        pushfd
        pushad
        mov eax, dword ptr [esp + 16]   // saved ebx = world/victim state pointer
        mov ecx, dword ptr [esp + 8]    // saved ebp = out float* (arg1 of 0x63aaa0)
        mov edx, dword ptr [esp + 4]    // saved esi = event struct
        mov ebx, dword ptr [esp + 0]    // saved edi = victim entity
        sub esp, 16
        mov dword ptr [esp + 0], eax    // arg1 state
        mov dword ptr [esp + 4], ecx    // arg2 out float*
        mov dword ptr [esp + 8], edx    // arg3 event
        mov dword ptr [esp + 12], ebx   // arg4 victim entity
        call OnCombatAfter
        add esp, 16
        popad
        popfd
        jmp dword ptr [g_combatAfterTrampoline]
    }
}

static bool InstallCombatProbeHook() {
    HMODULE exe = GetModuleHandleA(nullptr);
    if (!exe) return false;
    if (!BytesAt(kRvaCombatTracker, kCombatTrackerHead, sizeof(kCombatTrackerHead))) {
        Log("combat probe: tracker prologue mismatch at %#lx",
            (unsigned long)((DWORD)(uintptr_t)exe + kRvaCombatTracker));
        return false;
    }
    unsigned char* mem = (unsigned char*)VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!mem) { Log("combat probe: VirtualAlloc failed"); return false; }
    unsigned char* tramp = mem;
    memcpy(tramp, kCombatTrackerHead, sizeof(kCombatTrackerHead));
    DWORD back = (DWORD)(uintptr_t)exe + kRvaCombatTracker + (DWORD)sizeof(kCombatTrackerHead);
    tramp[sizeof(kCombatTrackerHead)] = 0xE9;
    *(int32_t*)(tramp + sizeof(kCombatTrackerHead) + 1) =
        (int32_t)(back - ((DWORD)(uintptr_t)tramp + sizeof(kCombatTrackerHead) + 5));
    g_combatTrampoline = tramp;
    DWORD target = (DWORD)(uintptr_t)exe + kRvaCombatTracker;
    DWORD old = 0;
    if (!VirtualProtect((void*)target, sizeof(kCombatTrackerHead), PAGE_EXECUTE_READWRITE, &old)) {
        Log("combat probe: VirtualProtect failed (%lu)", (unsigned long)GetLastError());
        return false;
    }
    unsigned char patch[sizeof(kCombatTrackerHead)];
    memset(patch, 0x90, sizeof(patch));
    patch[0] = 0xE9;
    *(int32_t*)(patch + 1) = (int32_t)((DWORD)(uintptr_t)&HookCombatTracker - (target + 5));
    memcpy((void*)target, patch, sizeof(patch));
    VirtualProtect((void*)target, sizeof(kCombatTrackerHead), old, &old);
    InterlockedExchange(&g_combatHookInstalled, 1);
    Log("hooked combat tracker at %#lx -> %p tramp=%p (CombatProxy=%d)",
        (unsigned long)target, (void*)&HookCombatTracker, tramp, g_combatProxy);

    if (!BytesAt(kRvaCombatAfter, kCombatAfterHead, sizeof(kCombatAfterHead))) {
        Log("combat probe: after-score prologue mismatch at %#lx",
            (unsigned long)((DWORD)(uintptr_t)exe + kRvaCombatAfter));
        return true;
    }
    unsigned char* mem2 = (unsigned char*)VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!mem2) { Log("combat probe: VirtualAlloc failed for after hook"); return true; }
    unsigned char* tramp2 = mem2;
    memcpy(tramp2, kCombatAfterHead, sizeof(kCombatAfterHead));
    DWORD back2 = (DWORD)(uintptr_t)exe + kRvaCombatAfter + (DWORD)sizeof(kCombatAfterHead);
    tramp2[sizeof(kCombatAfterHead)] = 0xE9;
    *(int32_t*)(tramp2 + sizeof(kCombatAfterHead) + 1) =
        (int32_t)(back2 - ((DWORD)(uintptr_t)tramp2 + sizeof(kCombatAfterHead) + 5));
    g_combatAfterTrampoline = tramp2;
    DWORD target2 = (DWORD)(uintptr_t)exe + kRvaCombatAfter;
    DWORD old2 = 0;
    if (!VirtualProtect((void*)target2, sizeof(kCombatAfterHead), PAGE_EXECUTE_READWRITE, &old2)) {
        Log("combat probe: VirtualProtect failed for after hook (%lu)", (unsigned long)GetLastError());
        return true;
    }
    unsigned char patch2[sizeof(kCombatAfterHead)];
    memset(patch2, 0x90, sizeof(patch2));
    patch2[0] = 0xE9;
    *(int32_t*)(patch2 + 1) = (int32_t)((DWORD)(uintptr_t)&HookCombatAfter - (target2 + 5));
    memcpy((void*)target2, patch2, sizeof(patch2));
    VirtualProtect((void*)target2, sizeof(kCombatAfterHead), old2, &old2);
    InterlockedExchange(&g_combatAfterHookInstalled, 1);
    Log("hooked combat after-score at %#lx -> %p tramp=%p (CombatProxy=%d)",
        (unsigned long)target2, (void*)&HookCombatAfter, tramp2, g_combatProxy);
    return true;
}

// ==================== CLIMBER 21/22 (CHIMNEY JUMPS) PROBE / PROXY (v0.8.17) ====================
// PC tru.exe 0x75e350 is the counterpart of Xbox context-0x395 handler 0x82460920
// (wall-kick / chimney counter): when its context condition is true it increments
// [this+0x4ec] at 0x75e37f, and 0x75e390 resets [this+0x4ec] to 0 (Xbox
// 0x82460a68).  The PC build removed the award block; thresholds come from the
// PC equivalent bytes [[0xe7f094]+0x50]+0x844/+0x845 (Xbox +0x844/+0x845 were 2/4).
static const DWORD kRvaClimbCtx395 = 0x75e350 - 0x400000;
static const unsigned char kClimbCtx395Head[6] = {0x51, 0x56, 0x8b, 0x74, 0x24, 0x0c};
static const DWORD kRvaClimbKickInc = 0x75e37f - 0x400000;
static const unsigned char kClimbKickIncHead[7] = {0x83, 0x86, 0xec, 0x04, 0x00, 0x00, 0x01};
static const DWORD kRvaClimbKickReset = 0x75e390 - 0x400000;
static const unsigned char kClimbKickResetHead[14] = {0x8b, 0x44, 0x24, 0x04, 0xc7, 0x80, 0xec, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
extern "C" void* g_climbCtx395Tramp = nullptr;
extern "C" void* g_climbKickIncTramp = nullptr;
extern "C" void* g_climbKickResetTramp = nullptr;
static volatile LONG g_climbHookCount = 0;
static volatile LONG g_climbCtxCount = 0;
static volatile LONG g_climbKickCount = 0;
static volatile LONG g_climbResetCount = 0;

static int ClimbAwardsForCount(int countAfter, int thr2, int thr4, int* ids, int maxIds) {
    int n = 0;
    if (!ids) return 0;
    if (countAfter >= thr2 && n < maxIds) ids[n++] = 21;
    if (countAfter >= thr4 && n < maxIds) ids[n++] = 22;
    return n;
}

static void ClimbReadThresholds(int* thr2, int* thr4) {
    int t2 = 2, t4 = 4;
    DWORD player = 0, p50 = 0;
    if (SafeRead((const void*)0xe7f094u, &player, 4) && player &&
        SafeRead((const void*)(uintptr_t)(player + 0x50), &p50, 4) && p50) {
        unsigned char b2 = 0, b4 = 0;
        if (SafeRead((const void*)(uintptr_t)(p50 + 0x844), &b2, 1) && b2 > 0 && b2 < 32) t2 = b2;
        if (SafeRead((const void*)(uintptr_t)(p50 + 0x845), &b4, 1) && b4 > 0 && b4 < 32) t4 = b4;
    }
    if (thr2) *thr2 = t2;
    if (thr4) *thr4 = t4;
}

extern "C" void OnClimbCtx395(DWORD thisPtr) {
    LONG n = InterlockedIncrement(&g_climbCtxCount);
    if (n <= 40 || (n & 0xff) == 0) {
        DWORD cnt = thisPtr ? SafeObjField(thisPtr, 0x4ec) : 0;
        DWORD gm = 0, ctx = 0;
        if (SafeRead((const void*)0xfadb58u, &gm, 4) && gm) SafeRead((const void*)(uintptr_t)(gm + 0xf10), &ctx, 4);
        Log("climber: ctx395 handler #%ld this=%#lx count=%lu ctxOwner=%#lx same=%d", (long)n,
            (unsigned long)thisPtr, (unsigned long)cnt, (unsigned long)ctx, thisPtr == ctx ? 1 : 0);
    }
}

extern "C" void OnClimbKick(DWORD thisPtr) {
    LONG seq = InterlockedIncrement(&g_climbKickCount);
    LONG before = (LONG)SafeObjField(thisPtr, 0x4ec);
    LONG after = before + 1;
    int thr2 = 2, thr4 = 4;
    ClimbReadThresholds(&thr2, &thr4);
    Log("climber #%ld: KICK this=%#lx count %ld -> %ld (thresholds %d/%d mode=%d)", (long)seq,
        (unsigned long)thisPtr, before, after, thr2, thr4, g_climbProxy);
    int ids[4];
    int n = ClimbAwardsForCount((int)after, thr2, thr4, ids, 4);
    for (int k = 0; k < n; ++k) {
        int thr = (ids[k] == 21) ? thr2 : thr4;
        char d[512];
        sprintf_s(d, sizeof(d), "chimney jump wall kicks=%ld (threshold=%d; PC climber proxy context 0x395 handler 0x75e37f, this=%#lx)",
            after, thr, (unsigned long)thisPtr);
        if (g_climbProxy >= 2) MarkAchievement(ids[k], "state-climber-proxy-count", d, false);
        else Log("climber #%ld: DRY-RUN would award id %d (wall kicks=%ld >= threshold %d, mode=1)", (long)seq,
            ids[k], after, thr);
    }
}

extern "C" void OnClimbReset(DWORD thisPtr) {
    LONG n = InterlockedIncrement(&g_climbResetCount);
    if (n <= 40 || (n & 0xff) == 0) {
        LONG before = (LONG)SafeObjField(thisPtr, 0x4ec);
        Log("climber: RESET #%ld this=%#lx count %ld -> 0", (long)n, (unsigned long)thisPtr, before);
    }
}

__declspec(naked) void HookClimbCtx395() {
    __asm {
        pushfd
        pushad
        mov eax, dword ptr [esp + 40]   // arg1 = this (entry [esp+4] + 36)
        push eax
        call OnClimbCtx395
        add esp, 4
        popad
        popfd
        jmp dword ptr [g_climbCtx395Tramp]
    }
}

__declspec(naked) void HookClimbKickInc() {
    __asm {
        pushfd
        pushad
        mov eax, dword ptr [esp + 4]    // saved esi = this pointer
        push eax
        call OnClimbKick
        add esp, 4
        popad
        popfd
        jmp dword ptr [g_climbKickIncTramp]
    }
}

__declspec(naked) void HookClimbKickReset() {
    __asm {
        pushfd
        pushad
        mov eax, dword ptr [esp + 40]   // arg1 = this (entry [esp+4] + 36)
        push eax
        call OnClimbReset
        add esp, 4
        popad
        popfd
        jmp dword ptr [g_climbKickResetTramp]
    }
}

static bool InstallSingleHook(const char* name, DWORD rva, const unsigned char* head, size_t len, void* hookFn, void** trampOut) {
    HMODULE exe = GetModuleHandleA(nullptr);
    if (!exe) return false;
    DWORD target = (DWORD)(uintptr_t)exe + rva;
    if (!BytesAt(rva, head, (int)len)) {
        Log("climber hook: %s prologue mismatch at %#lx", name, (unsigned long)target);
        return false;
    }
    unsigned char* mem = (unsigned char*)VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!mem) { Log("climber hook: VirtualAlloc failed for %s", name); return false; }
    memcpy(mem, head, len);
    mem[len] = 0xE9;
    DWORD back = target + (DWORD)len;
    *(int32_t*)(mem + len + 1) = (int32_t)(back - ((DWORD)(uintptr_t)mem + (int32_t)len + 5));
    *trampOut = mem;
    DWORD old = 0;
    if (!VirtualProtect((void*)target, len, PAGE_EXECUTE_READWRITE, &old)) {
        Log("climber hook: VirtualProtect failed for %s (%lu)", name, (unsigned long)GetLastError());
        return false;
    }
    unsigned char patch[16];
    memset(patch, 0x90, sizeof(patch));
    patch[0] = 0xE9;
    *(int32_t*)(patch + 1) = (int32_t)((DWORD)(uintptr_t)hookFn - (target + 5));
    memcpy((void*)target, patch, len);
    VirtualProtect((void*)target, len, old, &old);
    InterlockedIncrement(&g_climbHookCount);
    Log("hooked climber %s at %#lx -> %p tramp=%p (ClimberProxy=%d)", name, (unsigned long)target, hookFn, mem, g_climbProxy);
    return true;
}

static bool InstallClimberHooks() {
    bool ok = true;
    if (!InstallSingleHook("ctx395-entry", kRvaClimbCtx395, kClimbCtx395Head, sizeof(kClimbCtx395Head), (void*)&HookClimbCtx395, &g_climbCtx395Tramp)) ok = false;
    if (!InstallSingleHook("kick-inc", kRvaClimbKickInc, kClimbKickIncHead, sizeof(kClimbKickIncHead), (void*)&HookClimbKickInc, &g_climbKickIncTramp)) ok = false;
    if (!InstallSingleHook("kick-reset", kRvaClimbKickReset, kClimbKickResetHead, sizeof(kClimbKickResetHead), (void*)&HookClimbKickReset, &g_climbKickResetTramp)) ok = false;
    return ok;
}

// ==================== S3: PANEL INPUT BLOCK (PCCombinationInputDevice poll) ====================
// PCCombinationInputDevice (vtable 0x844c54) slot +8 = 0x483db0 merges the
// keyboard/mouse/pad sub-device polls. It is thiscall (ecx=this) with three
// stack args (record buffer, max record count, flag) and ends in `ret 0xc`.
// Each returned record is 16 bytes: +0 = type (1 digital / 2 axis), +4 = code
// index, +8 = timestamp, +0xc = float value. Zeroing +0xc only (keeping +0/+4/+8)
// while the achievements panel is open hides game input from the engine.
// After closing the panel, keep blocking until every held type-1 control
// (key/button/trigger) is released; type-2 axes (stick/mouse) are zeroed while
// latched but do not keep the latch stuck on drift. The overlay itself still
// polls raw GetAsyncKeyState / XInputGetState, so panel navigation is unaffected.
static const DWORD kRvaCombinedInputPoll = 0x483db0 - 0x400000;
static const unsigned char kCombinedInputPollHead[6] = {
    0x51,                         // push ecx
    0x55,                         // push ebp
    0x8b, 0x6c, 0x24, 0x10        // mov ebp, dword ptr [esp + 0x10]
};
extern "C" void* g_combinedInputTramp = nullptr;
static volatile LONG g_inputBlockLatch = 0;
static volatile LONG g_inputBlockActiveLogged = 0;

// Pure record pass: zero the +0xc value dword of each record; *held reports
// whether any type-1 record carried a nonzero value BEFORE zeroing (keeps the
// post-close latch until keys/buttons/triggers are up). Returns records handled.
static int ZeroInputRecordValues(void* buf, int count, int maxCount, bool* held) {
    if (held) *held = false;
    if (!buf || count <= 0) return 0;
    if (maxCount > 0 && count > maxCount) count = maxCount;
    if (count > 0x4000) count = 0x4000;
    unsigned char* p = (unsigned char*)buf;
    bool any = false;
    for (int i = 0; i < count; ++i, p += 16) {
        int type = *(const int*)(p + 0);
        unsigned int bits = *(const unsigned int*)(p + 0xc);
        if (type == 1 && (bits & 0x7fffffffu) != 0u) any = true;
        *(unsigned int*)(p + 0xc) = 0u;
    }
    if (held) *held = any;
    return count;
}

// Called by the poll hook after the original 0x483db0 returned `count`.
extern "C" int OnCombinedInputPoll(void* buf, int count, int maxCount) {
    bool panelOpen = g_overlayEnabled && InterlockedCompareExchange(&g_overlayHookInstalled, 0, 0) != 0 &&
                     g_menuOpen;
    LONG latched = InterlockedCompareExchange(&g_inputBlockLatch, 0, 0);
    if (!panelOpen && !latched) return count;
    bool held = false;
    int n = ZeroInputRecordValues(buf, count, maxCount, &held);
    bool keep = panelOpen || held;
    if (keep) {
        InterlockedExchange(&g_inputBlockLatch, 1);
        if (panelOpen && !InterlockedCompareExchange(&g_inputBlockActiveLogged, 1, 0))
            Log("input block: panel open, zeroing game input values (records=%d held=%d)", n, held ? 1 : 0);
    } else {
        InterlockedExchange(&g_inputBlockLatch, 0);
        if (InterlockedExchange(&g_inputBlockActiveLogged, 0))
            Log("input block: released after all held keys/buttons came up (records=%d)", n);
    }
    return count;
}

// Naked wrapper: re-enter the original trampoline with the untouched thiscall
// arguments, save its returned count in the pushad EAX slot, run the helper on
// the returned records, then restore and return with the original `ret 0xc`.
__declspec(naked) void HookCombinedInputPoll() {
    __asm {
        pushfd
        pushad
        mov ecx, dword ptr [esp + 0x18]   // ecx = original this
        mov eax, dword ptr [esp + 0x28]   // arg1 = record buffer
        mov edx, dword ptr [esp + 0x2c]   // arg2 = max record count
        mov ebx, dword ptr [esp + 0x30]   // arg3 = caller flag
        push ebx
        push edx
        push eax
        call dword ptr [g_combinedInputTramp]
        mov dword ptr [esp + 0x1c], eax   // save returned count for popad
        mov edx, dword ptr [esp + 0x2c]   // max
        mov ebx, dword ptr [esp + 0x28]   // buf
        push edx
        push eax                          // count
        push ebx
        call OnCombinedInputPoll
        add esp, 12
        popad
        popfd
        ret 0xc
    }
}

static bool InstallInputBlockHook() {
    HMODULE exe = GetModuleHandleA(nullptr);
    if (!exe) return false;
    DWORD target = (DWORD)(uintptr_t)exe + kRvaCombinedInputPoll;
    if (!BytesAt(kRvaCombinedInputPoll, kCombinedInputPollHead, sizeof(kCombinedInputPollHead))) {
        Log("input block: combined input poll prologue mismatch at %#lx", (unsigned long)target);
        return false;
    }
    unsigned char* mem = (unsigned char*)VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!mem) { Log("input block: VirtualAlloc failed"); return false; }
    memcpy(mem, kCombinedInputPollHead, sizeof(kCombinedInputPollHead));
    mem[sizeof(kCombinedInputPollHead)] = 0xE9;
    DWORD back = target + (DWORD)sizeof(kCombinedInputPollHead);
    *(int32_t*)(mem + sizeof(kCombinedInputPollHead) + 1) =
        (int32_t)(back - ((DWORD)(uintptr_t)mem + (int32_t)sizeof(kCombinedInputPollHead) + 5));
    g_combinedInputTramp = mem;
    DWORD old = 0;
    if (!VirtualProtect((void*)target, sizeof(kCombinedInputPollHead), PAGE_EXECUTE_READWRITE, &old)) {
        Log("input block: VirtualProtect failed (%lu)", (unsigned long)GetLastError());
        return false;
    }
    unsigned char patch[sizeof(kCombinedInputPollHead)];
    memset(patch, 0x90, sizeof(patch));
    patch[0] = 0xE9;
    *(int32_t*)(patch + 1) =
        (int32_t)((DWORD)(uintptr_t)&HookCombinedInputPoll - (target + 5));
    memcpy((void*)target, patch, sizeof(patch));
    VirtualProtect((void*)target, sizeof(kCombinedInputPollHead), old, &old);
    Log("input block: hooked combined input poll at %#lx -> %p tramp=%p", (unsigned long)target, (void*)&HookCombinedInputPoll, mem);
    return true;
}


// ==================== DLC2 57 (SHADOW COMBAT MASTER): VM op65 HINT_11 HOOK ====================
// Script 23101 func3 (loaded from dlc_yggdrasil_end / dlc_yggdrasil_hall02) is
// the DLC2 hint/tutorial manager.  Its hint_11 block calls uipopupmgr funcs[8]
// at code offset 0xaa0; the Xbox version called achievement funcs[20] (id 57)
// immediately after (offset 0xab0), which B281 replaced with op00 markers on PC.
// We locate the loaded script copy by its unique prologue signature at 0x784,
// remember the relocated op65 operand address (0xaa4), and check it in a thin
// wrapper around the VM op65 handler (0x57de34).
static const DWORD kRvaOp65Handler = 0x57de34 - 0x400000;
static const unsigned char kOp65HandlerHead[11] = {
    0x8b, 0x45, 0x0c, 0x8b, 0x08, 0x83, 0xc0, 0x04, 0x89, 0x45, 0x0c
};
extern "C" void* g_op65Trampoline = nullptr;
static volatile LONG g_op65HookInstalled = 0;
static DWORD g_hint11Operands[8] = {0};
static DWORD g_hint12Operands[8] = {0};
static volatile LONG g_hintTargetCount = 0;
static char g_hintScanLevel[64] = {0};
static DWORD g_hintLastScanTick = 0;
static int g_dlc2HintProxy = 0; // [Achievements] Dlc2HintProxy, PC-only proxy off by default

static void OnSpeedRunOp65(DWORD operandAddr);
static void OnSpeedDemonOp65(DWORD operandAddr);
static void OnSwanOp65(DWORD operandAddr);

extern "C" void OnOp65Call(DWORD operandAddr) {
    OnSpeedRunOp65(operandAddr);
    OnSpeedDemonOp65(operandAddr);
    OnSwanOp65(operandAddr);
    LONG n = InterlockedCompareExchange(&g_hintTargetCount, 0, 0);
    if (n <= 0) return;
    if (n > 8) n = 8;
    for (LONG i = 0; i < n; ++i) {
        if (g_hint11Operands[i] == operandAddr) {
            MarkAchievement(57, "state-dlc2-hint11",
                "script 23101 hint_11 tutorial popup (DLC2 combat tutorial)", false);
            return;
        }
        if (g_dlc2HintProxy && g_hint12Operands[i] == operandAddr) {
            MarkAchievement(57, "state-dlc2-hint12-proxy",
                "PC proxy: script 23101 hint_12 lock-on tutorial hint (hint_11 shadow-fire hint never fires on PC)", false);
            return;
        }
    }
}

__declspec(naked) void HookOp65Handler() {
    __asm {
        pushfd
        pushad
        mov eax, dword ptr [ebp + 0xc]   // pointer to current op65 operand word
        push eax
        call OnOp65Call
        add esp, 4
        popad
        popfd
        jmp dword ptr [g_op65Trampoline]
    }
}

static bool InstallOp65Hook() {
    HMODULE exe = GetModuleHandleA(nullptr);
    if (!exe) return false;
    if (!BytesAt(kRvaOp65Handler, kOp65HandlerHead, sizeof(kOp65HandlerHead))) {
        Log("op65 hook: VM handler prologue mismatch at %#lx", (unsigned long)((DWORD)(uintptr_t)exe + kRvaOp65Handler));
        return false;
    }
    unsigned char* mem = (unsigned char*)VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!mem) { Log("op65 hook: VirtualAlloc failed"); return false; }
    unsigned char* tramp = mem;
    memcpy(tramp, kOp65HandlerHead, sizeof(kOp65HandlerHead));
    DWORD back = (DWORD)(uintptr_t)exe + kRvaOp65Handler + (DWORD)sizeof(kOp65HandlerHead);
    tramp[sizeof(kOp65HandlerHead)] = 0xE9;
    *(int32_t*)(tramp + sizeof(kOp65HandlerHead) + 1) =
        (int32_t)(back - ((DWORD)(uintptr_t)tramp + sizeof(kOp65HandlerHead) + 5));
    g_op65Trampoline = tramp;
    DWORD target = (DWORD)(uintptr_t)exe + kRvaOp65Handler;
    DWORD old = 0;
    if (!VirtualProtect((void*)target, sizeof(kOp65HandlerHead), PAGE_EXECUTE_READWRITE, &old)) {
        Log("op65 hook: VirtualProtect failed (%lu)", (unsigned long)GetLastError());
        return false;
    }
    unsigned char patch[sizeof(kOp65HandlerHead)];
    memset(patch, 0x90, sizeof(patch));
    patch[0] = 0xE9;
    *(int32_t*)(patch + 1) = (int32_t)((DWORD)(uintptr_t)&HookOp65Handler - (target + 5));
    memcpy((void*)target, patch, sizeof(patch));
    VirtualProtect((void*)target, sizeof(kOp65HandlerHead), old, &old);
    InterlockedExchange(&g_op65HookInstalled, 1);
    Log("hooked VM op65 handler at %#lx -> %p tramp=%p", (unsigned long)target, (void*)&HookOp65Handler, tramp);
    return true;
}

// Unique non-relocated dwords at script 23101 func3 start (section data 0x784):
// markers 0x28..0x32, load local0, push 0x21, eq, jz 0x24.
static const DWORD kHint11Func3Sig[15] = {
    0x00000028, 0x00000029, 0x0000002a, 0x0000002b, 0x0000002c,
    0x0000002d, 0x0000002e, 0x0000002f, 0x00000030, 0x00000031,
    0x00000032, 0x08000000, 0x03000021, 0x45000000, 0x64000024
};
static const DWORD kHint11SigToOperand = 0xaa4 - 0x784; // 0x320: op65 operand word (hint_11 popup)
static const DWORD kHint12OperandOff = 0xb4c - 0x784;  // 0x3c8: op65 operand word (hint_12 lock-on hint)

// ==================== UNIFIED SCRIPT SCAN ENGINE (v0.8.37) ====================
// v0.8.35 moved the in-memory script searches to a worker thread, but every
// family still walked all private writable memory separately with nested
// signature loops (about 100 s per pass on a loaded level).  A single scan
// blocked the worker for minutes, so the published level snapshot went stale,
// new levels were scanned with old state and chapter/speed-demon guards were
// patched after the player had already moved on.  v0.8.37 scans all enabled
// families in one pass, prefiltered by one DWORD anchor per signature (small
// per-pass bloom filter + bucket list), and commits hits/patches only while
// the published snapshot generation is still current.
#define SCRIPT_SCAN_PATTERN_COUNT 26
#define SCRIPT_SCAN_HINT_PATTERN 0
#define SCRIPT_SCAN_SR_BASE 1
#define SCRIPT_SCAN_SD_BASE 6
#define SCRIPT_SCAN_SW_BASE 13
#define SCRIPT_SCAN_CH_BASE 17
#define SCRIPT_SCAN_MASK_HINT (1u << SCRIPT_SCAN_HINT_PATTERN)
#define SCRIPT_SCAN_MASK_SR_ALL (0x1Fu << SCRIPT_SCAN_SR_BASE)
#define SCRIPT_SCAN_MASK_SD_ALL (0x7Fu << SCRIPT_SCAN_SD_BASE)
#define SCRIPT_SCAN_MASK_SW_ALL (0xFu << SCRIPT_SCAN_SW_BASE)
#define SCRIPT_SCAN_MASK_CH_ALL (0x1FFu << SCRIPT_SCAN_CH_BASE)
#define SCRIPT_SCAN_MAX_HITS 512
#define SCRIPT_ANCHOR_BUCKETS 64

enum ScriptScanFamilyMask {
    SCRIPT_FAM_HINT = 1u << 0,
    SCRIPT_FAM_SR = 1u << 1,
    SCRIPT_FAM_SD = 1u << 2,
    SCRIPT_FAM_SW = 1u << 3,
    SCRIPT_FAM_CH = 1u << 4,
    SCRIPT_FAM_ALL = 0x1Fu
};

enum ScriptScanCycleResult {
    SCRIPT_SCAN_IDLE = 0,
    SCRIPT_SCAN_DONE = 1,
    SCRIPT_SCAN_STALE = 2
};

static int LevelPrefix(const char* name);
static volatile LONG g_scanInputGen = 0;
static CRITICAL_SECTION g_scanInputLock;
static bool g_scanInputLockInit = false;
static int RunScriptScanCycle(DWORD familyMask, DWORD obj, const char* levelName,
                              LONG expectedGen, bool checkGen);

static void UpdateHintTargets(const char* levelName) {
    if (!levelName || !levelName[0]) return;
    RunScriptScanCycle(SCRIPT_FAM_HINT, 0, levelName, 0, false);
}


// ==================== DLC2 55/56 TIMED SPEED RUNS (IN-MEMORY F16 UN-GATING) ====================
// Refinery Speed Run (55, <40 s): start 26312 (dlc2_goo_room / dlc2_hall_ceremony_goo),
//   finish 25086 (dlc2_goo_room) and 24994 func4 (dlc2_goo_room + dlc2_hall_ceremony_goo).
// Right of Passage (56, <60 s): start 26334 + finish 26335 (dlc2_hall_machine_ceremony).
// All five functions open with corebase.f16 -> op06 -> op64 (jz skip).  Masked
// signatures ignore relocated operands and the guard word; patching only the
// guard's op64 arg to 0 makes jz fall through to the next instruction, so the
// original clock[4]/[0]/[7]/[1] code runs.  B281 replaced the PC award op65 with
// four op00 words, so success is observed at the finish print call (op66 to
// corebase funcs[3] with "Refinery Speed Run Completed In: " / "Right of
// Passage Completed In: "), which is only reached when elapsed < threshold.
static int g_srMode = 2; // [Achievements] Dlc2SpeedRun: 0 off, 1 probe (log only), 2 live award (default live once Enabled=1)

// Returns nullptr when the achievement can be earned with the current
// [Achievements] options; otherwise a short requirement label for the panel.
// Earned rows ignore this state (persisted unlocks stay earned).
static const char* AchievementUnavailableRequirement(int slot) {
    if (slot < 0 || slot >= kAchievementCount) return nullptr;
    const int id = kAchievements[slot].id;
    switch (id) {
    case 14:
    case 17:
    case 18:
        if (g_swMode >= 2 && g_swProxy) return nullptr;
        if (g_swMode < 2 && !g_swProxy) return "UNAVAILABLE - needs SwanDiver=2 + SwanDiverProxy=1";
        if (g_swMode < 2) return "UNAVAILABLE - needs SwanDiver=2";
        return "UNAVAILABLE - needs SwanDiverProxy=1";
    case 21:
    case 22:
        return g_climbProxy >= 2 ? nullptr : "UNAVAILABLE - needs ClimberProxy=2";
    case 23:
    case 24:
    case 25:
    case 27:
        return g_sdMode >= 2 ? nullptr : "UNAVAILABLE - needs BaseSpeedDemon=2";
    case 28:
    case 29:
    case 30:
    case 31:
    case 37:
    case 38:
        return g_combatProxy >= 2 ? nullptr : "UNAVAILABLE - needs CombatProxy=2";
    case 55:
    case 56:
        return g_srMode >= 2 ? nullptr : "UNAVAILABLE - needs Dlc2SpeedRun=2";
    case 57:
        return g_dlc2HintProxy ? nullptr : "UNAVAILABLE - needs Dlc2HintProxy=1";
    default:
        return nullptr;
    }
}
static const DWORD kRvaOp66Handler = 0x57deb8 - 0x400000;
static const unsigned char kOp66HandlerHead[11] = {
    0x8b, 0x45, 0x0c, 0x8b, 0x08, 0x83, 0xc0, 0x04, 0x89, 0x45, 0x0c
};
extern "C" void* g_op66Trampoline = nullptr;
static volatile LONG g_op66HookInstalled = 0;

// kSrStartRef: dlc2_goo_room id 26312 func0 (also dlc2_hall_ceremony_goo sec#821)
static const DWORD kSrStartRefWords[24] = { 0x00000000, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x64000025, 0x00000001, 0x00000002, 0x00000003, 0x09000001, 0x0f000004, 0x65000000, 0xbeebbeeb, 0x06000001, 0x64000004, 0x00000004, 0x0f000004, 0x65000000, 0xbeebbeeb, 0x00000005, 0x0f000004, 0x65000000, 0xbeebbeeb, 0x00000006 };
static const BYTE kSrStartRefMask[24] = { 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1 };
// kSrStartRop: dlc2_hall_machine_ceremony id 26334 func0
static const DWORD kSrStartRopWords[34] = { 0x00000000, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x64000031, 0x00000001, 0x00000002, 0x09000001, 0x09000002, 0x0f000004, 0x65000000, 0xbeebbeeb, 0x06000001, 0x04000001, 0x46000000, 0x64000025, 0x00000003, 0x00000004, 0x00000005, 0x09000004, 0x0f000008, 0x65000000, 0xbeebbeeb, 0x06000004, 0x64000004, 0x00000006, 0x0f000008, 0x65000000, 0xbeebbeeb, 0x00000007, 0x0f000008, 0x65000000, 0xbeebbeeb };
static const BYTE kSrStartRopMask[34] = { 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0 };
// kSrFinRef: dlc2_goo_room id 25086 func0
static const DWORD kSrFinRefWords[24] = { 0x00000000, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x6400004c, 0x00000001, 0x00000002, 0x09000008, 0x09000004, 0x0f000028, 0x65000000, 0xbeebbeeb, 0x0a000004, 0x7e000000, 0x000066c8, 0x14000004, 0x65000000, 0xbeebbeeb, 0x06000008, 0x6400003c, 0x00000003, 0x00000004, 0x09000010 };
static const BYTE kSrFinRefMask[24] = { 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1 };
// kSrFinRefAlt: dlc2_goo_room sec#41 + dlc2_hall_ceremony_goo sec#718 id 24994 func4 (markup gate stays)
static const DWORD kSrFinRefAltWords[29] = { 0x00000036, 0x0900000c, 0x0f000048, 0x09000000, 0x65000000, 0xbeebbeeb, 0x0600000c, 0x64000054, 0x00000037, 0x00000038, 0x0900000d, 0x66000000, 0xbeebbeeb, 0x0600000d, 0x6400004c, 0x00000039, 0x0000003a, 0x09000014, 0x09000010, 0x0f000050, 0x65000000, 0xbeebbeeb, 0x0a000010, 0x7e000000, 0x000066c8, 0x14000004, 0x65000000, 0xbeebbeeb, 0x06000014 };
static const BYTE kSrFinRefAltMask[29] = { 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1 };
// kSrFinRop: dlc2_hall_machine_ceremony id 26335 func0
static const DWORD kSrFinRopWords[24] = { 0x00000000, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x6400004c, 0x00000001, 0x00000002, 0x09000008, 0x09000004, 0x0f000004, 0x65000000, 0xbeebbeeb, 0x0a000004, 0x7e000000, 0x000066de, 0x14000008, 0x65000000, 0xbeebbeeb, 0x06000008, 0x6400003c, 0x00000003, 0x00000004, 0x09000010 };
static const BYTE kSrFinRopMask[24] = { 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1 };

struct SrSigInfo {
    const DWORD* words;
    const BYTE* mask;
    int len;
    DWORD guardOff;
    DWORD guardOld;
    DWORD successPrintOff; // finish: op66 operand to corebase funcs[3] after threshold pass
    DWORD checkOff;        // finish: op65 operand to clock funcs[7] (threshold check)
    DWORD startPrintOff;   // start: op66 operand to corebase funcs[3] ("... Start")
    int achId;             // 55/56 for finish, 0 for start
    int kindBit;           // 0 start_ref, 1 start_rop, 2 fin_ref, 3 fin_ref_alt, 4 fin_rop
    const char* name;
    int isFinish;
};

static const SrSigInfo kSrSigs[5] = {
    { kSrStartRefWords, kSrStartRefMask, 24, 0x14, 0x64000025, 0, 0, 0x78, 0, 0, "Refinery start (26312)", 0 },
    { kSrStartRopWords, kSrStartRopMask, 34, 0x14, 0x64000031, 0, 0, 0xa4, 0, 1, "Right of Passage start (26334)", 0 },
    { kSrFinRefWords, kSrFinRefMask, 24, 0x14, 0x6400004c, 0xc8, 0x84, 0, 55, 2, "Refinery finish (25086)", 1 },
    { kSrFinRefAltWords, kSrFinRefAltMask, 29, 0x38, 0x6400004c, 0xec, 0xa8, 0, 55, 3, "Refinery finish alt (24994 f4)", 1 },
    { kSrFinRopWords, kSrFinRopMask, 24, 0x14, 0x6400004c, 0xc8, 0x84, 0, 56, 4, "Right of Passage finish (26335)", 1 }
};

#define SR_MAX_COPIES 32
static DWORD g_srFinishPrint[SR_MAX_COPIES] = {0};
static DWORD g_srFinishCheck[SR_MAX_COPIES] = {0};
static BYTE g_srFinishAch[SR_MAX_COPIES] = {0};
static volatile LONG g_srFinishCount = 0;
static DWORD g_srStartPrint[SR_MAX_COPIES] = {0};
static BYTE g_srStartKind[SR_MAX_COPIES] = {0};
static volatile LONG g_srStartCount = 0;
static DWORD g_srFoundMask = 0;
static char g_srScanLevel[64] = {0};
static DWORD g_srScanObj = 0;
static DWORD g_srLastScanTick = 0;
static bool g_srLoggedMissing = false;

static bool PatchDword(void* p, DWORD value) {
    DWORD oldProt = 0;
    if (!VirtualProtect(p, 4, PAGE_EXECUTE_READWRITE, &oldProt)) return false;
    *(volatile DWORD*)p = value;
    FlushInstructionCache(GetCurrentProcess(), p, 4);
    DWORD dummy = 0;
    VirtualProtect(p, 4, oldProt, &dummy);
    return true;
}

static void OnSwanOp66(DWORD operandAddr);
static void CompleteSwanSpot(int spot, const char* why);

static const DWORD kRvaOp0cHandler = 0x57cf68 - 0x400000;
static const unsigned char kOp0cHandlerHead[15] = {
    0x83, 0x06, 0x01, 0x8b, 0x54, 0x24, 0x18, 0x8b, 0x06, 0x81, 0xe3, 0xff, 0xff, 0xff, 0x00
};
extern "C" void* g_op0cTrampoline = nullptr;
static volatile LONG g_op0cHookInstalled = 0;
static volatile LONG g_swCallbackUntil = 0;
static volatile LONG g_swCallbackArg = -1;
static volatile LONG g_swCallbackSpot = -1;

extern "C" void OnOp0cCall(DWORD insnWord, DWORD base) {
    if (g_swMode <= 0) return;
    DWORD now = GetTickCount();
    LONG until = InterlockedCompareExchange(&g_swCallbackUntil, 0, 0);
    if ((LONG)(now - (DWORD)until) > 0) return;
    DWORD arg = insnWord & 0xffffff;
    LONG ea0 = InterlockedCompareExchange(&g_swCallbackArg, 0, 0);
    if (ea0 < 0 || arg != (DWORD)ea0) return;
    DWORD src = base + arg;
    unsigned char v = 0;
    if (!SafeRead((const void*)(uintptr_t)src, &v, 1)) return;
    // v0.8.20: the script's own diving member is the only trusted proof of a
    // swan dive.  A nonzero value means the original diving guard (left intact)
    // will pass; mark the armed spot verified even if the stickybool was already
    // set and the script later skips its setter/script5 branch.
    if (v != 0) {
        LONG sp = InterlockedCompareExchange(&g_swCallbackSpot, 0, 0);
        if (sp >= 0 && sp <= 2)
            CompleteSwanSpot((int)sp, "script diving check passed (op0c member nonzero)");
    }
    static DWORD lastSrc = 0; static BYTE lastVal = 0; static DWORD lastTick = 0;
    if (src == lastSrc && v == lastVal && (DWORD)(now - lastTick) < 500) return;
    lastSrc = src; lastVal = v; lastTick = now;
    LONG ea = InterlockedCompareExchange(&g_swCallbackArg, 0, 0);
    Log("swan diver diag: op0c arg=%#lx base=%p byte=%u%s", (unsigned long)arg, (void*)(uintptr_t)base, (unsigned)v,
        (ea >= 0 && arg == (DWORD)ea) ? " (diving check)" : "");
}

__declspec(naked) void HookOp0cHandler() {
    __asm {
        pushfd
        pushad
        mov edx, dword ptr [esp + 0x10]  // original ebx: instruction word
        mov eax, dword ptr [esp + 0x3c]  // original [esp + 0x18]: op0c base pointer
        push eax
        push edx
        call OnOp0cCall
        add esp, 8
        popad
        popfd
        jmp dword ptr [g_op0cTrampoline]
    }
}

static bool InstallOp0cHook() {
    HMODULE exe = GetModuleHandleA(nullptr);
    if (!exe) return false;
    if (!BytesAt(kRvaOp0cHandler, kOp0cHandlerHead, sizeof(kOp0cHandlerHead))) {
        Log("op0c hook: VM handler prologue mismatch at %#lx", (unsigned long)((DWORD)(uintptr_t)exe + kRvaOp0cHandler));
        return false;
    }
    unsigned char* mem = (unsigned char*)VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!mem) { Log("op0c hook: VirtualAlloc failed"); return false; }
    unsigned char* tramp = mem;
    memcpy(tramp, kOp0cHandlerHead, sizeof(kOp0cHandlerHead));
    DWORD back = (DWORD)(uintptr_t)exe + kRvaOp0cHandler + (DWORD)sizeof(kOp0cHandlerHead);
    tramp[sizeof(kOp0cHandlerHead)] = 0xE9;
    *(int32_t*)(tramp + sizeof(kOp0cHandlerHead) + 1) =
        (int32_t)(back - ((DWORD)(uintptr_t)tramp + sizeof(kOp0cHandlerHead) + 5));
    g_op0cTrampoline = tramp;
    DWORD target = (DWORD)(uintptr_t)exe + kRvaOp0cHandler;
    DWORD old = 0;
    if (!VirtualProtect((void*)target, sizeof(kOp0cHandlerHead), PAGE_EXECUTE_READWRITE, &old)) {
        Log("op0c hook: VirtualProtect failed (%lu)", (unsigned long)GetLastError());
        return false;
    }
    unsigned char patch[sizeof(kOp0cHandlerHead)];
    memset(patch, 0x90, sizeof(patch));
    patch[0] = 0xE9;
    *(int32_t*)(patch + 1) = (int32_t)((DWORD)(uintptr_t)&HookOp0cHandler - (target + 5));
    memcpy((void*)target, patch, sizeof(patch));
    VirtualProtect((void*)target, sizeof(kOp0cHandlerHead), old, &old);
    InterlockedExchange(&g_op0cHookInstalled, 1);
    Log("hooked VM op0c handler at %#lx -> %p tramp=%p", (unsigned long)target, (void*)&HookOp0cHandler, tramp);
    return true;
}

extern "C" void OnOp66Call(DWORD operandAddr) {
    OnSwanOp66(operandAddr);
    if (g_srMode <= 0) return;
    LONG n = InterlockedCompareExchange(&g_srFinishCount, 0, 0);
    if (n > SR_MAX_COPIES) n = SR_MAX_COPIES;
    for (LONG i = 0; i < n; ++i) {
        if (g_srFinishPrint[i] == operandAddr) {
            int ach = g_srFinishAch[i];
            const char* nm = (ach == 55) ? "Refinery Speed Run" : "Right of Passage";
            if (g_srMode >= 2) {
                MarkAchievement(ach, (ach == 55) ? "state-dlc2-refinery" : "state-dlc2-rop",
                    (ach == 55)
                        ? "Refinery speed run under 40 s: finish print call reached with original clock (in-memory f16 un-gate)"
                        : "Right of Passage under 60 s: finish print call reached with original clock (in-memory f16 un-gate)",
                    false);
            } else {
                Log("dlc2 speedrun: DRY-RUN %s completed under limit (print operand %p reached; mode=1 no award)", nm, (void*)(uintptr_t)operandAddr);
            }
            return;
        }
    }
    n = InterlockedCompareExchange(&g_srStartCount, 0, 0);
    if (n > SR_MAX_COPIES) n = SR_MAX_COPIES;
    for (LONG i = 0; i < n; ++i) {
        if (g_srStartPrint[i] == operandAddr) {
            Log("dlc2 speedrun: %s start script body ran (clock started; print operand %p)",
                g_srStartKind[i] == 0 ? "Refinery" : "Right of Passage", (void*)(uintptr_t)operandAddr);
            return;
        }
    }
}

__declspec(naked) void HookOp66Handler() {
    __asm {
        pushfd
        pushad
        mov eax, dword ptr [ebp + 0xc]   // pointer to current op66 operand word
        push eax
        call OnOp66Call
        add esp, 4
        popad
        popfd
        jmp dword ptr [g_op66Trampoline]
    }
}

static bool InstallOp66Hook() {
    HMODULE exe = GetModuleHandleA(nullptr);
    if (!exe) return false;
    if (!BytesAt(kRvaOp66Handler, kOp66HandlerHead, sizeof(kOp66HandlerHead))) {
        Log("op66 hook: VM handler prologue mismatch at %#lx", (unsigned long)((DWORD)(uintptr_t)exe + kRvaOp66Handler));
        return false;
    }
    unsigned char* mem = (unsigned char*)VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!mem) { Log("op66 hook: VirtualAlloc failed"); return false; }
    unsigned char* tramp = mem;
    memcpy(tramp, kOp66HandlerHead, sizeof(kOp66HandlerHead));
    DWORD back = (DWORD)(uintptr_t)exe + kRvaOp66Handler + (DWORD)sizeof(kOp66HandlerHead);
    tramp[sizeof(kOp66HandlerHead)] = 0xE9;
    *(int32_t*)(tramp + sizeof(kOp66HandlerHead) + 1) =
        (int32_t)(back - ((DWORD)(uintptr_t)tramp + sizeof(kOp66HandlerHead) + 5));
    g_op66Trampoline = tramp;
    DWORD target = (DWORD)(uintptr_t)exe + kRvaOp66Handler;
    DWORD old = 0;
    if (!VirtualProtect((void*)target, sizeof(kOp66HandlerHead), PAGE_EXECUTE_READWRITE, &old)) {
        Log("op66 hook: VirtualProtect failed (%lu)", (unsigned long)GetLastError());
        return false;
    }
    unsigned char patch[sizeof(kOp66HandlerHead)];
    memset(patch, 0x90, sizeof(patch));
    patch[0] = 0xE9;
    *(int32_t*)(patch + 1) = (int32_t)((DWORD)(uintptr_t)&HookOp66Handler - (target + 5));
    memcpy((void*)target, patch, sizeof(patch));
    VirtualProtect((void*)target, sizeof(kOp66HandlerHead), old, &old);
    InterlockedExchange(&g_op66HookInstalled, 1);
    Log("hooked VM op66 handler at %#lx -> %p tramp=%p", (unsigned long)target, (void*)&HookOp66Handler, tramp);
    return true;
}

static void OnSpeedRunOp65(DWORD operandAddr) {
    if (g_srMode <= 0) return;
    LONG n = InterlockedCompareExchange(&g_srFinishCount, 0, 0);
    if (n > SR_MAX_COPIES) n = SR_MAX_COPIES;
    for (LONG i = 0; i < n; ++i) {
        if (g_srFinishCheck[i] == operandAddr) {
            Log("dlc2 speedrun: %s finish timer check reached (clock[7], mode=%d)",
                g_srFinishAch[i] == 55 ? "Refinery" : "Right of Passage", g_srMode);
            return;
        }
    }
}

static void AddSrFinish(DWORD printAddr, DWORD checkAddr, int ach) {
    LONG n = InterlockedCompareExchange(&g_srFinishCount, 0, 0);
    if (n > SR_MAX_COPIES) n = SR_MAX_COPIES;
    for (LONG i = 0; i < n; ++i) if (g_srFinishPrint[i] == printAddr) return;
    if (n >= SR_MAX_COPIES) return;
    g_srFinishPrint[n] = printAddr;
    g_srFinishCheck[n] = checkAddr;
    g_srFinishAch[n] = (BYTE)ach;
    InterlockedExchange(&g_srFinishCount, n + 1);
}

static void AddSrStart(DWORD printAddr, int kind) {
    LONG n = InterlockedCompareExchange(&g_srStartCount, 0, 0);
    if (n > SR_MAX_COPIES) n = SR_MAX_COPIES;
    for (LONG i = 0; i < n; ++i) if (g_srStartPrint[i] == printAddr) return;
    if (n >= SR_MAX_COPIES) return;
    g_srStartPrint[n] = printAddr;
    g_srStartKind[n] = (BYTE)kind;
    InterlockedExchange(&g_srStartCount, n + 1);
}

static DWORD SpeedRunExpectedMask(const char* levelName) {
    if (!levelName || !levelName[0]) return 0;
    if (ContainsNoCase(levelName, "dlc2_hall_ceremony_goo")) return 0x1u | 0x8u;        // start_ref + fin_ref_alt
    if (ContainsNoCase(levelName, "dlc2_goo_room")) return 0x1u | 0x4u | 0x8u;          // start_ref + fin_ref + fin_ref_alt
    if (ContainsNoCase(levelName, "dlc2_hall_machine_ceremony")) return 0x2u | 0x10u;  // start_rop + fin_rop
    return 0;
}

static void UpdateSpeedRunTargets(DWORD obj, const char* levelName) {
    if (g_srMode <= 0 || !levelName || !levelName[0]) return;
    RunScriptScanCycle(SCRIPT_FAM_SR, obj, levelName, 0, false);
}

// ==================== BASE SPEED DEMONS 23/24/25/27 (IN-MEMORY F16 UN-GATING) ====================
// PC base scripts (bigfile.000): Xibalba finish 15545 (entry#6282) + starts 13911/13910;
// Valgrind finish 17444 f1 (entry#3215) + start 17510; Valhalla Maze finish 17178
// (entry#6164) + start 17210.  Each opens/has corebase.f16 -> op06 -> op64 guard; we
// patch only the in-memory op64 arg to 0.  The finish scripts then run their original
// clock[7] threshold check, set GameGlobals stickybool 0x64/0x80/0x9c and call the
// native achievement funcs[9]/[10]/[11] (kept on PC), which reach OnAchievementCall.
// Master 27 is awarded by this ASI when 23+24+25 are all earned (mode 2).
static const DWORD kSdStartXibAWords[24] = { 0x00000000, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x64000025, 0x00000001, 0x00000002, 0x00000003, 0x09000001, 0x0f000044, 0x65000000, 0xbeebbeeb, 0x06000001, 0x64000004, 0x00000004, 0x0f000044, 0x65000000, 0xbeebbeeb, 0x00000005, 0x0f000044, 0x65000000, 0xbeebbeeb, 0x00000006 };
static const BYTE kSdStartXibAMask[24] = { 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1 };
static const DWORD kSdStartXibBWords[32] = { 0x00000000, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x64000041, 0x00000001, 0x00000002, 0x00000003, 0x09000008, 0x09000004, 0x0f000044, 0x65000000, 0xbeebbeeb, 0x0a000004, 0x7e000000, 0x00003657, 0x14000044, 0x65000000, 0xbeebbeeb, 0x06000008, 0x6400000b, 0x00000004, 0x0900000c, 0x0f000044, 0x65000000, 0xbeebbeeb, 0x0a00000c, 0x7e000000, 0x00003657, 0x14000044, 0x65000000 };
static const BYTE kSdStartXibBMask[32] = { 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1 };
static const DWORD kSdFinXibWords[28] = { 0x00000000, 0x05000000, 0xbeebbeeb, 0x04000001, 0x66000000, 0xbeebbeeb, 0x00000001, 0x00000002, 0x09000000, 0x0f000004, 0x65000000, 0xbeebbeeb, 0x0a000000, 0x7e000000, 0x00003cab, 0x6a000000, 0xbeebbeeb, 0x00000003, 0x09000004, 0x66000000, 0xbeebbeeb, 0x06000004, 0x64000064, 0x00000004, 0x00000005, 0x0900000c, 0x09000008, 0x0f000010 };
static const BYTE kSdFinXibMask[28] = { 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 0, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1 };
static const DWORD kSdStartValgWords[30] = { 0x00000000, 0x09000000, 0x0f000024, 0x65000000, 0xbeebbeeb, 0x0a000000, 0x7e000000, 0x000043c2, 0x6a000000, 0xbeebbeeb, 0x00000001, 0x00000002, 0x09000004, 0x66000000, 0xbeebbeeb, 0x06000004, 0x64000013, 0x00000003, 0x00000004, 0x00000005, 0x09000005, 0x0f000034, 0x65000000, 0xbeebbeeb, 0x06000005, 0x64000004, 0x00000006, 0x0f000034, 0x65000000, 0xbeebbeeb };
static const BYTE kSdStartValgMask[30] = { 1, 1, 1, 1, 0, 1, 1, 0, 1, 0, 1, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0 };
static const DWORD kSdFinValgWords[30] = { 0x00000003, 0x03000002, 0x5c000000, 0x80000000, 0x00000004, 0x03000000, 0x09000000, 0x10000010, 0x14000010, 0x65000000, 0xbeebbeeb, 0x08000000, 0x43000000, 0x6400006b, 0x00000005, 0x00000006, 0x09000004, 0x66000000, 0xbeebbeeb, 0x06000004, 0x64000063, 0x00000007, 0x00000008, 0x0900000c, 0x09000008, 0x0f000008, 0x65000000, 0xbeebbeeb, 0x0a000008, 0x7e000000 };
static const BYTE kSdFinValgMask[30] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1 };
static const DWORD kSdStartValhWords[34] = { 0x00000000, 0x00000001, 0x00000002, 0x04000001, 0x09000000, 0x0f000004, 0x65000000, 0xbeebbeeb, 0x0a000000, 0x7e000000, 0x00000005, 0x1500000c, 0x14000800, 0x65000000, 0xbeebbeeb, 0x00000003, 0x09000004, 0x0f000004, 0x65000000, 0xbeebbeeb, 0x0a000004, 0x7e000000, 0x00000005, 0x1500000c, 0x6a000000, 0xbeebbeeb, 0x00000004, 0x00000005, 0x09000008, 0x66000000, 0xbeebbeeb, 0x06000008, 0x6400001d, 0x00000006 };
static const BYTE kSdStartValhMask[34] = { 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 0, 1, 0, 1 };
static const DWORD kSdFinValhWords[34] = { 0x00000000, 0x09000000, 0x0f000004, 0x65000000, 0xbeebbeeb, 0x0a000000, 0x7e000000, 0x00004314, 0x6a000000, 0xbeebbeeb, 0x00000001, 0x09000004, 0x0f000004, 0x65000000, 0xbeebbeeb, 0x0a000004, 0x7e000000, 0x00004314, 0x6a000000, 0xbeebbeeb, 0x00000002, 0x09000008, 0x66000000, 0xbeebbeeb, 0x06000008, 0x64000064, 0x00000003, 0x00000004, 0x09000010, 0x0900000c, 0x0f000008, 0x65000000, 0xbeebbeeb, 0x0a00000c };
static const BYTE kSdFinValhMask[34] = { 1, 1, 1, 1, 0, 1, 1, 0, 1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 1, 0, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1 };

struct SdSigInfo {
    const DWORD* words;
    const BYTE* mask;
    int len;
    DWORD guardOff;
    DWORD guardOld;
    DWORD probeOff;   // finish: op65 clock[7] check operand; start: op65 clock[0] start operand
    int achId;        // 23/24/25 for finish, 0 for start
    int kindBit;      // 0 XibStartA, 1 XibStartB, 2 XibFin, 3 ValgStart, 4 ValgFin, 5 ValhStart, 6 ValhFin
    const char* name;
    const char* shortName;
    int isFinish;
};

static const SdSigInfo kSdSigs[7] = {
    { kSdStartXibAWords, kSdStartXibAMask, 24, 0x14, 0x64000025, 0x58, 0, 0, "Xibalba start A (13911)", "Xibalba", 0 },
    { kSdStartXibBWords, kSdStartXibBMask, 32, 0x14, 0x64000041, 0xac, 0, 1, "Xibalba start B (13910)", "Xibalba", 0 },
    { kSdFinXibWords, kSdFinXibMask, 28, 0x58, 0x64000064, 0x8c, 23, 2, "Xibalba finish (15545)", "Xibalba", 1 },
    { kSdStartValgWords, kSdStartValgMask, 30, 0x40, 0x64000013, 0x84, 0, 3, "Valgrind start (17510)", "Valgrind", 0 },
    { kSdFinValgWords, kSdFinValgMask, 30, 0x50, 0x64000063, 0xc0, 24, 4, "Valgrind finish (17444)", "Valgrind", 1 },
    { kSdStartValhWords, kSdStartValhMask, 34, 0x80, 0x6400001d, 0xc4, 0, 5, "Valhalla Maze start (17210)", "Valhalla Maze", 0 },
    { kSdFinValhWords, kSdFinValhMask, 34, 0x64, 0x64000064, 0x98, 25, 6, "Valhalla Maze finish (17178)", "Valhalla Maze", 1 }
};

#define SD_MAX_COPIES 32
static DWORD g_sdFinishCheck[SD_MAX_COPIES] = {0};
static BYTE g_sdFinishAch[SD_MAX_COPIES] = {0};
static volatile LONG g_sdFinishCount = 0;
static DWORD g_sdStartClock[SD_MAX_COPIES] = {0};
static BYTE g_sdStartKind[SD_MAX_COPIES] = {0};
static volatile LONG g_sdStartCount = 0;
static DWORD g_sdFoundMask = 0;
static char g_sdScanLevel[64] = {0};
static DWORD g_sdScanObj = 0;
static DWORD g_sdLastScanTick = 0;
static int g_sdScanAttempts = 0;
static bool g_sdLoggedMissing = false;

static const char* SdStartName(int kind) {
    return kind == 0 ? "Xibalba" : (kind == 1 ? "Valgrind" : "Valhalla Maze");
}
static const char* SdAchName(int ach) {
    return ach == 23 ? "Xibalba" : (ach == 24 ? "Valgrind" : "Valhalla Maze");
}

static void OnSpeedDemonOp65(DWORD operandAddr) {
    if (g_sdMode <= 0) return;
    LONG n = InterlockedCompareExchange(&g_sdFinishCount, 0, 0);
    if (n > SD_MAX_COPIES) n = SD_MAX_COPIES;
    for (LONG i = 0; i < n; ++i) {
        if (g_sdFinishCheck[i] == operandAddr) {
            Log("base speedrun: %s finish timer check reached (clock[7], mode=%d)",
                SdAchName(g_sdFinishAch[i]), g_sdMode);
            return;
        }
    }
    n = InterlockedCompareExchange(&g_sdStartCount, 0, 0);
    if (n > SD_MAX_COPIES) n = SD_MAX_COPIES;
    for (LONG i = 0; i < n; ++i) {
        if (g_sdStartClock[i] == operandAddr) {
            Log("base speedrun: %s start script body ran (clock started)", SdStartName(g_sdStartKind[i]));
            return;
        }
    }
}

static void AddSdFinish(DWORD checkAddr, int ach) {
    LONG n = InterlockedCompareExchange(&g_sdFinishCount, 0, 0);
    if (n > SD_MAX_COPIES) n = SD_MAX_COPIES;
    for (LONG i = 0; i < n; ++i) if (g_sdFinishCheck[i] == checkAddr) return;
    if (n >= SD_MAX_COPIES) return;
    g_sdFinishCheck[n] = checkAddr;
    g_sdFinishAch[n] = (BYTE)ach;
    InterlockedExchange(&g_sdFinishCount, n + 1);
}

static void AddSdStart(DWORD clockAddr, int kind) {
    LONG n = InterlockedCompareExchange(&g_sdStartCount, 0, 0);
    if (n > SD_MAX_COPIES) n = SD_MAX_COPIES;
    for (LONG i = 0; i < n; ++i) if (g_sdStartClock[i] == clockAddr) return;
    if (n >= SD_MAX_COPIES) return;
    g_sdStartClock[n] = clockAddr;
    g_sdStartKind[n] = (BYTE)kind;
    InterlockedExchange(&g_sdStartCount, n + 1);
}

static DWORD SdExpectedMask(const char* levelName) {
    if (!levelName || !levelName[0]) return 0;
    if (ContainsNoCase(levelName, "ballcourt")) return 0x7u;   // l4_ballcourt: Xibalba start A/B + finish
    if (ContainsNoCase(levelName, "valgrind")) return 0x18u;   // l5_valgrind*: Valgrind start + finish
    if (ContainsNoCase(levelName, "valaskjalf")) return 0x60u; // l5_valaskjalf*: Valhalla Maze start + finish
    return 0;
}

static void UpdateSpeedDemonTargets(DWORD obj, const char* levelName) {
    if (g_sdMode <= 0 || !levelName || !levelName[0]) return;
    RunScriptScanCycle(SCRIPT_FAM_SD, obj, levelName, 0, false);
}

// ==================== SWAN DIVER 14/17/18 (IN-MEMORY F16 UN-GATING) ====================
// PC bigfile.000 triggerplane_swandive scripts:
//   entry#3301 l1_kraken_room  id 4716  func0 (sets stickybool 0xd4, Kraken)
//   entry#4759 l1_ship_exterior id 7745 func0 (sets 0xb8, Ship left) and id 7746 func0 (0xb8, Ship right)
//   entry#5351 l2_cliff*        id 11224 func0 (sets 0xf0, Cliff)
// All have the same shape: debug prints, stickybool reads, then f16 -> op06 -> op64
// guard at code+0x1a0 (old arg 0x90 or 0x40), then op0c (engine "diving" flag) ->
// op64 skip if not diving, then op14 id -> stickybool funcs[0] set, then op6a
// script5 proto[2] (awards native funcs[13]/[14]/[15] by stickybool count).
// Only the f16 guard op64 arg is patched in memory; the diving check remains live.
static const DWORD kSwKrakenStartWords[36] = { 0x00000000, 0x05000000, 0xbeebbeeb, 0x04000001, 0x5f000000, 0x04000001, 0x66000000, 0xbeebbeeb, 0x00000001, 0x05000000, 0xbeebbeeb, 0x04000000, 0x66000000, 0xbeebbeeb, 0x00000002, 0x0c000018, 0x04000001, 0x66000000, 0xbeebbeeb, 0x00000003, 0x05000000, 0xbeebbeeb, 0x04000000, 0x66000000, 0xbeebbeeb, 0x00000004, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x04000001, 0x66000000, 0xbeebbeeb, 0x00000005, 0x05000000, 0xbeebbeeb };
static const BYTE kSwKrakenStartMask[36] = { 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 0 };
static const DWORD kSwKrakenWords[36] = { 0x00000000, 0x05000000, 0xbeebbeeb, 0x04000001, 0x5f000000, 0x04000001, 0x66000000, 0xbeebbeeb, 0x00000001, 0x05000000, 0xbeebbeeb, 0x04000000, 0x66000000, 0xbeebbeeb, 0x00000002, 0x0c00001c, 0x04000001, 0x66000000, 0xbeebbeeb, 0x00000003, 0x05000000, 0xbeebbeeb, 0x04000000, 0x66000000, 0xbeebbeeb, 0x00000004, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x04000001, 0x66000000, 0xbeebbeeb, 0x00000005, 0x05000000, 0xbeebbeeb };
static const BYTE kSwKrakenMask[36] = { 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 0 };
static const DWORD kSwShipLWords[36] = { 0x00000000, 0x05000000, 0xbeebbeeb, 0x04000001, 0x5f000000, 0x04000001, 0x66000000, 0xbeebbeeb, 0x00000001, 0x05000000, 0xbeebbeeb, 0x04000000, 0x66000000, 0xbeebbeeb, 0x00000002, 0x0c000024, 0x04000001, 0x66000000, 0xbeebbeeb, 0x00000003, 0x05000000, 0xbeebbeeb, 0x04000000, 0x66000000, 0xbeebbeeb, 0x00000004, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x04000001, 0x66000000, 0xbeebbeeb, 0x00000005, 0x05000000, 0xbeebbeeb };
static const BYTE kSwShipLMask[36] = { 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 0 };
static const DWORD kSwShipRWords[36] = { 0x00000000, 0x05000000, 0xbeebbeeb, 0x04000001, 0x5f000000, 0x04000001, 0x66000000, 0xbeebbeeb, 0x00000001, 0x05000000, 0xbeebbeeb, 0x04000000, 0x66000000, 0xbeebbeeb, 0x00000002, 0x0c000018, 0x04000001, 0x66000000, 0xbeebbeeb, 0x00000003, 0x05000000, 0xbeebbeeb, 0x04000000, 0x66000000, 0xbeebbeeb, 0x00000004, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x04000001, 0x66000000, 0xbeebbeeb, 0x00000005, 0x05000000, 0xbeebbeeb };
static const BYTE kSwShipRMask[36] = { 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 0 };

static int g_swDoneMask = 0; // bit0 Kraken, bit1 Ship, bit2 Cliff; persisted in <state>.swan
static char g_swMaskPath[MAX_PATH] = {0};

static void BuildSwanMaskPath() {
    strcpy_s(g_swMaskPath, sizeof(g_swMaskPath), g_statePath);
    if (!g_swMaskPath[0]) return;
    char* dot = strrchr(g_swMaskPath, '.');
    if (dot) {
        size_t rem = sizeof(g_swMaskPath) - (size_t)(dot - g_swMaskPath);
        strcpy_s(dot, rem, ".swan");
    } else {
        strcat_s(g_swMaskPath, sizeof(g_swMaskPath), ".swan");
    }
}

static void LoadSwanMask() {
    BuildSwanMaskPath();
    g_swDoneMask = 0;
    if (!g_swMaskPath[0]) return;
    FILE* f = nullptr;
    if (fopen_s(&f, g_swMaskPath, "r") == 0 && f) {
        char line[64] = {0};
        int v = 0;
        bool ok = false;
        if (fgets(line, sizeof(line), f) && sscanf_s(line, "swan2 %d", &v) == 1) {
            g_swDoneMask = v & 7;
            ok = true;
        }
        fclose(f);
        if (ok) {
            Log("swan diver: loaded verified spot mask %#x from %s", g_swDoneMask, g_swMaskPath);
        } else {
            // 0.8.9-0.8.19 wrote a bare trusted spot mask at callback entry, which
            // included non-dive triggerplane crossings.  Do not trust that mask;
            // start verified spots from 0.
            Log("swan diver: ignoring legacy mask in %s (verified-only format; starting spot mask 0)", g_swMaskPath);
        }
        return;
    }
    Log("swan diver: no verified mask file yet (%s); starting spot mask 0", g_swMaskPath);
}

static void SaveSwanMask() {
    BuildSwanMaskPath();
    if (!g_swMaskPath[0]) return;
    FILE* f = nullptr;
    if (fopen_s(&f, g_swMaskPath, "w") == 0 && f) {
        fprintf(f, "swan2 %d\n", g_swDoneMask);
        fclose(f);
    }
}

struct SwSigInfo {
    const DWORD* words;
    const BYTE* mask;
    int len;
    DWORD guardOff;
    DWORD guardOld;
    DWORD setOff;    // op65 stickybool funcs[0] operand (code+0x224)
    int kindBit;     // 0 Kraken, 1 Ship left, 2 Ship right / Cliff (shared signature)
    const char* name;
};

static const SwSigInfo kSwSigs[3] = {
    { kSwKrakenWords, kSwKrakenMask, 36, 0x1a0, 0x64000090, 0x224, 0, "Kraken swan trigger (4716)" },
    { kSwShipLWords, kSwShipLMask, 36, 0x1a0, 0x64000040, 0x224, 1, "Ship left swan trigger (7745)" },
    { kSwShipRWords, kSwShipRMask, 36, 0x1a0, 0x64000040, 0x224, 2, "Ship right / Cliff swan trigger (7746/11224)" }
};

// v0.8.22: Kraken's start triggerplane (4715, triggerplane_swandive_start).
// It broadcasts "dive from top" to the success check (4716) only when its own
// op64 corebase.f16 guard passes; on PC that guard is false, so the success
// check's dive_from_top member stays 0 even for genuine swan dives.  Patch
// only this f16 guard (code+0x1b0, 0x64000014); the diving-check guard at
// code+0x194 (0x6400001c) remains live so the message is sent only while
// Lara is actually diving.
static const SwSigInfo kSwKrakenStartSig = {
    kSwKrakenStartWords, kSwKrakenStartMask, 36, 0x1b0, 0x64000014, 0, 0, "Kraken swan start trigger (4715)"
};
static const DWORD kSwKrakenStartFoundBit = 0x10u;

#define SW_MAX_COPIES 32
static DWORD g_swSetOps[SW_MAX_COPIES] = {0};
static BYTE g_swSetKind[SW_MAX_COPIES] = {0};
static BYTE g_swSetSpot[SW_MAX_COPIES] = {0};
static volatile LONG g_swSetCount = 0;
static DWORD g_swEntryOps[SW_MAX_COPIES] = {0};
static BYTE g_swEntryKind[SW_MAX_COPIES] = {0};
static BYTE g_swEntrySpot[SW_MAX_COPIES] = {0};
static volatile LONG g_swEntryCount = 0;

static const char* SwKindName(int kind);

static void CompleteSwanSpot(int spot, const char* why) {
    if (spot < 0 || spot > 2) return;
    // Only called from verified paths (script diving member nonzero or the
    // stickybool setter reached with the original diving guard intact).
    int mask = g_swDoneMask;
    bool isNew = (mask & (1 << spot)) == 0;
    if (isNew) {
        mask |= (1 << spot);
        if (g_swMode >= 2) {
            g_swDoneMask = mask;
            SaveSwanMask();
        }
    }
    int cnt = ((mask & 1) ? 1 : 0) + ((mask & 2) ? 1 : 0) + ((mask & 4) ? 1 : 0);
    Log("swan diver: %s swan dive verified (%s; verifiedMask=%#x count=%d mode=%d)",
        SwKindName(spot), why, mask, cnt, g_swMode);
    if (g_swMode >= 2 && g_swProxy) {
        char d[512];
        sprintf_s(d, sizeof(d), "verified swan-dive spots mask=%d/7 (Kraken=1 Ship=2 Cliff=4); distinct spots=%d/3 (PC proxy: counted only when the trigger script's own diving check passed)",
            mask, cnt);
        if (cnt >= 1) MarkAchievement(14, "state-swan-verified-count", d, false);
        if (cnt >= 2) MarkAchievement(17, "state-swan-verified-count", d, false);
        if (cnt >= 3) MarkAchievement(18, "state-swan-verified-count", d, false);
    }
}
static DWORD g_swFoundMask = 0;
static char g_swScanLevel[64] = {0};
static DWORD g_swScanObj = 0;
static DWORD g_swLastScanTick = 0;
static int g_swScanAttempts = 0;
static bool g_swLoggedMissing = false;

static const char* SwKindName(int kind) {
    if (kind == 0) return "Kraken (0xd4)";
    if (kind == 1) return "Ship (0xb8)";
    if (kind == 2) return "Cliff (0xf0)";
    return "Ship right (0xb8)";
}

static void AddSwEntry(DWORD entryAddr, int kind, int spot) {
    LONG n = InterlockedCompareExchange(&g_swEntryCount, 0, 0);
    if (n > SW_MAX_COPIES) n = SW_MAX_COPIES;
    for (LONG i = 0; i < n; ++i) if (g_swEntryOps[i] == entryAddr) return;
    if (n >= SW_MAX_COPIES) return;
    g_swEntryOps[n] = entryAddr;
    g_swEntryKind[n] = (BYTE)kind;
    g_swEntrySpot[n] = (BYTE)spot;
    InterlockedExchange(&g_swEntryCount, n + 1);
}

static void OnSwanOp66(DWORD operandAddr) {
    if (g_swMode <= 0) return;
    LONG n = InterlockedCompareExchange(&g_swEntryCount, 0, 0);
    if (n > SW_MAX_COPIES) n = SW_MAX_COPIES;
    for (LONG i = 0; i < n; ++i) {
        if (g_swEntryOps[i] == operandAddr) {
            LONG divingArg = (g_swEntryKind[i] == 0) ? 0x1c : (g_swEntryKind[i] == 1 ? 0x24 : 0x18);
            InterlockedExchange(&g_swCallbackArg, divingArg);
            InterlockedExchange(&g_swCallbackSpot, (LONG)g_swEntrySpot[i]);
            InterlockedExchange(&g_swCallbackUntil, (LONG)(GetTickCount() + 2000));
            Log("swan diver: %s trigger callback entered (triggerplane crossed; mode=%d, op0c diving-check armed)",
                SwKindName(g_swEntryKind[i]), g_swMode);
            // v0.8.20: no award here.  Crossing the triggerplane is not a dive;
            // the script's own diving member / setter decides below.
            return;
        }
    }
}

static void OnSwanOp65(DWORD operandAddr) {
    if (g_swMode <= 0) return;
    LONG n = InterlockedCompareExchange(&g_swSetCount, 0, 0);
    if (n > SW_MAX_COPIES) n = SW_MAX_COPIES;
    for (LONG i = 0; i < n; ++i) {
        if (g_swSetOps[i] == operandAddr) {
            CompleteSwanSpot(g_swSetSpot[i], "stickybool setter reached (script diving check passed)");
            return;
        }
    }
}

static void AddSwSet(DWORD setAddr, int kind, int spot) {
    LONG n = InterlockedCompareExchange(&g_swSetCount, 0, 0);
    if (n > SW_MAX_COPIES) n = SW_MAX_COPIES;
    for (LONG i = 0; i < n; ++i) if (g_swSetOps[i] == setAddr) return;
    if (n >= SW_MAX_COPIES) return;
    g_swSetOps[n] = setAddr;
    g_swSetKind[n] = (BYTE)kind;
    g_swSetSpot[n] = (BYTE)spot;
    InterlockedExchange(&g_swSetCount, n + 1);
}

static DWORD SwExpectedMask(const char* levelName) {
    if (!levelName || !levelName[0]) return 0;
    if (ContainsNoCase(levelName, "kraken")) return 0x11u; // success check 4716 bit0 + start 4715 bit4
    if (ContainsNoCase(levelName, "ship_exterior")) return 0xAu; // ShipL bit1 + ShipR bit3
    if (ContainsNoCase(levelName, "cliff")) return 0x4u;        // Cliff bit2 only
    return 0;
}

static void UpdateSwanTargets(DWORD obj, const char* levelName) {
    if (g_swMode <= 0 || !levelName || !levelName[0]) return;
    RunScriptScanCycle(SCRIPT_FAM_SW, obj, levelName, 0, false);
}

// ==================== PROLOGUE / CHAPTER FINALE SCRIPTS 1/40-46 (v0.8.19) ====================
// On PC the Xbox chapter-finale award calls are guarded by op64 on
// corebase.f16, which is false on PC, so the award sites never execute and the
// poller fallback could only announce a chapter when progress+0x10 level name
// already changed (next level load).  Each finale script function is matched by
// a masked 32-bit word signature (wildcards: relocated operands and the op7e
// cast immediate); only the op64 f16 guard argument is patched to 0, after
// which the original script body runs and calls the real achievement(index)
// stub -> OnAchievementCall -> "native-call-chapter" at the exact in-game
// moment.  Guards are re-checked on every scan; already patched copies
// (0x64000000) are accepted without re-patching.  Script 18497 (Arctic Sea) is
// patched only at its outer f16 guard; the inner stickybool 0x12c (Master
// Survivalist, index 8) check is left untouched.
// kChPrologue: Prologue finale script 11568 (L3_main_* -> l1_seatop)
static const DWORD kChPrologueWords[14] = { 0x00000000, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x64000004, 0x00000001, 0x0f0002b4, 0x65000000, 0xbeebbeeb, 0x00000002, 0x00000003, 0x03000000, 0x05000000 };
static const BYTE kChPrologueMask[14] = { 1, 1, 1, 0, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1 };
// kChMed: Mediterranean finale script 6003 (-> l2_cliffclimb)
static const DWORD kChMedWords[14] = { 0x00000000, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x64000004, 0x00000001, 0x0f0002b8, 0x65000000, 0xbeebbeeb, 0x00000002, 0x00000003, 0x05000000, 0xbeebbeeb };
static const BYTE kChMedMask[14] = { 1, 1, 1, 0, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0 };
// kChThai: Coastal Thailand finale script 9515 f1 (-> l3_caverns_start)
static const DWORD kChThaiWords[26] = { 0x0000000a, 0x04000000, 0x66000000, 0xbeebbeeb, 0x0000000b, 0x04000001, 0x09000000, 0x0f0002a0, 0x65000000, 0xbeebbeeb, 0x0a000000, 0x7e000000, 0x0000252a, 0x69000000, 0xbeebbeeb, 0x0000000c, 0x09000004, 0x66000000, 0xbeebbeeb, 0x06000004, 0x64000004, 0x0000000d, 0x0f0002a4, 0x65000000, 0xbeebbeeb, 0x0000000e };
static const BYTE kChThaiMask[26] = { 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 0, 1, 1, 1, 0, 1, 0, 1, 1, 1, 0, 1 };
// kChCroft: Croft Manor finale script 11393 (-> L4_trailstart)
static const DWORD kChCroftWords[18] = { 0x00000000, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x64000004, 0x00000001, 0x0f0002a0, 0x65000000, 0xbeebbeeb, 0x00000002, 0x04000000, 0x10000020, 0x69000000, 0xbeebbeeb, 0x00000003, 0x00000004, 0x7b000000 };
static const BYTE kChCroftMask[18] = { 1, 1, 1, 0, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1 };
// kChMexico: Southern Mexico finale script 13923 f1 (-> L5_startsnow)
static const DWORD kChMexicoWords[20] = { 0x0000000a, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x64000004, 0x0000000b, 0x0f0002a4, 0x65000000, 0xbeebbeeb, 0x0000000c, 0x0000000d, 0x09000001, 0x04000000, 0x0f0002b4, 0x65000000, 0xbeebbeeb, 0x0000000e, 0x05000000, 0xbeebbeeb };
static const BYTE kChMexicoMask[20] = { 1, 1, 1, 0, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0 };
// kChJan: Jan Mayen finale script 16274 f1 (-> L6_ship_exterior)
static const DWORD kChJanWords[13] = { 0x00000002, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x64000004, 0x00000003, 0x0f0002a4, 0x65000000, 0xbeebbeeb, 0x00000004, 0x00000005, 0x00000006 };
static const BYTE kChJanMask[13] = { 1, 1, 1, 0, 1, 0, 1, 1, 1, 0, 1, 1, 1 };
// kChAndamanA: Andaman Sea finale script 7017 (-> L7_thin_ice)
static const DWORD kChAndamanAWords[13] = { 0x00000000, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x64000004, 0x00000001, 0x0f0002a8, 0x65000000, 0xbeebbeeb, 0x00000002, 0x05000000, 0xbeebbeeb };
static const BYTE kChAndamanAMask[13] = { 1, 1, 1, 0, 1, 0, 1, 1, 1, 0, 1, 1, 0 };
// kChAndamanB: Andaman Sea finale script 17834 f1 (cine_270 path)
static const DWORD kChAndamanBWords[13] = { 0x09000018, 0x66000000, 0xbeebbeeb, 0x06000018, 0x64000004, 0x00000011, 0x0f000014, 0x65000000, 0xbeebbeeb, 0x00000012, 0x0f000018, 0x65000000, 0xbeebbeeb };
static const BYTE kChAndamanBMask[13] = { 1, 1, 0, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0 };
// kChArctic: Arctic Sea finale script 18497 (also checks stickybool 0x12c=hardest-difficulty idx8)
static const DWORD kChArcticWords[20] = { 0x00000000, 0x00000001, 0x00000002, 0x00000003, 0x09000000, 0x66000000, 0xbeebbeeb, 0x06000000, 0x6400002d, 0x00000004, 0x00000005, 0x05000000, 0xbeebbeeb, 0x04000001, 0x66000000, 0xbeebbeeb, 0x00000006, 0x0f0002a8, 0x65000000, 0xbeebbeeb };
static const BYTE kChArcticMask[20] = { 1, 1, 1, 1, 1, 1, 0, 1, 0, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 0 };

struct ChSigInfo {
    const DWORD* words;
    const BYTE* mask;
    int len;
    DWORD guardOff;
    DWORD guardOld;
    int index;       // native achievement index (0..7) reached after un-gating
    int id;          // achievement id awarded by that native call
    const char* name;
};

static const ChSigInfo kChSigs[9] = {
    { kChPrologueWords, kChPrologueMask, 14, 0x14, 0x64000004, 0, 1,  "Prologue finale (11568)" },
    { kChMedWords, kChMedMask, 14, 0x14, 0x64000004, 1, 40, "Mediterranean finale (6003)" },
    { kChThaiWords, kChThaiMask, 26, 0x50, 0x64000004, 2, 41, "Coastal Thailand finale (9515 f1)" },
    { kChCroftWords, kChCroftMask, 18, 0x14, 0x64000004, 3, 42, "Croft Manor finale (11393)" },
    { kChMexicoWords, kChMexicoMask, 20, 0x14, 0x64000004, 4, 43, "Southern Mexico finale (13923 f1)" },
    { kChJanWords, kChJanMask, 13, 0x14, 0x64000004, 5, 44, "Jan Mayen finale (16274 f1)" },
    { kChAndamanAWords, kChAndamanAMask, 13, 0x14, 0x64000004, 6, 45, "Andaman Sea finale A (7017)" },
    { kChAndamanBWords, kChAndamanBMask, 13, 0x10, 0x64000004, 6, 45, "Andaman Sea finale B (17834 f1)" },
    { kChArcticWords, kChArcticMask, 20, 0x20, 0x6400002d, 7, 46, "Arctic Sea finale (18497)" }
};
#define CH_SIG_COUNT 9

static DWORD g_chFoundMask = 0;
static char g_chScanLevel[64] = {0};
static DWORD g_chScanObj = 0;
static DWORD g_chLastScanTick = 0;
static int g_chScanAttempts = 0;
static DWORD g_chLoggedFoundMask = 0;

static void UpdateChapterTargets(DWORD obj, const char* levelName) {
    if (!g_chapters || !levelName || !levelName[0]) return;
    RunScriptScanCycle(SCRIPT_FAM_CH, obj, levelName, 0, false);
}

// ==================== UNIFIED SCRIPT SCAN ENGINE IMPLEMENTATION (v0.8.37) ====================
enum ScriptPatternFamily {
    SCRIPT_PAT_HINT = 0,
    SCRIPT_PAT_SR,
    SCRIPT_PAT_SD,
    SCRIPT_PAT_SW,
    SCRIPT_PAT_CH
};

struct ScriptPattern {
    int family;
    int localIdx;
    const DWORD* words;
    const BYTE* mask; // nullptr means all words must match
    int len;
    int anchorIdx;
    DWORD anchorVal;
};

struct ScriptScanHit {
    int patternIdx;
    DWORD codeAddr;
    DWORD guard;
    DWORD operand1;
    DWORD operand2;
    DWORD stickyInsn;
};

struct ScriptScanPlan {
    DWORD familyMask;
    DWORD patternMask;
    bool scan;
    bool hintScanned;
    bool srScanned;
    bool sdScanned;
    bool swScanned;
    bool chScanned;
    char levelName[64];
    DWORD srWant;
    DWORD sdWant;
    DWORD swWant;
    DWORD chWant;
    int sdAttempt;
    int swAttempt;
    int chAttempt;
};

static ScriptPattern g_scriptPatterns[SCRIPT_SCAN_PATTERN_COUNT];
static int g_scriptPatternCount = 0;
static volatile LONG g_scriptPatternCatalogState = 0; // 0 uninit, 1 building, 2 ready
static volatile LONG g_scriptScanPassCount = 0;
static void (*g_scriptScanMidPassHook)(void) = nullptr; // offline test observer; null in game

static const int kScriptAnchorIdx[SCRIPT_SCAN_PATTERN_COUNT] = {
    12,                          // hint 23101 func3 (0x03000021)
    13, 15, 10, 2, 20,           // speedrun: start_ref, start_rop, fin_ref, fin_ref_alt, fin_rop
    10, 11, 27, 2, 2, 12, 8,     // speed demons: XibA, XibB, XibFin, ValgStart, ValgFin, ValhStart, ValhFin
    15, 15, 15, 15,              // swan: Kraken, ShipL, ShipR/Cliff, Kraken start
    7, 7, 7, 17, 7, 7, 7, 6, 17  // chapter: Prologue, Med, Thai, Croft, Mexico, Jan, AndamanA, AndamanB, Arctic
};

static inline DWORD ScriptAnchorHash(DWORD v) {
    DWORD h = v * 2654435761u;
    h ^= h >> 16;
    return h;
}

static bool MatchScriptPattern(const unsigned char* q, const ScriptPattern& pat) {
    for (int i = 0; i < pat.len; ++i) {
        if (pat.mask && !pat.mask[i]) continue;
        DWORD v;
        memcpy(&v, q + i * 4, 4);
        if (v != pat.words[i]) return false;
    }
    return true;
}

static void AddScriptPattern(int family, int localIdx, const DWORD* words, const BYTE* mask, int len) {
    int i = g_scriptPatternCount;
    if (i >= SCRIPT_SCAN_PATTERN_COUNT) return;
    int ai = kScriptAnchorIdx[i];
    if (ai < 0 || ai >= len || (mask && !mask[ai])) {
        ai = 0;
        while (ai < len && mask && !mask[ai]) ++ai;
        if (ai >= len) ai = 0;
    }
    ScriptPattern& p = g_scriptPatterns[i];
    p.family = family;
    p.localIdx = localIdx;
    p.words = words;
    p.mask = mask;
    p.len = len;
    p.anchorIdx = ai;
    p.anchorVal = words[ai];
    g_scriptPatternCount = i + 1;
}

static void EnsureScriptPatternCatalog() {
    for (;;) {
        LONG st = InterlockedCompareExchange(&g_scriptPatternCatalogState, 0, 0);
        if (st == 2) return;
        if (st == 0) {
            if (InterlockedCompareExchange(&g_scriptPatternCatalogState, 1, 0) == 0) {
                memset(g_scriptPatterns, 0, sizeof(g_scriptPatterns));
                g_scriptPatternCount = 0;
                AddScriptPattern(SCRIPT_PAT_HINT, 0, kHint11Func3Sig, nullptr, 15);
                for (int k = 0; k < 5; ++k)
                    AddScriptPattern(SCRIPT_PAT_SR, k, kSrSigs[k].words, kSrSigs[k].mask, kSrSigs[k].len);
                for (int k = 0; k < 7; ++k)
                    AddScriptPattern(SCRIPT_PAT_SD, k, kSdSigs[k].words, kSdSigs[k].mask, kSdSigs[k].len);
                for (int k = 0; k < 3; ++k)
                    AddScriptPattern(SCRIPT_PAT_SW, k, kSwSigs[k].words, kSwSigs[k].mask, kSwSigs[k].len);
                AddScriptPattern(SCRIPT_PAT_SW, 3, kSwKrakenStartSig.words, kSwKrakenStartSig.mask, kSwKrakenStartSig.len);
                for (int k = 0; k < CH_SIG_COUNT; ++k)
                    AddScriptPattern(SCRIPT_PAT_CH, k, kChSigs[k].words, kChSigs[k].mask, kChSigs[k].len);
                InterlockedExchange(&g_scriptPatternCatalogState, 2);
                return;
            }
        } else {
            Sleep(0);
        }
    }
}

static bool ValidateScriptPatternHit(int patternIdx, const unsigned char* q, ScriptScanHit* hit) {
    const ScriptPattern& pat = g_scriptPatterns[patternIdx];
    DWORD codeAddr = (DWORD)(uintptr_t)q;
    hit->patternIdx = patternIdx;
    hit->codeAddr = codeAddr;
    switch (pat.family) {
    case SCRIPT_PAT_HINT: {
        DWORD operandAddr = codeAddr + kHint11SigToOperand;
        DWORD operandAddr12 = codeAddr + kHint12OperandOff;
        DWORD opcodeWord = 0, opcodeWord12 = 0;
        if (!SafeRead((const void*)(uintptr_t)(operandAddr - 4), &opcodeWord, 4) ||
            opcodeWord != 0x65000000) return false;
        if (!SafeRead((const void*)(uintptr_t)(operandAddr12 - 4), &opcodeWord12, 4) ||
            opcodeWord12 != 0x65000000) return false;
        hit->operand1 = operandAddr;
        hit->operand2 = operandAddr12;
        return true;
    }
    case SCRIPT_PAT_SR: {
        const SrSigInfo& sig = kSrSigs[pat.localIdx];
        DWORD guard = 0, ins = 0;
        if (!SafeRead(q + sig.guardOff, &guard, 4)) return false;
        if (guard != sig.guardOld && guard != 0x64000000u) return false;
        if (sig.isFinish) {
            if (!SafeRead(q + sig.successPrintOff - 4, &ins, 4) || ins != 0x66000000u) return false;
            if (!SafeRead(q + sig.checkOff - 4, &ins, 4) || ins != 0x65000000u) return false;
        } else {
            if (!SafeRead(q + sig.startPrintOff - 4, &ins, 4) || ins != 0x66000000u) return false;
        }
        hit->guard = guard;
        return true;
    }
    case SCRIPT_PAT_SD: {
        const SdSigInfo& sig = kSdSigs[pat.localIdx];
        DWORD guard = 0, ins = 0;
        if (!SafeRead(q + sig.guardOff, &guard, 4)) return false;
        if (guard != sig.guardOld && guard != 0x64000000u) return false;
        if (!SafeRead(q + sig.probeOff - 4, &ins, 4) || ins != 0x65000000u) return false;
        hit->guard = guard;
        return true;
    }
    case SCRIPT_PAT_SW: {
        if (pat.localIdx == 3) {
            const SwSigInfo& sig = kSwKrakenStartSig;
            DWORD guard = 0;
            if (!SafeRead(q + sig.guardOff, &guard, 4)) return false;
            if (guard != sig.guardOld && guard != 0x64000000u) return false;
            hit->guard = guard;
            return true;
        }
        const SwSigInfo& sig = kSwSigs[pat.localIdx];
        DWORD guard = 0, setIns = 0, stickyIns = 0;
        if (!SafeRead(q + sig.guardOff, &guard, 4)) return false;
        if (guard != sig.guardOld && guard != 0x64000000u) return false;
        if (!SafeRead(q + sig.setOff - 4, &setIns, 4) || setIns != 0x65000000u) return false;
        if (!SafeRead(q + sig.setOff - 8, &stickyIns, 4)) return false;
        if (stickyIns != 0x140000b8u && stickyIns != 0x140000d4u && stickyIns != 0x140000f0u) return false;
        hit->guard = guard;
        hit->stickyInsn = stickyIns;
        return true;
    }
    case SCRIPT_PAT_CH: {
        const ChSigInfo& sig = kChSigs[pat.localIdx];
        DWORD guard = 0;
        if (!SafeRead(q + sig.guardOff, &guard, 4)) return false;
        if (guard != sig.guardOld && guard != 0x64000000u) return false;
        hit->guard = guard;
        return true;
    }
    }
    return false;
}

static DWORD ChapterExpectedMask(const char* levelName) {
    switch (LevelPrefix(levelName)) {
    case 1: return 1u << 1;                          // l1: Mediterranean finale (6003)
    case 2: return 1u << 2;                          // l2: Thailand finale (9515)
    case 3: return (1u << 0) | (1u << 3);            // l3: Prologue (11568) + Croft Manor (11393)
    case 4: return 1u << 4;                          // l4: Mexico finale (13923)
    case 5: return 1u << 5;                          // l5: Jan Mayen finale (16274)
    case 6: return (1u << 6) | (1u << 7);            // l6: Andaman finale A (7017) or B (17834 f1)
    case 7: return 1u << 8;                          // l7: Arctic Sea finale (18497)
    default: return 0;
    }
}

static bool ChapterExpectedDone(DWORD found, DWORD want) {
    if (!want) return true;
    if (want == ((1u << 6) | (1u << 7))) return (found & want) != 0u;
    return (found & want) == want;
}

static void ScanPatternRegion(const unsigned char* p, size_t size, DWORD patternMask,
                              ScriptScanHit* hits, int maxHits, int* hitCount) {
    EnsureScriptPatternCatalog();
    int maxLen = 0;
    for (int i = 0; i < SCRIPT_SCAN_PATTERN_COUNT; ++i) {
        if (!(patternMask & (1u << i))) continue;
        if (g_scriptPatterns[i].len > maxLen) maxLen = g_scriptPatterns[i].len;
    }
    if (!p || maxLen == 0) return;
    size_t need = (size_t)maxLen * 4;
    if (patternMask & SCRIPT_SCAN_MASK_HINT) { if (need < 0x400u) need = 0x400u; }
    if (patternMask & SCRIPT_SCAN_MASK_SR_ALL) {
        int m = 0;
        for (int k = 0; k < 5; ++k) if (kSrSigs[k].len > m) m = kSrSigs[k].len;
        size_t n = (size_t)m * 4 + 0x200u;
        if (need < n) need = n;
    }
    if (patternMask & SCRIPT_SCAN_MASK_SD_ALL) {
        int m = 0;
        for (int k = 0; k < 7; ++k) if (kSdSigs[k].len > m) m = kSdSigs[k].len;
        size_t n = (size_t)m * 4 + 0x200u;
        if (need < n) need = n;
    }
    if (patternMask & SCRIPT_SCAN_MASK_SW_ALL) {
        int m = kSwKrakenStartSig.len;
        for (int k = 0; k < 3; ++k) if (kSwSigs[k].len > m) m = kSwSigs[k].len;
        size_t n = (size_t)m * 4 + 0x200u;
        if (need < n) need = n;
    }
    if (patternMask & SCRIPT_SCAN_MASK_CH_ALL) {
        int m = 0;
        for (int k = 0; k < CH_SIG_COUNT; ++k) if (kChSigs[k].len > m) m = kChSigs[k].len;
        size_t n = (size_t)m * 4;
        if (need < n) need = n;
    }
    if (size < need) return;
    size_t limit = size - need;
    int anchorHead[SCRIPT_ANCHOR_BUCKETS];
    int anchorNext[SCRIPT_SCAN_PATTERN_COUNT];
    DWORD bloom[4] = {0, 0, 0, 0};
    memset(anchorHead, 0xFF, sizeof(anchorHead));
    memset(anchorNext, 0xFF, sizeof(anchorNext));
    for (int i = 0; i < SCRIPT_SCAN_PATTERN_COUNT; ++i) {
        if (!(patternMask & (1u << i))) continue;
        const ScriptPattern& pat = g_scriptPatterns[i];
        DWORD h = ScriptAnchorHash(pat.anchorVal);
        unsigned bi = h & 127u;
        bloom[bi >> 5] |= 1u << (bi & 31u);
        int bucket = (int)((h >> 7) & (SCRIPT_ANCHOR_BUCKETS - 1));
        anchorNext[i] = anchorHead[bucket];
        anchorHead[bucket] = i;
    }
    __try {
        for (size_t off = 0; off <= limit; off += 4) {
            DWORD v;
            memcpy(&v, p + off, 4);
            DWORD h = ScriptAnchorHash(v);
            unsigned bi = h & 127u;
            if (!((bloom[bi >> 5] >> (bi & 31u)) & 1u)) continue;
            int bucket = (int)((h >> 7) & (SCRIPT_ANCHOR_BUCKETS - 1));
            for (int pi = anchorHead[bucket]; pi >= 0; pi = anchorNext[pi]) {
                const ScriptPattern& pat = g_scriptPatterns[pi];
                if (pat.anchorVal != v) continue;
                size_t aoff = (size_t)pat.anchorIdx * 4;
                if (off < aoff) continue;
                const unsigned char* q = p + (off - aoff);
                if (!MatchScriptPattern(q, pat)) continue;
                ScriptScanHit hit;
                memset(&hit, 0, sizeof(hit));
                hit.patternIdx = pi;
                if (!ValidateScriptPatternHit(pi, q, &hit)) continue;
                if (hits && hitCount) {
                    if (*hitCount < maxHits) hits[(*hitCount)++] = hit;
                }
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        // region changed while scanning; skip it
    }
}

static void PrepareScriptScans(ScriptScanPlan* plan, DWORD obj) {
    const char* levelName = plan->levelName;
    bool haveLevel = (levelName && levelName[0]);
    if (plan->familyMask & SCRIPT_FAM_HINT) {
        if (haveLevel) {
            if (strcmp(levelName, g_hintScanLevel) != 0) {
                strcpy_s(g_hintScanLevel, sizeof(g_hintScanLevel), levelName);
                InterlockedExchange(&g_hintTargetCount, 0);
                g_hintLastScanTick = 0;
            }
            if (_strnicmp(levelName, "dlc_yggdrasil", 13) == 0 &&
                InterlockedCompareExchange(&g_hintTargetCount, 0, 0) <= 0) {
                DWORD now = GetTickCount();
                if (!g_hintLastScanTick || (DWORD)(now - g_hintLastScanTick) >= 2000u) {
                    g_hintLastScanTick = now;
                    plan->scan = true;
                    plan->hintScanned = true;
                    plan->patternMask |= SCRIPT_SCAN_MASK_HINT;
                }
            }
        }
    }
    if (plan->familyMask & SCRIPT_FAM_SR) {
        if (g_srMode > 0 && haveLevel) {
            if (strcmp(levelName, g_srScanLevel) != 0 || obj != g_srScanObj) {
                strcpy_s(g_srScanLevel, sizeof(g_srScanLevel), levelName);
                g_srScanObj = obj;
                InterlockedExchange(&g_srFinishCount, 0);
                InterlockedExchange(&g_srStartCount, 0);
                g_srFoundMask = 0;
                g_srLastScanTick = 0;
                g_srLoggedMissing = false;
            }
            DWORD want = SpeedRunExpectedMask(levelName);
            if (want && (g_srFoundMask & want) != want) {
                DWORD now = GetTickCount();
                if (!g_srLastScanTick || (DWORD)(now - g_srLastScanTick) >= 2000u) {
                    g_srLastScanTick = now;
                    plan->scan = true;
                    plan->srScanned = true;
                    plan->srWant = want;
                    for (int k = 0; k < 5; ++k) {
                        if (want & (1u << kSrSigs[k].kindBit))
                            plan->patternMask |= 1u << (SCRIPT_SCAN_SR_BASE + k);
                    }
                }
            }
        }
    }
    if (plan->familyMask & SCRIPT_FAM_SD) {
        if (g_sdMode > 0 && haveLevel) {
            if (strcmp(levelName, g_sdScanLevel) != 0 || obj != g_sdScanObj) {
                strcpy_s(g_sdScanLevel, sizeof(g_sdScanLevel), levelName);
                g_sdScanObj = obj;
                InterlockedExchange(&g_sdFinishCount, 0);
                InterlockedExchange(&g_sdStartCount, 0);
                g_sdFoundMask = 0;
                g_sdLastScanTick = 0;
                g_sdScanAttempts = 0;
                g_sdLoggedMissing = false;
            }
            DWORD want = SdExpectedMask(levelName);
            if (want && (g_sdFoundMask & want) != want && g_sdScanAttempts < 15) {
                DWORD now = GetTickCount();
                if (!g_sdLastScanTick || (DWORD)(now - g_sdLastScanTick) >= 2000u) {
                    g_sdLastScanTick = now;
                    ++g_sdScanAttempts;
                    plan->scan = true;
                    plan->sdScanned = true;
                    plan->sdWant = want;
                    plan->sdAttempt = g_sdScanAttempts;
                    plan->patternMask |= SCRIPT_SCAN_MASK_SD_ALL;
                }
            }
        }
    }
    if (plan->familyMask & SCRIPT_FAM_SW) {
        if (g_swMode > 0 && haveLevel) {
            if (strcmp(levelName, g_swScanLevel) != 0 || obj != g_swScanObj) {
                strcpy_s(g_swScanLevel, sizeof(g_swScanLevel), levelName);
                g_swScanObj = obj;
                InterlockedExchange(&g_swSetCount, 0);
                InterlockedExchange(&g_swEntryCount, 0);
                g_swFoundMask = 0;
                g_swLastScanTick = 0;
                g_swScanAttempts = 0;
                g_swLoggedMissing = false;
            }
            DWORD want = SwExpectedMask(levelName);
            if (want && (g_swFoundMask & want) != want) {
                DWORD now = GetTickCount();
                DWORD interval = (g_swScanAttempts < 15) ? 2000u : 5000u;
                if (!g_swLastScanTick || (DWORD)(now - g_swLastScanTick) >= interval) {
                    g_swLastScanTick = now;
                    ++g_swScanAttempts;
                    plan->scan = true;
                    plan->swScanned = true;
                    plan->swWant = want;
                    plan->swAttempt = g_swScanAttempts;
                    plan->patternMask |= SCRIPT_SCAN_MASK_SW_ALL;
                }
            }
        }
    }
    if (plan->familyMask & SCRIPT_FAM_CH) {
        if (g_chapters && haveLevel) {
            if (strcmp(levelName, g_chScanLevel) != 0 || obj != g_chScanObj) {
                strcpy_s(g_chScanLevel, sizeof(g_chScanLevel), levelName);
                g_chScanObj = obj;
                g_chFoundMask = 0;
                g_chLoggedFoundMask = 0;
                g_chLastScanTick = 0;
                g_chScanAttempts = 0;
            }
            DWORD want = ChapterExpectedMask(levelName);
            if (want) {
                bool done = ChapterExpectedDone(g_chFoundMask, want);
                bool forced = (g_chLastScanTick == 0);
                if (!done || forced) {
                    DWORD now = GetTickCount();
                    DWORD interval = (g_chScanAttempts < 15) ? 2000u : 5000u;
                    if (!g_chLastScanTick || (DWORD)(now - g_chLastScanTick) >= interval) {
                        g_chLastScanTick = now;
                        ++g_chScanAttempts;
                        plan->scan = true;
                        plan->chScanned = true;
                        plan->chWant = want;
                        plan->chAttempt = g_chScanAttempts;
                        plan->patternMask |= SCRIPT_SCAN_MASK_CH_ALL;
                    }
                }
            }
        }
    }
}

static void ApplyScanHits(const ScriptScanPlan* plan, const ScriptScanHit* hits, int hitCount) {
    if (!plan) return;
    if (!hits || hitCount <= 0) {
        if (plan->hintScanned) InterlockedExchange(&g_hintTargetCount, 0);
        return;
    }
    if (plan->hintScanned) {
        DWORD found11[8] = {0};
        DWORD found12[8] = {0};
        int nf = 0;
        for (int h = 0; h < hitCount && nf < 8; ++h) {
            const ScriptPattern& pat = g_scriptPatterns[hits[h].patternIdx];
            if (pat.family != SCRIPT_PAT_HINT) continue;
            found11[nf] = hits[h].operand1;
            found12[nf] = hits[h].operand2;
            ++nf;
        }
        for (int i = 0; i < nf; ++i) {
            g_hint11Operands[i] = found11[i];
            g_hint12Operands[i] = found12[i];
        }
        InterlockedExchange(&g_hintTargetCount, nf);
        if (nf > 0) {
            DWORD funcsEntry = 0, nativeFn = 0;
            SafeRead((const void*)(uintptr_t)found11[0], &funcsEntry, 4);
            if (funcsEntry) SafeRead((const void*)(uintptr_t)(funcsEntry + 0x14), &nativeFn, 4);
            Log("dlc2 hint hook: %d script 23101 func3 copy(ies) found; hint_11 operand=%p hint_12 operand=%p funcsEntry=%p native=%p proxy=%d",
                nf, (void*)(uintptr_t)found11[0], (void*)(uintptr_t)found12[0], (void*)(uintptr_t)funcsEntry, (void*)(uintptr_t)nativeFn, g_dlc2HintProxy);
        }
    }
    if (plan->srScanned) {
        for (int h = 0; h < hitCount; ++h) {
            const ScriptPattern& pat = g_scriptPatterns[hits[h].patternIdx];
            if (pat.family != SCRIPT_PAT_SR) continue;
            const SrSigInfo& sig = kSrSigs[pat.localIdx];
            DWORD codeAddr = hits[h].codeAddr;
            unsigned char* q = (unsigned char*)(uintptr_t)codeAddr;
            DWORD guard = hits[h].guard;
            if (guard == sig.guardOld) {
                PatchDword(q + sig.guardOff, 0x64000000u);
                DWORD after = 0;
                SafeRead(q + sig.guardOff, &after, 4);
                Log("dlc2 speedrun: found %s copy at %p; guard %s (%#lx -> %#lx, mode=%d)",
                    sig.name, (void*)(uintptr_t)codeAddr,
                    (after == 0x64000000u) ? "patched" : "PATCH FAILED",
                    (unsigned long)guard, (unsigned long)after, g_srMode);
                if (after != 0x64000000u) continue;
            }
            if (sig.isFinish) AddSrFinish(codeAddr + sig.successPrintOff, codeAddr + sig.checkOff, sig.achId);
            else AddSrStart(codeAddr + sig.startPrintOff, sig.kindBit);
            g_srFoundMask |= (1u << sig.kindBit);
        }
    }
    if (plan->sdScanned) {
        for (int h = 0; h < hitCount; ++h) {
            const ScriptPattern& pat = g_scriptPatterns[hits[h].patternIdx];
            if (pat.family != SCRIPT_PAT_SD) continue;
            const SdSigInfo& sig = kSdSigs[pat.localIdx];
            DWORD codeAddr = hits[h].codeAddr;
            unsigned char* q = (unsigned char*)(uintptr_t)codeAddr;
            DWORD guard = hits[h].guard;
            if (guard == sig.guardOld) {
                PatchDword(q + sig.guardOff, 0x64000000u);
                DWORD after = 0;
                SafeRead(q + sig.guardOff, &after, 4);
                Log("base speedrun: found %s copy at %p; guard %s (%#lx -> %#lx, mode=%d)",
                    sig.name, (void*)(uintptr_t)codeAddr,
                    (after == 0x64000000u) ? "patched" : "PATCH FAILED",
                    (unsigned long)guard, (unsigned long)after, g_sdMode);
                if (after != 0x64000000u) continue;
            }
            if (sig.isFinish) AddSdFinish(codeAddr + sig.probeOff, sig.achId);
            else AddSdStart(codeAddr + sig.probeOff, sig.kindBit);
            g_sdFoundMask |= (1u << sig.kindBit);
        }
    }
    if (plan->swScanned) {
        for (int h = 0; h < hitCount; ++h) {
            const ScriptPattern& pat = g_scriptPatterns[hits[h].patternIdx];
            if (pat.family != SCRIPT_PAT_SW) continue;
            DWORD codeAddr = hits[h].codeAddr;
            unsigned char* q = (unsigned char*)(uintptr_t)codeAddr;
            DWORD guard = hits[h].guard;
            if (pat.localIdx == 3) {
                const SwSigInfo& sig = kSwKrakenStartSig;
                bool patched = true;
                if (guard == sig.guardOld) {
                    PatchDword(q + sig.guardOff, 0x64000000u);
                    DWORD after = 0;
                    SafeRead(q + sig.guardOff, &after, 4);
                    patched = (after == 0x64000000u);
                    Log("swan diver: found %s copy at %p; f16 guard %s (%#lx -> %#lx, mode=%d)",
                        sig.name, (void*)(uintptr_t)codeAddr,
                        patched ? "patched" : "PATCH FAILED",
                        (unsigned long)guard, (unsigned long)after, g_swMode);
                }
                if (patched) g_swFoundMask |= kSwKrakenStartFoundBit;
                continue;
            }
            const SwSigInfo& sig = kSwSigs[pat.localIdx];
            int kind = sig.kindBit;
            int foundBit = kind;
            DWORD stickyIns = hits[h].stickyInsn;
            int spot = (kind == 0) ? 0 : (kind == 1 ? 1 : (stickyIns == 0x140000f0u ? 2 : 1));
            const char* nm = sig.name;
            if (kind == 2) {
                if (stickyIns == 0x140000b8u) {
                    nm = "Ship right swan trigger (7746)";
                    kind = 3;
                    foundBit = 3;
                } else if (stickyIns == 0x140000f0u) {
                    nm = "Cliff swan trigger (11224)";
                    kind = 2;
                    foundBit = 2;
                } else {
                    nm = "unexpected swan trigger";
                }
            }
            int entryKind = (kind == 3) ? 2 : kind;
            if (guard == sig.guardOld) {
                PatchDword(q + sig.guardOff, 0x64000000u);
                DWORD after = 0;
                SafeRead(q + sig.guardOff, &after, 4);
                Log("swan diver: found %s copy at %p; guard %s (%#lx -> %#lx, mode=%d)",
                    nm, (void*)(uintptr_t)codeAddr,
                    (after == 0x64000000u) ? "patched" : "PATCH FAILED",
                    (unsigned long)guard, (unsigned long)after, g_swMode);
                if (after != 0x64000000u) continue;
            }
            AddSwSet(codeAddr + sig.setOff, entryKind, spot);
            AddSwEntry(codeAddr + 0x1c, (kind == 3) ? 2 : kind, spot);
            g_swFoundMask |= (1u << foundBit);
        }
    }
    if (plan->chScanned) {
        for (int h = 0; h < hitCount; ++h) {
            const ScriptPattern& pat = g_scriptPatterns[hits[h].patternIdx];
            if (pat.family != SCRIPT_PAT_CH) continue;
            const ChSigInfo& sig = kChSigs[pat.localIdx];
            DWORD codeAddr = hits[h].codeAddr;
            unsigned char* q = (unsigned char*)(uintptr_t)codeAddr;
            DWORD guard = hits[h].guard;
            if (guard != sig.guardOld && guard != 0x64000000u) continue;
            if (guard == sig.guardOld) {
                PatchDword(q + sig.guardOff, 0x64000000u);
                DWORD after = 0;
                SafeRead(q + sig.guardOff, &after, 4);
                Log("chapter: found %s copy at %p; guard %s (%#lx -> %#lx)",
                    sig.name, (void*)(uintptr_t)codeAddr,
                    (after == 0x64000000u) ? "patched" : "PATCH FAILED",
                    (unsigned long)guard, (unsigned long)after);
                if (after != 0x64000000u) continue;
            }
            g_chFoundMask |= (1u << pat.localIdx);
        }
    }
}

static void FinishScriptScans(const ScriptScanPlan* plan) {
    if (!plan) return;
    if (plan->hintScanned && InterlockedCompareExchange(&g_hintTargetCount, 0, 0) == 0)
        Log("dlc2 hint hook: script 23101 func3 signature not found yet in %s (will rescan)", plan->levelName);
    if (plan->srScanned) {
        if ((g_srFoundMask & plan->srWant) != plan->srWant) {
            if (!g_srLoggedMissing) {
                g_srLoggedMissing = true;
                Log("dlc2 speedrun: target scripts not all found yet in %s (foundMask=%#lx want=%#lx mode=%d; will rescan)",
                    plan->levelName, (unsigned long)g_srFoundMask, (unsigned long)plan->srWant, g_srMode);
            }
        } else {
            Log("dlc2 speedrun: targets ready in %s (foundMask=%#lx mode=%d start=%ld finish=%ld)",
                plan->levelName, (unsigned long)g_srFoundMask, g_srMode,
                (long)InterlockedCompareExchange(&g_srStartCount, 0, 0),
                (long)InterlockedCompareExchange(&g_srFinishCount, 0, 0));
        }
    }
    if (plan->sdScanned) {
        if ((g_sdFoundMask & plan->sdWant) != plan->sdWant) {
            if (!g_sdLoggedMissing) {
                g_sdLoggedMissing = true;
                Log("base speedrun: target scripts not all found yet in %s (attempt=%d foundMask=%#lx want=%#lx mode=%d; will rescan)",
                    plan->levelName, plan->sdAttempt, (unsigned long)g_sdFoundMask, (unsigned long)plan->sdWant, g_sdMode);
            }
        } else {
            Log("base speedrun: targets ready in %s (attempt=%d foundMask=%#lx want=%#lx finish=%ld start=%ld mode=%d)",
                plan->levelName, plan->sdAttempt, (unsigned long)g_sdFoundMask, (unsigned long)plan->sdWant,
                (long)InterlockedCompareExchange(&g_sdFinishCount, 0, 0),
                (long)InterlockedCompareExchange(&g_sdStartCount, 0, 0), g_sdMode);
        }
    }
    if (plan->swScanned) {
        if ((g_swFoundMask & plan->swWant) != plan->swWant) {
            if (!g_swLoggedMissing) {
                g_swLoggedMissing = true;
                Log("swan diver: target scripts not all found yet in %s (attempt=%d foundMask=%#lx want=%#lx mode=%d; will rescan)",
                    plan->levelName, plan->swAttempt, (unsigned long)g_swFoundMask, (unsigned long)plan->swWant, g_swMode);
            }
        } else {
            Log("swan diver: targets ready in %s (attempt=%d foundMask=%#lx want=%#lx count=%ld mode=%d)",
                plan->levelName, plan->swAttempt, (unsigned long)g_swFoundMask, (unsigned long)plan->swWant,
                (long)InterlockedCompareExchange(&g_swSetCount, 0, 0), g_swMode);
        }
    }
    if (plan->chScanned) {
        if (g_chFoundMask != g_chLoggedFoundMask) {
            g_chLoggedFoundMask = g_chFoundMask;
            Log("chapter: target scripts in %s: foundMask=%#lx (attempt=%d; f16 guards un-gated in memory)",
                plan->levelName, (unsigned long)g_chFoundMask, plan->chAttempt);
        }
    }
}

static void ScanPatternMask(DWORD patternMask, ScriptScanHit* hits, int maxHits, int* hitCount) {
    EnsureScriptPatternCatalog();
    if (hitCount) *hitCount = 0;
    InterlockedIncrement(&g_scriptScanPassCount);
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    DWORD addr = (DWORD)(uintptr_t)si.lpMinimumApplicationAddress;
    DWORD maxAddr = (DWORD)(uintptr_t)si.lpMaximumApplicationAddress;
    while (addr < maxAddr) {
        MEMORY_BASIC_INFORMATION mbi;
        if (VirtualQuery((const void*)addr, &mbi, sizeof(mbi)) != sizeof(mbi)) break;
        DWORD base = (DWORD)(uintptr_t)mbi.BaseAddress;
        DWORD size = (DWORD)mbi.RegionSize;
        // Only private writable heaps (where the engine copies/relocates DRM
        // script sections); skip images and huge mapped bigfiles.
        bool readable = (mbi.State == MEM_COMMIT) && (mbi.Type == MEM_PRIVATE) &&
            !(mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) &&
            (mbi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY));
        if (readable && size >= 0x68u) {
            ScanPatternRegion((const unsigned char*)mbi.BaseAddress, (size_t)size,
                patternMask, hits, maxHits, hitCount);
        }
        DWORD next = base + size;
        if (next <= addr) break;
        addr = next;
    }
}

static bool ScanGenerationCurrent(LONG gen) {
    return InterlockedCompareExchange(&g_scanInputGen, 0, 0) == gen;
}

struct ScriptScanStateBackup {
    char hintLevel[64];
    DWORD hintLastTick;
    LONG hintTargetCount;
    char srLevel[64];
    DWORD srObj, srLastTick, srFoundMask;
    bool srLoggedMissing;
    LONG srFinishCount, srStartCount;
    char sdLevel[64];
    DWORD sdObj, sdLastTick, sdFoundMask;
    int sdAttempts;
    bool sdLoggedMissing;
    LONG sdFinishCount, sdStartCount;
    char swLevel[64];
    DWORD swObj, swLastTick, swFoundMask;
    int swAttempts;
    bool swLoggedMissing;
    LONG swSetCount, swEntryCount;
    char chLevel[64];
    DWORD chObj, chLastTick, chFoundMask, chLoggedFoundMask;
    int chAttempts;
};

static void BackupScriptScanState(ScriptScanStateBackup* b) {
    memset(b, 0, sizeof(*b));
    strcpy_s(b->hintLevel, sizeof(b->hintLevel), g_hintScanLevel);
    b->hintLastTick = g_hintLastScanTick;
    b->hintTargetCount = InterlockedCompareExchange(&g_hintTargetCount, 0, 0);
    strcpy_s(b->srLevel, sizeof(b->srLevel), g_srScanLevel);
    b->srObj = g_srScanObj; b->srLastTick = g_srLastScanTick; b->srFoundMask = g_srFoundMask;
    b->srLoggedMissing = g_srLoggedMissing;
    b->srFinishCount = InterlockedCompareExchange(&g_srFinishCount, 0, 0);
    b->srStartCount = InterlockedCompareExchange(&g_srStartCount, 0, 0);
    strcpy_s(b->sdLevel, sizeof(b->sdLevel), g_sdScanLevel);
    b->sdObj = g_sdScanObj; b->sdLastTick = g_sdLastScanTick; b->sdFoundMask = g_sdFoundMask;
    b->sdAttempts = g_sdScanAttempts; b->sdLoggedMissing = g_sdLoggedMissing;
    b->sdFinishCount = InterlockedCompareExchange(&g_sdFinishCount, 0, 0);
    b->sdStartCount = InterlockedCompareExchange(&g_sdStartCount, 0, 0);
    strcpy_s(b->swLevel, sizeof(b->swLevel), g_swScanLevel);
    b->swObj = g_swScanObj; b->swLastTick = g_swLastScanTick; b->swFoundMask = g_swFoundMask;
    b->swAttempts = g_swScanAttempts; b->swLoggedMissing = g_swLoggedMissing;
    b->swSetCount = InterlockedCompareExchange(&g_swSetCount, 0, 0);
    b->swEntryCount = InterlockedCompareExchange(&g_swEntryCount, 0, 0);
    strcpy_s(b->chLevel, sizeof(b->chLevel), g_chScanLevel);
    b->chObj = g_chScanObj; b->chLastTick = g_chLastScanTick; b->chFoundMask = g_chFoundMask;
    b->chLoggedFoundMask = g_chLoggedFoundMask; b->chAttempts = g_chScanAttempts;
}

static void RestoreScriptScanState(const ScriptScanStateBackup* b) {
    strcpy_s(g_hintScanLevel, sizeof(g_hintScanLevel), b->hintLevel);
    g_hintLastScanTick = b->hintLastTick;
    InterlockedExchange(&g_hintTargetCount, b->hintTargetCount);
    strcpy_s(g_srScanLevel, sizeof(g_srScanLevel), b->srLevel);
    g_srScanObj = b->srObj; g_srLastScanTick = b->srLastTick; g_srFoundMask = b->srFoundMask;
    g_srLoggedMissing = b->srLoggedMissing;
    InterlockedExchange(&g_srFinishCount, b->srFinishCount);
    InterlockedExchange(&g_srStartCount, b->srStartCount);
    strcpy_s(g_sdScanLevel, sizeof(g_sdScanLevel), b->sdLevel);
    g_sdScanObj = b->sdObj; g_sdLastScanTick = b->sdLastTick; g_sdFoundMask = b->sdFoundMask;
    g_sdScanAttempts = b->sdAttempts; g_sdLoggedMissing = b->sdLoggedMissing;
    InterlockedExchange(&g_sdFinishCount, b->sdFinishCount);
    InterlockedExchange(&g_sdStartCount, b->sdStartCount);
    strcpy_s(g_swScanLevel, sizeof(g_swScanLevel), b->swLevel);
    g_swScanObj = b->swObj; g_swLastScanTick = b->swLastTick; g_swFoundMask = b->swFoundMask;
    g_swScanAttempts = b->swAttempts; g_swLoggedMissing = b->swLoggedMissing;
    InterlockedExchange(&g_swSetCount, b->swSetCount);
    InterlockedExchange(&g_swEntryCount, b->swEntryCount);
    strcpy_s(g_chScanLevel, sizeof(g_chScanLevel), b->chLevel);
    g_chScanObj = b->chObj; g_chLastScanTick = b->chLastTick; g_chFoundMask = b->chFoundMask;
    g_chLoggedFoundMask = b->chLoggedFoundMask; g_chScanAttempts = b->chAttempts;
}

static int RunScriptScanCycle(DWORD familyMask, DWORD obj, const char* levelName,
                              LONG expectedGen, bool checkGen) {
    if (checkGen && !ScanGenerationCurrent(expectedGen)) return SCRIPT_SCAN_STALE;
    ScriptScanPlan plan;
    memset(&plan, 0, sizeof(plan));
    plan.familyMask = familyMask;
    if (levelName) strcpy_s(plan.levelName, sizeof(plan.levelName), levelName);
    ScriptScanStateBackup backup;
    if (checkGen) BackupScriptScanState(&backup);
    PrepareScriptScans(&plan, obj);
    if (checkGen && !ScanGenerationCurrent(expectedGen)) {
        RestoreScriptScanState(&backup);
        return SCRIPT_SCAN_STALE;
    }
    if (!plan.scan) return SCRIPT_SCAN_IDLE;
    ScriptScanHit hits[SCRIPT_SCAN_MAX_HITS];
    int hitCount = 0;
    DWORD scanStart = GetTickCount();
    ScanPatternMask(plan.patternMask, hits, SCRIPT_SCAN_MAX_HITS, &hitCount);
    DWORD elapsed = GetTickCount() - scanStart;
    if (checkGen && g_scriptScanMidPassHook) g_scriptScanMidPassHook();
    bool lockHeld = false;
    if (checkGen) {
        if (g_scanInputLockInit) {
            EnterCriticalSection(&g_scanInputLock);
            lockHeld = true;
        }
        if (!ScanGenerationCurrent(expectedGen)) {
            if (lockHeld) LeaveCriticalSection(&g_scanInputLock);
            Log("script-scan: discarded stale pass #%ld patterns=%#lx hits=%d elapsed=%lums level=%s (generation changed; will retry with fresh snapshot)",
                (long)InterlockedCompareExchange(&g_scriptScanPassCount, 0, 0), (unsigned long)plan.patternMask,
                hitCount, (unsigned long)elapsed, plan.levelName);
            RestoreScriptScanState(&backup);
            return SCRIPT_SCAN_STALE;
        }
    }
    Log("script-scan: pass #%ld patterns=%#lx hits=%d elapsed=%lums level=%s",
        (long)InterlockedCompareExchange(&g_scriptScanPassCount, 0, 0), (unsigned long)plan.patternMask,
        hitCount, (unsigned long)elapsed, plan.levelName);
    ApplyScanHits(&plan, hits, hitCount);
    FinishScriptScans(&plan);
    if (lockHeld) LeaveCriticalSection(&g_scanInputLock);
    return SCRIPT_SCAN_DONE;
}

// ==================== READ-ONLY PROGRESS POLLER ====================
struct ProgressSnap {
    DWORD obj;
    int level;
    uint16_t flags;
    uint32_t levelCount;
    uint8_t done[16];
    uint8_t hard[16];
    uint32_t cnt[48];
    uint32_t tot[16];
    uint32_t pop;
    uint32_t dlc1BitsT;  // bitset ids 206..234 except 219 (28 regular DLC1 treasures)
    uint32_t dlc1BitR;   // bitset id 219 (DLC1 hidden relic)
    uint32_t dlc2BitsT;  // bitset ids 236..255 (20 regular DLC2 treasures)
    uint32_t dlc2BitR;   // bitset id 235 (DLC2 hidden relic)
    char levelName[64];
    float difficulty;
    float hardDifficulty;
};

static unsigned PopcountBits(const uint8_t* base) {
    unsigned pop = 0;
    for (int i = 0; i < 64; ++i) {
        uint32_t w = 0;
        if (!RU32(base + 0x3ed90 + i * 4, w)) break;
        while (w) { w &= w - 1; ++pop; }
    }
    return pop;
}

// Collectible bitset: id -> dword at +0x3ed90 + (id>>5)*4, bit id&31
// (same test/set used by pickup 0x5db6a0).
static int BitSetAt(const uint8_t* base, int id) {
    uint32_t w = 0;
    if (!RU32(base + 0x3ed90 + (id >> 5) * 4, w)) return 0;
    return (int)((w >> (id & 31)) & 1u);
}

static uint32_t ReadLevelCount() {
    HMODULE exe = GetModuleHandleA(nullptr);
    if (!exe) return 0;
    uint32_t mgr = 0;
    if (!RU32((const void*)((DWORD)(uintptr_t)exe + kRvaLevelsPtr), mgr) || !mgr) return 0;
    uint32_t count = 0;
    if (!RU32((const void*)(uintptr_t)(mgr + 0xc), count)) return 0;
    if (count > 16) count = 16;
    return count;
}

static bool TakeSnapshot(ProgressSnap& s) {
    memset(&s, 0, sizeof(s));
    HMODULE exe = GetModuleHandleA(nullptr);
    if (!exe) return false;
    s.difficulty = 0.0f;
    s.hardDifficulty = 2.0f;
    SafeRead((const void*)((DWORD)(uintptr_t)exe + (0x8ab648 - 0x400000)), &s.difficulty, 4);
    SafeRead((const void*)((DWORD)(uintptr_t)exe + (0x84289c - 0x400000)), &s.hardDifficulty, 4);
    uint32_t obj = 0;
    if (!RU32((const void*)((DWORD)(uintptr_t)exe + kRvaProgressSlot1), obj) || !obj) {
        if (!RU32((const void*)((DWORD)(uintptr_t)exe + kRvaProgressSlot2), obj) || !obj) return false;
    }
    const unsigned char* base = (const unsigned char*)(uintptr_t)obj;
    int16_t lvl = 0;
    if (!RU16(base + 0x1f2, lvl)) return false;
    s.obj = obj;
    s.level = (int)lvl;
    if (!SafeRead(base + 8, &s.flags, 2)) return false;
    s.levelCount = ReadLevelCount();
    for (int l = 0; l < 16; ++l) {
        if (!RU8(base + 0x424 + l * 20, s.done[l])) return false;
        if (!RU8(base + 0x426 + l * 20, s.hard[l])) return false;
    }
    for (int i = 0; i < 48; ++i) if (!RU32(base + 0x3ee90 + i * 4, s.cnt[i])) return false;
    for (int i = 0; i < 16; ++i) if (!RU32(base + 0x3ef50 + i * 4, s.tot[i])) return false;
    for (int i = 0; i < 63; ++i) {
        uint8_t c = 0;
        if (!SafeRead(base + 0x10 + i, &c, 1) || c == 0) break;
        s.levelName[i] = (char)c;
    }
    s.levelName[63] = 0;
    s.pop = PopcountBits(base);
    for (int id = 206; id <= 234; ++id) {
        if (!BitSetAt(base, id)) continue;
        if (id == 219) s.dlc1BitR = 1;
        else ++s.dlc1BitsT;
    }
    for (int id = 235; id <= 255; ++id) {
        if (!BitSetAt(base, id)) continue;
        if (id == 235) s.dlc2BitR = 1;
        else ++s.dlc2BitsT;
    }
    InterlockedExchange(&g_uiBaseTreasures, (LONG)s.cnt[16]);
    InterlockedExchange(&g_uiBaseRelics, (LONG)s.cnt[32]);
    InterlockedExchange(&g_uiDlc1Treasures, (LONG)s.cnt[kCellDlc1Treasure]);
    InterlockedExchange(&g_uiDlc1Relic, (LONG)s.cnt[kCellDlc1Relic]);
    InterlockedExchange(&g_uiDlc2Treasures, (LONG)s.cnt[kCellDlc2Treasure]);
    InterlockedExchange(&g_uiDlc2Relic, (LONG)s.cnt[kCellDlc2Relic]);
    InterlockedExchange(&g_uiProgressValid, 1);
    return true;
}

static unsigned DoneMask(const ProgressSnap& s) {
    unsigned m = 0;
    for (int l = 0; l < 16; ++l) if (s.done[l]) m |= 1u << l;
    return m;
}
static unsigned HardMask(const ProgressSnap& s) {
    unsigned m = 0;
    for (int l = 0; l < 16; ++l) if (s.hard[l]) m |= 1u << l;
    return m;
}
static int LevelPrefix(const char* name) {
    if (!name || (name[0] != 'l' && name[0] != 'L') || name[1] < '1' || name[1] > '7' || name[2] != '_') return 0;
    return name[1] - '0';
}
// Prologue is the Croft Manor escape sequence (l3_bedroom_hall / l3_main_hall /
// l3_maitop / L3_main_bedroom) that occurs BEFORE the l1_* Mediterranean level.
// The later Croft Manor expedition chapter (id 42) reuses the same l3_* names
// (l3_caverns_start ... l3_main_bedroom -> l3_bedroom_hall -> l3_main_hall ->
// l4_trailstart), so the name alone cannot tell them apart.  This stateful
// context keeps the poller fallback aligned with the real chapter scripts:
// prologue-named l3 levels count as Prologue only while the main game has not
// started (no non-prologue level seen this session, no main chapter 40-46 in
// TruAchievements.state).  The native chapter finale scripts (v0.8.19 in-memory
// f16 un-gate) award the real ids at the exact in-game moment; the poller only
// remains as an idempotent fallback.
static bool g_prologueActive = false;
static bool g_mainGameSeen = false;
static bool IsPrologueLevel(const char* name) {
    if (LevelPrefix(name) != 3) return false;
    const char* s = name + 3;
    return _strnicmp(s, "main_bedroom", 12) == 0 ||
           _strnicmp(s, "bedroom_hall", 12) == 0 ||
           _strnicmp(s, "main_hall", 9) == 0 ||
           _strnicmp(s, "maitop", 6) == 0;
}
static int ChapterIdForPrefix(int prefix) {
    return 39 + prefix; // l1_* -> 40 ... l7_* -> 46
}
static bool HasPersistedMainChapters() {
    for (int c = 1; c <= 7; ++c) {
        int slot = AchievementSlot(ChapterIdForPrefix(c));
        if (slot >= 0 && InterlockedCompareExchange(&g_earnedPersisted[slot], 0, 0)) return true;
    }
    return false;
}
static bool InPrologueContext(const char* name) {
    return g_prologueActive && IsPrologueLevel(name);
}

static void ClearSeenId(int id) {
    int slot = AchievementSlot(id);
    if (slot < 0) return;
    // Never hide an achievement that is already in TruAchievements.state:
    // g_seen drives the panel's earned styling, and persisted earned state is
    // account-wide.  Only clear pending slots so they can announce when reached.
    if (InterlockedCompareExchange(&g_earnedPersisted[slot], 0, 0) == 0)
        InterlockedExchange(&g_seen[slot], 0);
}

// Mark chapters already completed for a baseline/loaded level name silently,
// and clear pending chapter slots so they can still announce when reached.
static void MarkLevelBaseline(const ProgressSnap& s, const char* why) {
    int p = LevelPrefix(s.levelName);
    if (p <= 0) return;
    char detail[256];
    if (IsPrologueLevel(s.levelName) && !g_mainGameSeen && !HasPersistedMainChapters())
        g_prologueActive = true;
    if (InPrologueContext(s.levelName)) {
        ClearSeenId(1);
        for (int c = 1; c <= 6; ++c) ClearSeenId(ChapterIdForPrefix(c));
        Log("poller: prologue baseline at level %s (%s): Prologue/chapters pending", s.levelName, why);
        return;
    }
    sprintf_s(detail, sizeof(detail), "baseline at level %s (%s)", s.levelName, why);
    MarkAchievement(1, "state-chapter-baseline", detail, true);
    for (int c = 1; c < p; ++c) {
        sprintf_s(detail, sizeof(detail), "baseline at level %s, chapter l%d complete (%s)",
            s.levelName, c, why);
        MarkAchievement(ChapterIdForPrefix(c), "state-chapter-baseline", detail, true);
    }
    for (int c = p; c <= 6; ++c) ClearSeenId(ChapterIdForPrefix(c));
    Log("poller: chapter baseline at level %s (%s): prefix l%d, %d chapter(s) complete, pending from id %d",
        s.levelName, why, p, p - 1, ChapterIdForPrefix(p));
}

static void AnnounceChapterTransition(const ProgressSnap& prev, const ProgressSnap& cur, bool prologueExit) {
    int p = LevelPrefix(prev.levelName);
    int q = LevelPrefix(cur.levelName);
    char detail[256];
    if (prologueExit && q >= 1 && !IsPrologueLevel(cur.levelName)) {
        sprintf_s(detail, sizeof(detail), "level %s -> %s", prev.levelName, cur.levelName);
        Announce("state-chapter", 1, detail);
        return;
    }
    if (p >= 1 && q == p + 1 && q <= 7) {
        int id = ChapterIdForPrefix(p);
        sprintf_s(detail, sizeof(detail), "level %s -> %s", prev.levelName, cur.levelName);
        Announce("state-chapter", id, detail);
    }
}

static void LogState(const char* tag, const ProgressSnap& s) {
    unsigned dm = DoneMask(s), hm = HardMask(s);
    uint32_t treasure = s.cnt[16], relic = s.cnt[32];
    Log("%s: obj=%#lx level=%d levelName='%s' flags=%#x levels=%lu doneMask=%#x hardMask=%#x pop=%lu treasure=%lu relic=%lu legacyDifficulty=%.2f (hardestConstant=%.2f, logged only)",
        tag, (unsigned long)s.obj, s.level, s.levelName, (unsigned)s.flags, (unsigned long)s.levelCount, dm, hm,
        (unsigned long)s.pop, (unsigned long)treasure, (unsigned long)relic, (double)s.difficulty, (double)s.hardDifficulty);
    Log("  typeTotal[16]: %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu",
        (unsigned long)s.tot[0], (unsigned long)s.tot[1], (unsigned long)s.tot[2], (unsigned long)s.tot[3],
        (unsigned long)s.tot[4], (unsigned long)s.tot[5], (unsigned long)s.tot[6], (unsigned long)s.tot[7],
        (unsigned long)s.tot[8], (unsigned long)s.tot[9], (unsigned long)s.tot[10], (unsigned long)s.tot[11],
        (unsigned long)s.tot[12], (unsigned long)s.tot[13], (unsigned long)s.tot[14], (unsigned long)s.tot[15]);
    Log("  dlc1: treasures=%lu/%lu relic=%lu/%lu | bitset treasures=%lu/28 relicBit=%lu",
        (unsigned long)s.cnt[kCellDlc1Treasure], (unsigned long)kDlc1TreasureTotal,
        (unsigned long)s.cnt[kCellDlc1Relic], (unsigned long)kDlc1RelicTotal,
        (unsigned long)s.dlc1BitsT, (unsigned long)s.dlc1BitR);
    Log("  dlc2: treasures=%lu/%lu relic=%lu/%lu | bitset treasures=%lu/20 relicBit=%lu",
        (unsigned long)s.cnt[kCellDlc2Treasure], (unsigned long)kDlc2TreasureTotal,
        (unsigned long)s.cnt[kCellDlc2Relic], (unsigned long)kDlc2RelicTotal,
        (unsigned long)s.dlc2BitsT, (unsigned long)s.dlc2BitR);
}

struct Threshold {
    uint32_t value;
    int id;
};

static const Threshold kTreasureThresholds[] = {
    { 10, 4 }, { 50, 5 }, { 100, 9 }, { 179, 10 }
};
static const Threshold kRelicThresholds[] = {
    { 1, 11 }, { 3, 12 }, { 6, 13 }
};

static void CrossThresholds(const Threshold* th, int n, uint32_t prev, uint32_t cur,
                            const char* source, const char* unit, uint32_t total, bool silentAll) {
    for (int i = 0; i < n; ++i) {
        if (prev < th[i].value && cur >= th[i].value) {
            char detail[128];
            sprintf_s(detail, sizeof(detail), "%s %lu/%lu", unit, (unsigned long)cur, (unsigned long)total);
            MarkAchievement(th[i].id, source, detail, silentAll);
        }
    }
}

static void MarkDlc1Silent(const ProgressSnap& s, const char* why) {
    char detail[256];
    if (s.cnt[kCellDlc1Relic] >= kDlc1RelicTotal) {
        sprintf_s(detail, sizeof(detail), "DLC1 relic already collected at baseline (%s), bitsetRelic=%lu",
            why, (unsigned long)s.dlc1BitR);
        MarkAchievement(49, "state-dlc1-relic-baseline", detail, true);
    }
    if (s.cnt[kCellDlc1Treasure] >= kDlc1TreasureTotal && s.cnt[kCellDlc1Relic] >= kDlc1RelicTotal) {
        sprintf_s(detail, sizeof(detail), "DLC1 all collectibles already met at baseline (%s): %lu/28 treasures, relic %lu/1, bitset %lu/28+%lu",
            why, (unsigned long)s.cnt[kCellDlc1Treasure], (unsigned long)s.cnt[kCellDlc1Relic],
            (unsigned long)s.dlc1BitsT, (unsigned long)s.dlc1BitR);
        MarkAchievement(48, "state-dlc1-collector-baseline", detail, true);
    }
}

// DLC2 collectibles need both the counter cell and the matching bitset bits
// (pickup 0x5db6a0 sets both; stray counter values in base saves have no bits).
static bool Dlc2TreasuresDone(const ProgressSnap& s) {
    return s.cnt[kCellDlc2Treasure] >= kDlc2TreasureTotal && s.dlc2BitsT >= kDlc2TreasureTotal;
}
static bool Dlc2RelicDone(const ProgressSnap& s) {
    return s.cnt[kCellDlc2Relic] >= kDlc2RelicTotal && s.dlc2BitR >= kDlc2RelicTotal;
}

static void MarkDlc2Silent(const ProgressSnap& s, const char* why) {
    char detail[256];
    bool t = Dlc2TreasuresDone(s);
    bool r = Dlc2RelicDone(s);
    if (t) {
        sprintf_s(detail, sizeof(detail), "DLC2 all 20 treasures already met at baseline (%s): cell %lu/%lu, bitset %lu/20",
            why, (unsigned long)s.cnt[kCellDlc2Treasure], (unsigned long)kDlc2TreasureTotal,
            (unsigned long)s.dlc2BitsT);
        MarkAchievement(50, "state-dlc2-treasure-baseline", detail, true);
    }
    if (r) {
        sprintf_s(detail, sizeof(detail), "DLC2 hidden relic already collected at baseline (%s): cell %lu/%lu, bitsetBit235=%lu",
            why, (unsigned long)s.cnt[kCellDlc2Relic], (unsigned long)kDlc2RelicTotal,
            (unsigned long)s.dlc2BitR);
        MarkAchievement(51, "state-dlc2-relic-baseline", detail, true);
    }
    if (t && r) {
        sprintf_s(detail, sizeof(detail), "DLC2 all collectibles already met at baseline (%s): %lu/20 treasures, relic %lu/1, bitset %lu/20+%lu",
            why, (unsigned long)s.cnt[kCellDlc2Treasure], (unsigned long)s.cnt[kCellDlc2Relic],
            (unsigned long)s.dlc2BitsT, (unsigned long)s.dlc2BitR);
        MarkAchievement(53, "state-dlc2-reward-hunter-baseline", detail, true);
    }
}

static void MarkSnapshotSilent(const ProgressSnap& s, const char* why) {
    CrossThresholds(kTreasureThresholds, 4, 0, s.cnt[16], "state-treasure", "treasures", 179, true);
    CrossThresholds(kRelicThresholds, 3, 0, s.cnt[32], "state-relic", "relics", 6, true);
    MarkDlc1Silent(s, why);
    MarkDlc2Silent(s, why);
    MarkLevelBaseline(s, why);
}

static void OnProgressChange(const ProgressSnap& prev, const ProgressSnap& cur) {
    if (cur.obj != prev.obj) {
        Log("poller: progress object changed %#lx -> %#lx", (unsigned long)prev.obj, (unsigned long)cur.obj);
        LogState("poller-baseline", cur);
        MarkSnapshotSilent(cur, "object-change");
        return;
    }
    int32_t dTreasure = (int32_t)cur.cnt[16] - (int32_t)prev.cnt[16];
    int32_t dRelic = (int32_t)cur.cnt[32] - (int32_t)prev.cnt[32];
    int32_t dDlc1T = (int32_t)cur.cnt[kCellDlc1Treasure] - (int32_t)prev.cnt[kCellDlc1Treasure];
    int32_t dDlc1R = (int32_t)cur.cnt[kCellDlc1Relic] - (int32_t)prev.cnt[kCellDlc1Relic];
    int32_t dDlc2T = (int32_t)cur.cnt[kCellDlc2Treasure] - (int32_t)prev.cnt[kCellDlc2Treasure];
    int32_t dDlc2R = (int32_t)cur.cnt[kCellDlc2Relic] - (int32_t)prev.cnt[kCellDlc2Relic];
    int32_t dPop = (int32_t)cur.pop - (int32_t)prev.pop;
    int32_t bulkScore = (dTreasure < 0 ? -dTreasure : dTreasure) +
                        (dRelic < 0 ? -dRelic : dRelic) +
                        (dDlc1T < 0 ? -dDlc1T : dDlc1T) +
                        (dDlc1R < 0 ? -dDlc1R : dDlc1R) +
                        (dDlc2T < 0 ? -dDlc2T : dDlc2T) +
                        (dDlc2R < 0 ? -dDlc2R : dDlc2R) +
                        (dPop < 0 ? -dPop : dPop);
    bool bulk = bulkScore > 4;

    if (cur.level != prev.level) {
        Log("poller: progress level word %d -> %d%s", prev.level, cur.level, bulk ? " (bulk change)" : "");
        if (g_chapterAdvance && !bulk && prev.level >= 0 && prev.level <= 6 && cur.level == prev.level + 1) {
            char detail[128];
            sprintf_s(detail, sizeof(detail), "level %d -> %d (EXPERIMENTAL heuristic, NOT state-verified)",
                prev.level, cur.level);
            Announce("level-advance-heuristic", kAchievementIdByIndex[prev.level], detail);
        }
    }
    if (strcmp(cur.levelName, prev.levelName) != 0) {
        Log("poller: levelName '%s' -> '%s'%s", prev.levelName, cur.levelName, bulk ? " (bulk change)" : "");
        bool endGame = !bulk && strcmp(prev.levelName, "l7_yggdrasil_end") == 0 &&
                       LevelPrefix(cur.levelName) == 1;
        bool curProName = IsPrologueLevel(cur.levelName);
        int ql = LevelPrefix(cur.levelName);
        bool prevProCtx = g_prologueActive && IsPrologueLevel(prev.levelName);
        if (curProName) {
            if (!g_mainGameSeen && !HasPersistedMainChapters()) g_prologueActive = true;
        } else if (ql >= 1) {
            g_mainGameSeen = true;
            g_prologueActive = false;
        } else if (!cur.levelName[0]) {
            // back to menu/loading: the next level decides the context afresh
            g_prologueActive = false;
            g_mainGameSeen = false;
        }
        bool curProCtx = g_prologueActive && curProName;
        bool prologueExit = prevProCtx && !curProName && ql >= 1;
        if (endGame) {
            char detail[256];
            sprintf_s(detail, sizeof(detail), "level %s -> %s (game completed / Treasure Hunt)",
                prev.levelName, cur.levelName);
            Announce("state-endgame", 46, detail);
            Log("poller: endgame transition %s -> %s; hardest-difficulty achievement (id 2) is decided only by the Arctic Sea finale script 18497 stickybool 0x12c check",
                prev.levelName, cur.levelName);
        } else if (curProCtx) {
            if (!prevProCtx) MarkLevelBaseline(cur, bulk ? "prologue-load" : "prologue-start");
        } else if (LevelPrefix(prev.levelName) == 0) {
            MarkLevelBaseline(cur, "initial-level");
        } else if (bulk) {
            MarkLevelBaseline(cur, "level-load");
        } else if (g_chapters) {
            int p = LevelPrefix(prev.levelName), q = ql;
            bool nextChapter = (p >= 1 && q == p + 1 && q <= 7);
            if (prologueExit || nextChapter) {
                AnnounceChapterTransition(prev, cur, prologueExit);
            } else if (p >= 1 && q >= 1 && q != p) {
                // Backward jump (loading an earlier save) or forward jump >1:
                // treat as a fresh baseline for the loaded chapter so pending
                // chapters can announce again when reached.
                MarkLevelBaseline(cur, q < p ? "level-back" : "level-jump");
            }
        }
    }
    for (int i = 0; i < 48; ++i) {
        if (cur.cnt[i] != prev.cnt[i]) {
            Log("poller: reward cell[%d] (kind=%d,type=%d): %lu -> %lu",
                i, i / 16, i % 16, (unsigned long)prev.cnt[i], (unsigned long)cur.cnt[i]);
        }
    }
    for (int t = 0; t < 16; ++t) {
        if (cur.tot[t] != prev.tot[t]) {
            Log("poller: reward typeTotal[%d]: %lu -> %lu", t, (unsigned long)prev.tot[t], (unsigned long)cur.tot[t]);
        }
    }
    if (cur.pop != prev.pop) {
        Log("poller: collectible bitset popcount %lu -> %lu", (unsigned long)prev.pop, (unsigned long)cur.pop);
    }

    CrossThresholds(kTreasureThresholds, 4, prev.cnt[16], cur.cnt[16],
                    bulk ? "state-treasure(load)" : "state-treasure", "treasures", 179, bulk);
    CrossThresholds(kRelicThresholds, 3, prev.cnt[32], cur.cnt[32],
                    bulk ? "state-relic(load)" : "state-relic", "relics", 6, bulk);

    // DLC1 "Beneath the Ashes": 28 regular treasures (cell 24) + 1 hidden relic
    // (cell 40).  The bitset values (ids 206..234, relic 219) are logged as a
    // cross-check; the counters are the same fields 0x5db6a0 increments.
    if (cur.dlc1BitsT != prev.dlc1BitsT || cur.dlc1BitR != prev.dlc1BitR ||
        dDlc1T != 0 || dDlc1R != 0) {
        Log("poller: dlc1 state treasures=%lu->%lu relic=%lu->%lu bitsetT=%lu->%lu bitsetR=%lu->%lu%s",
            (unsigned long)prev.cnt[kCellDlc1Treasure], (unsigned long)cur.cnt[kCellDlc1Treasure],
            (unsigned long)prev.cnt[kCellDlc1Relic], (unsigned long)cur.cnt[kCellDlc1Relic],
            (unsigned long)prev.dlc1BitsT, (unsigned long)cur.dlc1BitsT,
            (unsigned long)prev.dlc1BitR, (unsigned long)cur.dlc1BitR, bulk ? " (bulk)" : "");
    }
    if (prev.cnt[kCellDlc1Relic] < kDlc1RelicTotal && cur.cnt[kCellDlc1Relic] >= kDlc1RelicTotal) {
        char detail[256];
        sprintf_s(detail, sizeof(detail), "DLC1 hidden relic found (%lu/%lu, bitsetBit219=%lu)",
            (unsigned long)cur.cnt[kCellDlc1Relic], (unsigned long)kDlc1RelicTotal, (unsigned long)cur.dlc1BitR);
        MarkAchievement(49, bulk ? "state-dlc1-relic(load)" : "state-dlc1-relic", detail, bulk);
    }
    bool dlcAllPrev = prev.cnt[kCellDlc1Treasure] >= kDlc1TreasureTotal && prev.cnt[kCellDlc1Relic] >= kDlc1RelicTotal;
    bool dlcAllCur = cur.cnt[kCellDlc1Treasure] >= kDlc1TreasureTotal && cur.cnt[kCellDlc1Relic] >= kDlc1RelicTotal;
    if (!dlcAllPrev && dlcAllCur) {
        char detail[256];
        sprintf_s(detail, sizeof(detail), "DLC1 relic + all treasures (%lu/%lu, relic %lu/%lu, bitset %lu/28+%lu)",
            (unsigned long)cur.cnt[kCellDlc1Treasure], (unsigned long)kDlc1TreasureTotal,
            (unsigned long)cur.cnt[kCellDlc1Relic], (unsigned long)kDlc1RelicTotal,
            (unsigned long)cur.dlc1BitsT, (unsigned long)cur.dlc1BitR);
        MarkAchievement(48, bulk ? "state-dlc1-collector(load)" : "state-dlc1-collector", detail, bulk);
    }

    // DLC2 "Lara's Shadow": 20 regular treasures (cell 25, bitset 236..255) +
    // 1 hidden relic (cell 41, bitset 235).  Both counter and bitset evidence
    // are required (see Dlc2TreasuresDone / Dlc2RelicDone).
    if (cur.dlc2BitsT != prev.dlc2BitsT || cur.dlc2BitR != prev.dlc2BitR ||
        dDlc2T != 0 || dDlc2R != 0) {
        Log("poller: dlc2 state treasures=%lu->%lu relic=%lu->%lu bitsetT=%lu->%lu bitsetR=%lu->%lu%s",
            (unsigned long)prev.cnt[kCellDlc2Treasure], (unsigned long)cur.cnt[kCellDlc2Treasure],
            (unsigned long)prev.cnt[kCellDlc2Relic], (unsigned long)cur.cnt[kCellDlc2Relic],
            (unsigned long)prev.dlc2BitsT, (unsigned long)cur.dlc2BitsT,
            (unsigned long)prev.dlc2BitR, (unsigned long)cur.dlc2BitR, bulk ? " (bulk)" : "");
    }
    bool dlc2TPrev = Dlc2TreasuresDone(prev), dlc2TCur = Dlc2TreasuresDone(cur);
    bool dlc2RPrev = Dlc2RelicDone(prev), dlc2RCur = Dlc2RelicDone(cur);
    if (!dlc2TPrev && dlc2TCur) {
        char detail[256];
        sprintf_s(detail, sizeof(detail), "DLC2 all treasures (%lu/%lu, bitset %lu/20)",
            (unsigned long)cur.cnt[kCellDlc2Treasure], (unsigned long)kDlc2TreasureTotal,
            (unsigned long)cur.dlc2BitsT);
        MarkAchievement(50, bulk ? "state-dlc2-treasure(load)" : "state-dlc2-treasure", detail, bulk);
    }
    if (!dlc2RPrev && dlc2RCur) {
        char detail[256];
        sprintf_s(detail, sizeof(detail), "DLC2 hidden relic found (%lu/%lu, bitsetBit235=%lu)",
            (unsigned long)cur.cnt[kCellDlc2Relic], (unsigned long)kDlc2RelicTotal,
            (unsigned long)cur.dlc2BitR);
        MarkAchievement(51, bulk ? "state-dlc2-relic(load)" : "state-dlc2-relic", detail, bulk);
    }
    if (!(dlc2TPrev && dlc2RPrev) && (dlc2TCur && dlc2RCur)) {
        char detail[256];
        sprintf_s(detail, sizeof(detail), "DLC2 relic + all treasures (%lu/%lu, relic %lu/%lu, bitset %lu/20+%lu)",
            (unsigned long)cur.cnt[kCellDlc2Treasure], (unsigned long)kDlc2TreasureTotal,
            (unsigned long)cur.cnt[kCellDlc2Relic], (unsigned long)kDlc2RelicTotal,
            (unsigned long)cur.dlc2BitsT, (unsigned long)cur.dlc2BitR);
        MarkAchievement(53, bulk ? "state-dlc2-reward-hunter(load)" : "state-dlc2-reward-hunter", detail, bulk);
    }

    unsigned dmPrev = DoneMask(prev), dmCur = DoneMask(cur);
    if (cur.flags != prev.flags) {
        Log("poller: progress flags %#x -> %#x", (unsigned)prev.flags, (unsigned)cur.flags);
    }
    if (dmPrev != dmCur) {
        Log("poller: doneMask %#x -> %#x (levels=%lu) hardMask %#x -> %#x (logged only, not announced)",
            dmPrev, dmCur, (unsigned long)cur.levelCount, HardMask(prev), HardMask(cur));
    }
    unsigned hmPrev = HardMask(prev), hmCur = HardMask(cur);
    if (hmPrev != hmCur) {
        Log("poller: hardMask %#x -> %#x (logged only, not announced)", hmPrev, hmCur);
    }
    LogState("poller-state", cur);
}

// ==================== SCRIPT SCAN WORKER (v0.8.35, unified v0.8.37) ====================
// Whole-process memory scans must not run on the progress poller thread.  The
// poller publishes the latest snapshot's object/level under a lock; this thread
// runs one unified pass for all enabled families per cycle.  The generation
// increments only when the published object/level actually changes, so a pass
// that finishes after a level/obj change is discarded without patching and is
// retried immediately with the fresh snapshot.
static DWORD g_scanInputObj = 0;
static char g_scanInputLevel[64] = {0};
static bool g_scanInputValid = false;

static void PublishScanInput(DWORD obj, const char* levelName) {
    if (!g_scanInputLockInit) return;
    if (!levelName) levelName = "";
    EnterCriticalSection(&g_scanInputLock);
    bool changed = !g_scanInputValid || g_scanInputObj != obj ||
                   strcmp(g_scanInputLevel, levelName) != 0;
    g_scanInputObj = obj;
    strcpy_s(g_scanInputLevel, sizeof(g_scanInputLevel), levelName);
    g_scanInputValid = true;
    if (changed) InterlockedIncrement(&g_scanInputGen);
    LeaveCriticalSection(&g_scanInputLock);
}

static bool GetScanInputSnapshot(DWORD* obj, char* levelName, size_t cap, LONG* gen) {
    if (!g_scanInputLockInit || !obj || !levelName || cap == 0) return false;
    EnterCriticalSection(&g_scanInputLock);
    bool valid = g_scanInputValid;
    if (valid) {
        *obj = g_scanInputObj;
        strcpy_s(levelName, cap, g_scanInputLevel);
        if (gen) *gen = InterlockedCompareExchange(&g_scanInputGen, 0, 0);
    } else {
        levelName[0] = 0;
        if (gen) *gen = 0;
    }
    LeaveCriticalSection(&g_scanInputLock);
    return valid;
}

static bool GetScanInput(DWORD* obj, char* levelName, size_t cap) {
    return GetScanInputSnapshot(obj, levelName, cap, nullptr);
}

static DWORD WINAPI ScriptScanThread(LPVOID) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    // The per-family Update* entry points and the 3-argument GetScanInput
    // remain available to the offline test build (which includes this file);
    // reference them here so release builds with /W4 /WX do not drop them as
    // unused static functions.  The game worker itself uses the unified pass.
    (void)&UpdateHintTargets;
    (void)&UpdateSpeedRunTargets;
    (void)&UpdateSpeedDemonTargets;
    (void)&UpdateSwanTargets;
    (void)&UpdateChapterTargets;
    (void)&GetScanInput;
    for (;;) {
        Sleep(250);
        DWORD obj = 0;
        char levelName[64] = {0};
        LONG gen = 0;
        if (!GetScanInputSnapshot(&obj, levelName, sizeof(levelName), &gen)) continue;
        for (;;) {
            int rc = RunScriptScanCycle(SCRIPT_FAM_ALL, obj, levelName, gen, true);
            if (rc != SCRIPT_SCAN_STALE) break;
            if (!GetScanInputSnapshot(&obj, levelName, sizeof(levelName), &gen)) break;
        }
    }
}

// ==================== INIT THREAD ====================
static void LogSupportSummary() {
    Log("state-detected achievements: treasures 4/5/9/10 (cell kind1,type0), "
        "relics 11/12/13 (cell kind2,type0), Prologue+chapters 1/40-46 via in-memory f16 un-gate of the chapter finale scripts (native-call-chapter) + stateful poller fallback (Chapters=%s), "
        "hardest-difficulty achievement 2 via the Arctic finale script 18497 stickybool 0x12c check (native-call-chapter), "
        "DLC1 49 (relic cell kind2,type8) and 48 (28 treasures cell kind1,type8 + relic), "
        "DLC1 47 on BinkOpen(credits_DLC1), "
        "DLC2 51 (relic cell kind2,type9 + bitset 235), 50 (20 treasures cell kind1,type9 + bitset 236..255), "
        "53 (both), DLC2 54 on BinkOpen(credits_DLC2) (IAT hook=%ld), "
        "DLC2 57 on script 23101 hint_11 op65 popup (VM hook=%ld; hint_12 PC proxy=%s); "
        "DLC2 55/56 in-memory f16 un-gate + op66 print call (op66 hook=%ld, Dlc2SpeedRun=%d); "
        "Base Speed Demons 23/24/25/27 in-memory f16 un-gate + native-call (BaseSpeedDemon=%d); "
        "Swan Diver 14/17/18 in-memory f16 un-gate + script5 count/native-call (SwanDiver=%d); "
        "Combat 28/29/30/31/37/38 proxy (CombatProxy=%d); Climber 21/22 chimney-jump probe/proxy (ClimberProxy=%d); "
        "optional level-advance heuristic=%s (EXPERIMENTAL, not state-verified); "
        "overlay hook=%ld (panel key=0x%02X, toast=%d), persist=%d",
        g_chapters ? "on" : "off", (long)InterlockedCompareExchange(&g_binkHookInstalled, 0, 0),
        (long)InterlockedCompareExchange(&g_op65HookInstalled, 0, 0), g_dlc2HintProxy ? "on" : "off",
        (long)InterlockedCompareExchange(&g_op66HookInstalled, 0, 0), g_srMode, g_sdMode, g_swMode,
        g_combatProxy, g_climbProxy, g_chapterAdvance ? "ON" : "off", (long)InterlockedCompareExchange(&g_overlayHookInstalled, 0, 0),
        g_overlayToggleVk, g_toastEnabled ? 1 : 0, g_persistEnabled ? 1 : 0);
    Log("not state-detected (native hook only; no state claim): 21,22,28,29,30,31,37,38,"
        "23,24,25,27 (unless BaseSpeedDemon=2), 14,17,18 (unless SwanDiver=2), 55,56 (unless Dlc2SpeedRun=2); done/hard/flags are logged only");
}

DWORD WINAPI InitThread(LPVOID) {
    if (InterlockedExchange(&g_initDone, 1)) {
        Log("TruAchievements: InitThread already run, skipping duplicate initialization");
        return 0;
    }
    Sleep(10);
    HMODULE self = GetModuleHandleA("TruAchievements.asi");
    if (!self) self = GetModuleHandleA(nullptr);
    DWORD size = GetModuleFileNameA(self, g_logPath, MAX_PATH);
    if (size == 0 || size >= MAX_PATH) return 0;
    strcpy(g_iniPath, g_logPath);
    char* dot = strrchr(g_logPath, '.');
    if (dot) strcpy(dot, ".log"); else strcat(g_logPath, ".log");
    dot = strrchr(g_iniPath, '.');
    if (dot) strcpy(dot, ".ini"); else strcat(g_iniPath, ".ini");

    g_enabled = ReadIniBool("Achievements", "Enabled", false) ? 1 : 0;
    Log("TruAchievements 0.8.37 init. Enabled=%ld", (long)g_enabled);
    if (!g_enabled) { Log("disabled in ini"); return 0; }

    InitializeCriticalSection(&g_stateLock);
    g_stateLockInit = true;
    InitializeCriticalSection(&g_toastLock);
    g_toastLockInit = true;
    InitializeCriticalSection(&g_toastSoundLock);
    g_toastSoundLockInit = true;
    InitializeCriticalSection(&g_vtLock);
    g_vtLockInit = true;
    InitializeCriticalSection(&g_scanInputLock);
    g_scanInputLockInit = true;
    BuildStatePath();
    g_persistEnabled = ReadIniBool("Achievements", "Persist", true);
    g_overlayEnabled = ReadIniBool("Overlay", "Enabled", true);
    g_toastEnabled = ReadIniBool("Overlay", "Toast", true);
    g_toastSoundEnabled = ReadIniBool("Overlay", "ToastSound", true);
    g_toastMs = ReadIniInt("Overlay", "ToastMs", 8000);
    if (g_toastMs < 1500) g_toastMs = 1500;
    if (g_toastMs > 30000) g_toastMs = 30000;
    g_padComboEnabled = ReadIniBool("Overlay", "PadCombo", true);
    g_overlayStartOpen = ReadIniBool("Overlay", "StartOpen", false);
    if (g_overlayStartOpen) g_menuOpen = true;
    g_menuTab = ReadIniInt("Overlay", "StartTab", 0);
    if (g_menuTab < 0 || g_menuTab > 2) g_menuTab = 0;
    g_overlayToggleVk = ReadIniInt("Overlay", "ToggleKey", VK_F1);
    if (g_overlayToggleVk < 1 || g_overlayToggleVk > 0xFE) g_overlayToggleVk = VK_F1;
    GetPrivateProfileStringA("Overlay", "XboxTU", "", g_xboxTuPath, (DWORD)sizeof(g_xboxTuPath), g_iniPath);
    GetPrivateProfileStringA("Overlay", "IconDir", "", g_iconDir, (DWORD)sizeof(g_iconDir), g_iniPath);
    char toastSoundFileRaw[MAX_PATH] = {0};
    GetPrivateProfileStringA("Overlay", "ToastSoundFile", "", toastSoundFileRaw,
                             (DWORD)sizeof(toastSoundFileRaw), g_iniPath);
    CleanToastSoundFileSetting(toastSoundFileRaw, g_toastSoundFile, sizeof(g_toastSoundFile));
    Log("overlay config: Enabled=%d Toast=%d ToastSound=%d ToastSoundFile=%s ToastMs=%d ToggleKey=0x%02X PadCombo=%d StartOpen=%d Persist=%d XboxTU=%s IconDir=%s state=%s",
        g_overlayEnabled ? 1 : 0, g_toastEnabled ? 1 : 0, g_toastSoundEnabled ? 1 : 0,
        g_toastSoundFile[0] ? g_toastSoundFile : "(game chime)", g_toastMs, g_overlayToggleVk, g_padComboEnabled ? 1 : 0,
        g_overlayStartOpen ? 1 : 0, g_persistEnabled ? 1 : 0,
        g_xboxTuPath[0] ? g_xboxTuPath : "(auto)", g_iconDir[0] ? g_iconDir : "(auto)", g_statePath);
    LoadRuntimeAchievementMetadata();
    if (g_persistEnabled) LoadState();

    HMODULE exe = GetModuleHandleA(nullptr);
    Log("exe base=%p", (void*)exe);
    if (InstallBinkOpenHook()) g_binkHookInstalled = 1;
    if (g_overlayEnabled) {
        if (InstallOverlayHook()) {
            InterlockedExchange(&g_overlayHookInstalled, 1);
            if (!InstallInputBlockHook())
                Log("WARNING: input block hook not installed (panel may not stop game input)");
        } else {
            Log("ERROR: overlay hook not installed");
        }
    } else {
        Log("overlay disabled in ini");
    }

    // Map: 21 native indices -> official ids.
    Log("verified native index -> achievement mapping (Xbox 360 TU stubs stride 0x68):");
    for (int i = 0; i < 21; ++i) {
        int aid = kAchievementIdByIndex[i];
        const AchInfo* a = FindAchievement(aid);
        Log("  index %2d -> id %2d  %-32s %3d GS  [%s]",
            i, aid, a ? AchNameById(aid) : "?", a ? AchScoreById(aid) : 0, a ? a->pack : "?");
    }
    g_chapters = ReadIniBool("Achievements", "Chapters", true);
    g_chapterAdvance = ReadIniBool("Achievements", "ChapterAdvance", false);
    Log("Chapters 1/40-46 config: Chapters=%d (%s; chapter finale script f16 guards un-gated in memory)",
        g_chapters ? 1 : 0, g_chapters ? "on" : "off");
    g_dlc2HintProxy = ReadIniBool("Achievements", "Dlc2HintProxy", false) ? 1 : 0;
    g_srMode = ReadIniInt("Achievements", "Dlc2SpeedRun", 2);
    if (g_srMode < 0 || g_srMode > 2) g_srMode = 0;
    Log("DLC2 speedrun 55/56 config: Dlc2SpeedRun=%d (%s)", g_srMode,
        g_srMode >= 2 ? "live award" : (g_srMode == 1 ? "probe/dry-run (log only, no award)" : "off"));
    g_sdMode = ReadIniInt("Achievements", "BaseSpeedDemon", 2);
    if (g_sdMode < 0 || g_sdMode > 2) g_sdMode = 0;
    Log("Base Speed Demon 23/24/25/27 config: BaseSpeedDemon=%d (%s)", g_sdMode,
        g_sdMode >= 2 ? "live award" : (g_sdMode == 1 ? "probe/dry-run (log only, no award)" : "off"));
    g_swMode = ReadIniInt("Achievements", "SwanDiver", 0);
    if (g_swMode < 0 || g_swMode > 2) g_swMode = 0;
    g_swProxy = ReadIniInt("Achievements", "SwanDiverProxy", 0) ? 1 : 0;
    Log("Swan Diver 14/17/18 config: SwanDiver=%d (%s), SwanDiverProxy=%d (%s)", g_swMode,
        g_swMode >= 2 ? "live award" : (g_swMode == 1 ? "probe/dry-run (log only, no award)" : "off"),
        g_swProxy, g_swProxy ? "ON: verified-spot count, engine diving check kept (PC proxy)" : "off");
    if (g_swMode > 0) LoadSwanMask();
    g_combatProxy = ReadIniInt("Achievements", "CombatProxy", 2);
    if (g_combatProxy < 0 || g_combatProxy > 2) g_combatProxy = 0;
    g_climbProxy = ReadIniInt("Achievements", "ClimberProxy", 2);
    if (g_climbProxy < 0 || g_climbProxy > 2) g_climbProxy = 0;
    Log("Combat 28/29/30/31/37/38 config: CombatProxy=%d (%s)", g_combatProxy,
        g_combatProxy >= 2 ? "live award" : (g_combatProxy == 1 ? "probe/dry-run (log only, no award)" : "off"));
    Log("Climber 21/22 config: ClimberProxy=%d (%s)", g_climbProxy,
        g_climbProxy >= 2 ? "live award" : (g_climbProxy == 1 ? "probe/dry-run (log only, no award)" : "off"));
    if (g_combatProxy > 0) {
        LoadCombatSidecar();
        int seedIds[6];
        int nSeed = CombatProxySeedAwards(&g_combat, seedIds, 6);
        if (nSeed > 0) {
            if (g_combatProxy >= 2) {
                for (int k = 0; k < nSeed; ++k) {
                    char sd[256];
                    sprintf_s(sd, sizeof(sd), "combat sidecar prior verified kills (weapons=%d/10 grenadierDone=%d roadkill=%d/5)",
                        g_combat.weapons, g_combat.grenadierDone, g_combat.roadkill);
                    MarkAchievement(seedIds[k], "state-combat-proxy-count", sd, false);
                }
            } else {
                Log("combat proxy: DRY-RUN sidecar thresholds already met (%d id(s); first=%d)", nSeed, seedIds[0]);
            }
        }
    }
    if (g_chapterAdvance) Log("WARNING: ChapterAdvance heuristic is enabled (experimental, not state-verified)");
    LogSupportSummary();

    if (InstallRegisterHook()) g_hookInstalled = 1;
    else Log("ERROR: register hook not installed");
    if (!InstallOp65Hook()) Log("WARNING: op65 hook not installed (DLC2 57 hint detection disabled)");
    if (!InstallOp66Hook()) Log("WARNING: op66 hook not installed (DLC2 55/56 speedrun detection disabled)");
    if (!InstallOp0cHook()) Log("WARNING: op0c hook not installed (Swan op0c diagnostic disabled)");
    if (g_combatProxy > 0) {
        if (!InstallCombatProbeHook()) Log("WARNING: combat hook not installed (0x63aaa0/0x63ab6b prologue mismatch)");
    }
    if (g_climbProxy > 0) {
        if (!InstallClimberHooks()) Log("WARNING: climber hooks not installed (0x75e350/0x75e37f/0x75e390 prologue mismatch)");
    }

    Sleep(3000);
    Log("status: regSeen=%ld regOther=%ld calls=%ld",
        (long)g_regSeen, (long)g_regOther, (long)g_calls);

    // Read-only progress poller (disable with [Achievements] Poll=0).
    if (!ReadIniBool("Achievements", "Poll", true)) {
        Log("poller disabled in ini");
        return 0;
    }
    Log("poller: starting (250 ms, read-only); script scans on worker thread (unified single-pass, generation-checked)");
    HANDLE scanThread = CreateThread(nullptr, 0, ScriptScanThread, nullptr, 0, nullptr);
    if (scanThread) CloseHandle(scanThread);
    else Log("WARNING: script scan thread not created (in-memory script scans disabled)");
    ProgressSnap prev;
    memset(&prev, 0, sizeof(prev));
    bool havePrev = false;
    for (;;) {
        Sleep(250);
        ProgressSnap cur;
        if (!TakeSnapshot(cur)) continue;
        PublishScanInput(cur.obj, cur.levelName);
        if (!havePrev) {
            Log("poller: baseline obj=%#lx", (unsigned long)cur.obj);
            LogState("poller-baseline", cur);
            MarkSnapshotSilent(cur, "startup");
            prev = cur;
            havePrev = true;
        } else {
            bool changed = (cur.obj != prev.obj) || (cur.level != prev.level) ||
                           (cur.flags != prev.flags) ||
                           (cur.levelCount != prev.levelCount) || (cur.pop != prev.pop);
            if (!changed) {
                if (memcmp(cur.done, prev.done, sizeof(cur.done)) != 0) changed = true;
                else if (memcmp(cur.hard, prev.hard, sizeof(cur.hard)) != 0) changed = true;
                else if (memcmp(cur.cnt, prev.cnt, sizeof(cur.cnt)) != 0) changed = true;
                else if (memcmp(cur.tot, prev.tot, sizeof(cur.tot)) != 0) changed = true;
                else if (strcmp(cur.levelName, prev.levelName) != 0) changed = true;
            }
            if (changed) {
                OnProgressChange(prev, cur);
                prev = cur;
            }
        }
    }
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        HANDLE th = CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr);
        if (th) CloseHandle(th);
    }
    return TRUE;
}
