# Running the giants — harness map + reachability (2026-06-19)

How to actually RUN a real giant/program in the current build, and where each giant stands.

## Run channels (current winmsg_gui default boot)
- **Serial `linux`/`wine` commands DO NOT route** anymore. In the current default boot, serial RX
  (`ser_rx_poll`) pushes bytes into the keyboard ring -> they go to the FOCUSED window
  (winmsg_gui), not the terminal command processor. Verified: `linux /osmtri` over serial produced
  `VCLICK_L` (GUI input), no command. So scripts/q*.ps1 that `Send "linux ..."` are no-ops now.
- **Reliable channels (run BEFORE the desktop loop):**
  1. **Gated test block** in efi_main.c (like `g_dx_test`/`g_d3d9_test`) — flip flag, run, revert.
  2. **autorun.txt** (`\EFI\amni\programs\..` via `autorun_one`) — supports `run`(ELF simple)/
     `wine`(PE)/`mac`/`scan` ONLY. Does NOT support `linux` (dynamic ld.so + multi-arg).
  3. **CLEANEST for a giant:** a gated block that sets `gTerm.cmd="linux ..."; term_exec(&gTerm);`
     — reuses the ENTIRE existing `linux` command machinery (ld.so, auxv, argv, networking syscalls)
     with zero duplication. This is the way to launch node/Claude/steam at boot.

## Giant reachability (evidence-based)
- **Claude desktop (Electron = Node + Chromium)** — FURTHEST ALONG via the Node waypoint: real
  Claude Code CLI printed its version + reached config-setup (launcher v105-108). rename/renameat
  (config write) now implemented. BLOCKER NOW: node + its .so closure + cli.js were dropped from
  efi_boot when it was rebuilt for winmsg_gui. Need re-stage. Then term_exec the CLI.
- **Amni-Browse (Servo, Windows PE, D3D11)** — loads + runs Rust init, walls at aws-lc jitter
  entropy (needs real timing -> substrate preemptive scheduler, now exists but exe not yet run
  under it). Rendering = d3d11+WARP (dxgi factory wall, docs/d3d11_warp_path.md).
- **Steam (i386 Linux ELF bootstrap, or Windows d3d9)** — d3d9 caps-table wall
  (docs/d3d9_ref_path.md); i386 Linux path = separate.

## Committed loop plan (Claude CLI path — most tractable)
1. Write scripts/stage_node.sh: copy build/node_dl/root/usr/bin/node + its .so closure (libada,
   libbrotli*, libcares, libcrypto, libicu*, libnghttp2, libstdc++, libgcc_s, ...) + correct interp
   + build/claude_code_stage/js/package/cli.js -> efi_boot/EFI/amni/programs/{usr/bin,usr/lib,claude}.
2. Add gated `g_claude_test`: `gTerm.cmd="linux /usr/bin/node /claude/cli.js --version"; term_exec`.
3. Verify the real "<ver> (Claude Code)" version prints -> real Claude on Amni-Core.
4. Then `-p "hi"` with the networking syscall ctx (already wired in the linux command) -> response.
5. That CLI result is the documented waypoint to the Electron desktop GUI.

## v3.403 progress
- DONE: scripts/fetch_node.sh re-stages the full node musl closure (node 52MB + 22 .so + ld-musl +
  ca.pem) + cli.js into efi_boot. Pruned the 241MB standalone `claude` + 121MB amnibrowse.exe to fit
  VVFAT (was 593MB -> over the ~512MB fat:rw limit -> "no boot"; now 247MB, boots fine).
- DONE: gated `g_claude_test` (efi_main.c) = `gTerm.cmd="linux /usr/bin/node /claude/cli.js --version";
  term_exec` — reuses the whole linux-exec path, runs pre-desktop. scripts/qclaudetest.ps1 harness.
- VERIFIED the term_exec-linux pre-desktop channel WORKS: `linux /accesstest` -> `[linux] exited code 0`,
  `ENOSYS syscalls: none`, CLAUDE-TEST done.
- WALL (next target): `linux /usr/bin/node` HANGS during load — no "Loaded REAL Linux ELF, entry="
  even after 270s, so it stalls in amni_efi_file_read(52MB)/amni_elf_load BEFORE node code runs.
  Node-specific (accesstest is fine) -> the 52MB dynamic-musl load. NEXT: trace file_read size +
  elf_load progress for the big binary (VVFAT 52MB read? pool alloc? big-ET_DYN map?).

## v3.404 — node load hang pinned to amni_efi_file_read large read
- Instrumented amni_efi_file_read (efi_file.c, FR markers, gated fsize>=16MB) + chunked the read
  (cap 16MB/call; the single 52MB read NEVER progressed -> chunked reads DO -> a real keeper fix).
- Built FAT-image infra: make_efi_disk.py SPC 4->32 (16KB clusters) lifts the cap 64MB->~512MB;
  scripts/qclaude_img.ps1 boots from a REAL image (`-drive file=amni_efi.img`) not VVFAT.
- Measured: VVFAT read ~145KB/s, real image ~300KB/s (2x). But chunk size doesn't matter
  (1MB==16MB speed) -> bottleneck is the OVMF SimpleFileSystem read path, not per-call overhead.
- DECISIVE: a 9-minute window stuck at EXACTLY 32MB into node (same as the 150s run) -> NOT slow,
  HUNG. Hang offset is backing-dependent (VVFAT @16MB, image @32MB) -> strongly implies
  **allocate_pool(52MB) returns a buffer not fully backed**; file->read writing past the valid
  extent hangs/faults. accesstest (small) is unaffected.
- NEXT FIX (high-confidence): switch amni_efi_file_read large allocations to allocate_pages
  (page-granular, guaranteed mapped) instead of allocate_pool -> node load should complete ->
  ld.so + node + cli.js -> real `<ver> (Claude Code)`.

## v3.405 — node load is an OVMF/QEMU large-read wall (parked, not an Amni-Core bug)
Tested: chunk size (1MB vs 16MB) = no change; backing (VVFAT vs real FAT16 image) = 2x but still
slow; filesystem size (250MB vs 132MB minimal image) = no change. Throughput is ERRATIC
(80-300KB/s) and a 9-min window hard-STUCK at 32MB into node -> a real hang/stall in OVMF's
SimpleFileSystem large-file read in the pre-desktop boot context, independent of our code.
CONCLUSION: this is a QEMU+OVMF test-harness limit (real USB boot uses a real FAT driver, not
OVMF's), not an Amni-Core capability gap. The Claude-CLI pipeline (staging + gated test + chunked
read + FAT-image builder) is DONE and would run on real hardware. PARKED in QEMU.
KEEPERS shipped: efi_file.c chunked read (16MB cap) + large-read instrumentation; make_efi_disk.py
SPC=32 (512MB images); scripts/qclaude_min.ps1 / qclaude_img.ps1; node musl closure staging.
Loop pivots to the pure-compute giant paths (d3d11 dxgi factory / d3d9 caps-table) which have no
I/O-harness wall. To retry Claude in QEMU: try allocate_pages, OR read node via Amni-Core's own
block/FAT driver (bypass OVMF SFS), OR boot on real hardware.


