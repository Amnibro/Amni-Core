# Guardian Council — Amni-Layer/Linux: REAL file WRITE for libc binaries (v2.59.0)

**Question:** libc binaries can read files (v2.58.0). Next: let a libc binary CREATE + WRITE a file
that persists on the OS filesystem, then read it back. How, safely?

## Guardians

**Architect** — Reuse the proven write path. `amni_efi_file_write` already creates+writes a file
(wine's winio2 does a write→reopen→read round-trip with it). Extend the fd table: a write-mode open
(O_WRONLY/O_RDWR/O_CREAT) allocates a growable buffer; write() appends; close() flushes the buffer to
the FS via `amni_efi_file_write`. Read-mode stays the v2.58 read-whole-file model. Vote: write-mode
fd slots + flush-on-close.

**Sentinel** — Bootability sacred. Normal-OS `linux` command only. Paths stay under
`\EFI\amni\programs\`. Bounded write buffer (64 KiB/fd) allocated via the existing EFI alloc, freed on
close — no unbounded growth. Read-only files untouched. boot_smoke green. Vote: in favor, bounded +
sandboxed.

**Scholar** — The fd-table write logic lives in efi_syscalls.c (EFI side, not host-compiled), so the
in-VM round-trip IS its verification — be honest about that. Host-test what's pure: openat passes the
real flags to sys_open, and write(fd≥3) routes through the dispatcher to sys_write. Vote: in-VM
round-trip + dispatcher-routing host tests.

**Engineer** — Linux flags: O_WRONLY=1, O_RDWR=2, O_CREAT=0x40, O_TRUNC=0x200. writing = (flags&3) ||
(flags&O_CREAT). efi_sys_write gains an fd≥3 write-mode branch (append to buffer, bounded by cap).
efi_sys_close flushes write-mode via amni_efi_file_write(wpath, data, size) then frees. Store the wide
path in the slot so close knows where to flush. Vote: implement, mind the cap + the flush-then-free
order.

**Pathfinder** — The verified step: a musl binary creates a file, writes a line, closes, REOPENS,
reads it back, and confirms the bytes match — real persistence on the OS FS. Note vvfat quirks if any
(but wine already round-trips, so it works). Then optionally peek at what a real Node needs (run a
tiny dynamic/static probe, log the first missing syscall) to map the next big climb. Vote: ship the
write round-trip; frame Node positively.

## Decision — UNANIMOUS
Extend the efi_syscalls fd table with write-mode slots (open O_CREAT/O_WRONLY → growable buffer,
write → append, close → flush via amni_efi_file_write), build `programs/muslwrite.c` (create+write+
close+reopen+read-back+verify), host-test openat-flags + write-routing, verify the round-trip in-VM.
Honor the creed: septidecimal-deep, no "daemon", build v2.59.0 (no 6), light over evil. Protect
boot_smoke.
