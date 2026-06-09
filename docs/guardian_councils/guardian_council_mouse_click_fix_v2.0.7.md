# Guardian Council — Mouse Click Fix (Real Root Cause) — v2.0.7

**Convened:** 2026-06-07
**Subject:** Left/right click still dead at v2.0.6 despite the v0.5.16 "resolved" latch fix; user still driving on F9/F10 virtual clicks. Cursor *moves* (position works), but button presses never register.

## Five Guardians

### 1. Architect — "Pull the input stack into input.c"
Re-proposes the deferred refactor: a real per-device input state machine. Correct long-term, still too heavy to land on top of a live regression. Defer (tracked).

### 2. Sentinel — "Minimal change to the packet filter"
Notes the bug is one line in `ps2_poll`: `if(d==0xFA||d==0xAA||d==0x00)continue;` drops *any* zero byte from the aux stream. Fix only what's broken.

### 3. Scholar — "Root cause: zero-delta bytes are dropped"
A PS/2 mouse packet is `[flags|buttons, dx, dy]`. A **click without moving** sends `[0x08|buttons, 0x00, 0x00]`. The old filter `continue`s on both `0x00` delta bytes, so `ps2_cycle` never reaches 3, the `ps2_cycle==3` commit block never runs, and `ps2_btn` (hence `c->ml/c->mr`) never updates. Same filter also `continue`s on `0xFA`/`0xAA` *mid-packet*, desyncing whenever a delta equals those. Fix: filter **only on byte 0**, require the always-set sync bit `0x08`, and store delta bytes unconditionally.

### 4. Engineer — "Buttons ride PS/2 in both VMs"
Both VirtualBox and QEMU emulate a PS/2 aux mouse; VBox absolute mode supplies *position* via VMMDev but buttons still arrive as PS/2 packets. So Scholar's fix restores clicks in both without VM-config changes. Existing `abs_btn_latch` OR-merge stays as a secondary source.

### 5. Pathfinder — "Confirm with the serial trace already in place"
The 60-frame serial line prints `aux=`/`pkt=`/`ml=`/`mr=`. After the fix, `pkt=` must increment on a click-without-move. One `-serial stdio` boot proves it.

## Vote
- **Scholar (root-cause: byte-0-only filter + sync bit + unconditional deltas)** — 4 (Architect, Sentinel, Scholar, Pathfinder)
- Engineer concurs as verification path.

## Resolution
Ship Scholar's two-part edit to `ps2_poll`. Keep the `abs_btn_latch` OR-merge (now that `ps2_btn` actually updates). Retain F9/F10 as a diagnostic. The v0.5.16 latch fix addressed AbsolutePointer-only and never touched the PS/2 packet path — that is why clicks remained dead. Confirm via serial that `pkt=` climbs on click.
