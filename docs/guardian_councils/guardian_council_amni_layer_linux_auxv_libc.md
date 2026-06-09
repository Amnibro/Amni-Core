# Guardian Council — Amni-Layer/Linux: full auxv + musl-startup syscalls (v2.54.0)

**Question:** No musl/zig/gcc toolchain and no usable WSL on this box — how do we make a real
verified step toward running a REAL libc (musl) binary without faking one?

## Guardians

**Architect** — The honest rung is *readiness*, not a fabricated binary. A real glibc/musl `_start`
reads two things off the kernel: (1) a correct SysV initial process stack (argc/argv/envp/auxv) and
(2) a syscall surface its early startup hits. Build both, and prove them with a fixture that parses
the stack *the same way crt0 does*. AT_PHDR/PHENT/PHNUM/ENTRY must be parsed from the loaded ELF.
Vote: full auxv (program-header vectors) + the musl-startup syscalls + a crt0-style verifier fixture.

**Sentinel** — Bootability is sacred. All of this lives in the normal-OS `linux` command path; no
takeover, no CR3 switch. amni_linux_run already saves/restores MSRs+segs+FS — keep that intact.
boot_smoke must stay green. New syscalls return safe values (uname fills a struct, futex→0,
prlimit64→0 with a sane old_limit, sysinfo→0, rseq→-ENOSYS which libc tolerates). Vote: in favor,
with the syscall returns chosen to never wedge a single-threaded guest.

**Scholar** — Make the new logic *pure and host-testable*: a `amni_linux_auxv_from_elf()` that reads
e_phoff(0x20)/e_phentsize(0x36)/e_phnum(0x38), and a `amni_linux_build_stack()` that lays out the
20-slot stack. Both unit-testable with a synthetic ELF header and a scratch buffer — no MSRs needed.
uname is a pure struct fill, also testable. Vote: extract pure helpers, grow test_linuxabi.

**Engineer** — The fixture's `_start` must capture the *original* rsp (points at argc) before any C
prologue: module-level asm `movq %rsp,%rdi; call lstart`. Keep `-mstackrealign` (Linux entry
rsp%16==0 vs C-call %16==8). The fixture walks argv→envp→auxv, asserts AT_PAGESZ==4096,
AT_PHENT==56, AT_PHNUM>0, AT_PHDR/AT_ENTRY!=0, AT_RANDOM has nonzero bytes, then calls uname +
futex. This is exactly the consumption path a real libc takes. Vote: in favor.

**Pathfinder** — Report honestly: no toolchain reachable today, so the real-musl-binary run is the
*next* rung — and after this iter we're ready for it (auxv + syscalls in place). The fixture proving
the auxv layout IS the verified capability gain. Frame forward, no doom. Vote: in favor.

## Decision — UNANIMOUS
Land: (1) full auxv with AT_PHDR/AT_PHENT/AT_PHNUM/AT_ENTRY parsed from the loaded ELF via a pure
helper; (2) musl-startup syscalls uname(63)/futex(202)/prlimit64(302)/sysinfo(99) (rseq 334 already
→ -ENOSYS); (3) `linuxauxv` fixture that parses its own initial stack+auxv like crt0 and verifies
every vector + uname + futex; (4) pure host tests for auxv_from_elf, build_stack, uname, futex,
prlimit64, sysinfo. Verify in-VM with a screenshot. Honor the creed: septidecimal-deep, no "daemon",
build v2.54.0 (no 6), light over evil. Protect boot_smoke.
