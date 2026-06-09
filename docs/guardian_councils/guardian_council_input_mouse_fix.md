# Guardian Council — Input Mouse Fix + VM Resolution (v0.5.16)

**Convened:** 2026-04-17
**Subject:** VirtualBox mouse clicks fail; QEMU input totally dead; both VMs stuck at 1024×768.

## Five Guardians

### 1. Architect — "Re-partition the input stack"
Proposed pulling `poll_mouse` out of `efi_main.c` into a new `src/kernel/input.c` with a small state machine per device class (PS/2, USB tablet, VMMDev, SimplePointer). Buttons, position, scroll each tracked as a latched channel with a source priority. Clean for the long term but scope-heavy — a whole refactor on top of a live bug.

### 2. Sentinel — "Minimum-change bug fix"
Proposed a single-line change: replace `c->ml|=...` with `c->ml=...` inside the `if(s==EFI_SUCCESS)` branch and call it done. Rejected: this breaks the PS/2 and virtual-click contributions when Abs succeeds, making the F9/F10 fallback and physical PS/2 packets inert whenever AbsolutePointer ever returns EFI_SUCCESS.

### 3. Scholar — "Latch state per source, OR at the end"
Proposed keeping each input source's button state in its own persistent variable (`ps2_btn`, `abs_btn_latch`, future `sp_btn_latch`), updating only when the source reports fresh data, and computing `c->ml/c->mr` once at the end as the OR of all sources. Handles EFI_NOT_READY correctly; preserves PS/2 and virtual-click contributions; minimal invasive diff.

### 4. Engineer — "VM config first"
Argued the QEMU zero-input failure and both VMs' low resolution are infrastructure problems, not code problems. Dropping `virtio-tablet-pci` removes a shadowing handle in `init_abs_pointer`; `-device VGA,edid=on,xres=...` and VBox `EfiGraphicsResolution` extradata are the canonical fixes. No kernel changes needed for those two symptoms.

### 5. Pathfinder — "Instrument before touching"
Proposed adding more `dbg_*` counters to confirm the hypothesis (e.g., count EFI_NOT_READY returns from `gAbs->get_state` between user clicks) before editing. Good rigor, but the evidence (architecture-map's own Known Bug #1, the current code path, and the EFI spec on `get_state` semantics) is strong enough that instrumentation is overkill for a first pass.

## Vote
- **Scholar (latch + OR-at-end)** — 3 votes (Architect, Scholar, Pathfinder conceding)
- **Engineer (VM config)** — 2 votes (Engineer, Sentinel)

## Resolution
**Majority carries with a merge:** ship Scholar's latch-and-OR code change *and* Engineer's VM config fixes in the same release. They address distinct symptoms (VBox clicks vs QEMU input + both-VM resolution) and don't conflict. Architect's full input-stack refactor is deferred — the bug is contained, and a 5764-line `efi_main.c` split-up is tracked as future work (polish phase, post-M6).

## Ordered Fix Plan
1. Add `abs_btn_latch` static in efi_main.c input state block.
2. Rewrite `poll_mouse` so AbsolutePointer updates the latch on EFI_SUCCESS only; compute `c->ml/c->mr` from `(ps2_btn | abs_btn_latch)` once after all source reads.
3. Update `run_vm.bat`: drop virtio-tablet, add EDID-aware VGA device at 1440×900 with 32MB vgamem, add usb-kbd.
4. Update `setup_vbox.bat` + `run_vbox.bat`: set `VBoxInternal2/EfiGraphicsResolution=1440x900`.
5. Backup pre-change files at v0.5.16 tag.
6. Update architecture-map (clear Known Bug #1), changelog.
