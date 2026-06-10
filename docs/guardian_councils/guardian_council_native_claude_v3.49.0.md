# Guardian Council — v3.49.0: driving the native Claude Code binary (242MB ET_EXEC) through the window loader

## The goal
v3.48 proved the native ET_EXEC loader on a tiny binary (exectest @ 0x200000). Now drive the REAL native Claude Code (`/usr/bin/claude`, 242MB, ET_EXEC has-interp, Bun runtime) — the version print is the milestone, and Bun writes via real `write(1)` (not the JS bundle's Bun-only sink), so it SHOULD reach our serial.

## Harness fix (v3.48 attempt was inconclusive)
The 242MB binary in QEMU's vvfat slows boot; the previous `qclaude` sent its command before the shell was interactive (serial ended at "AUTORUN: done"). Fix: bump the boot wait to 120s, then **probe interactivity** (`echo claudeprobeN` until echoed), then send `linux /usr/bin/claude --version` and **re-send once** if the command echo / "loading" doesn't appear, with a 200s drain.

## Guardians
- **Architect:** Same window loader as exectest, at scale: map [0x200000, ~0xE8A0000] (~233MB) to a fresh contiguous block, load segments, load the interp (ld-musl, ET_DYN identity), AT_PHDR set, jump the interp entry under the window CR3. No new mechanism — just the real binary.
- **Sentinel:** The ~245MB `efi_alloc` needs headroom; qclaude runs `-m 2048`. If the alloc fails it prints honestly ("fixalloc FAIL"/"ELF load failed") — bump RAM. boot_smoke/exectest/node/busybox must stay green (no kernel change required for the run itself; only the harness changed).
- **Scholar:** Bun is a single static-ish native runtime; expect heavy threads (the cooperative scheduler already runs under the window CR3), TLS, mmaps (identity, mapped), and `write(1)` for output (our sys_write → serial). io_uring probe → ENOSYS → epoll fallback (as Node). The version path should be an early `write(1)` before any heavy event loop.
- **Engineer:** Only `scripts/qclaude.ps1` changed (harness). If the binary itself reveals a missing syscall, the gated radar names it.
- **Pathfinder:** Whatever the serial shows — loaded / interp-ran / printed version / faulted-at-X — is real signal. The version printing = native Claude Code on Amni-Core (the north star's runtime). If it faults, the trace localizes it and we iterate; that's still forward.

## Verdict (5–0)
Run it honestly via the fixed harness; report exactly how far the native binary gets. No fakery — only a real `2.1.170 (Claude Code)` on the serial counts as the milestone.
