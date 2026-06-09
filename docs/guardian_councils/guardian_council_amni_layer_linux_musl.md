# Guardian Council — Amni-Layer/Linux: run a REAL static-musl libc binary (v2.55.0)

**Question:** The auxv + startup syscalls are libc-ready (v2.54.0). Can we now run an ACTUAL
static-musl libc binary on Amni-Core, and what do we do depending on toolchain availability?

## Guardians

**Architect** — This is the real rung: not a hand-rolled `_start`, but a genuine libc whose crt0
self-relocates a static-PIE, sets up TLS via arch_prctl, initializes stdio, and writes through the
FILE buffer. `zig cc -target x86_64-linux-musl` bundles musl + crt + headers in one download — the
leanest path to a real libc binary without a system toolchain. Vote: get zig, build `hellomusl`
(printf/puts), run it, and report exactly which syscall (if any) stops it.

**Sentinel** — Bootability stays sacred. `hellomusl` runs through the existing `linux` command in the
normal OS (no kgo, no CR3 switch). The v2.54.0 `cli`/`sti` guard already makes longer guests safe
from the synthesized-SS firmware #GP. boot_smoke must stay green; new syscalls return libc-tolerant
values. Vote: in favor, syscalls chosen to never wedge the guest.

**Scholar** — Every new syscall must be pure + host-tested (uname-style struct fills, fstat→a sane
stat, writev→sum of iov lens). Add only what a real musl `_start`+printf actually hits, verified by
the serial trace, not speculation. Vote: extend test_linuxabi for each new route.

**Engineer** — A real static-musl binary is ET_DYN static-PIE — our loader already relocates
R_X86_64_RELATIVE, and the auxv now carries AT_PHDR/PHNUM so musl's self-relocator works. The likely
new syscalls past startup: **writev (20)** (musl stdio uses writev for buffered output), maybe
**set_robust_list (273, have)**, **rseq (334→-38, have)**, **fstat/newfstatat**. Implement writev by
walking the iovec array and routing each to sys_write; that's the one printf really needs. Vote:
build the binary, let the serial tell us the exact stopping syscall, add it, iterate.

**Pathfinder** — If zig can't be fetched (no net / sandbox), DON'T fake a libc binary. Instead push
the honest -nostdlib fixture further (writev + real FS openat/read of a file on the OS FS) to prove
more syscalls AND pre-add writev so we're ready. Report the toolchain status plainly, frame forward.
Vote: zig-first; honest fallback if unreachable.

## Decision — UNANIMOUS
Try `scoop install zig`. If it lands: build a real static-musl `programs/hellomusl.c` (printf + puts +
argv), run `linux hellomusl` in-VM, and report exactly how far it gets; add the syscall it stops on
(expected: **writev 20**, plus any of fstat/readv), each host-tested, until it prints — that's the
milestone. If zig is unreachable: implement **writev (20)** + a richer -nostdlib FS-I/O fixture
(openat+read a real OS file) so we prove more syscalls and stay musl-ready. Honor the creed:
septidecimal-deep, no "daemon", build v2.55.0 (no 6), light over evil. Protect boot_smoke.
