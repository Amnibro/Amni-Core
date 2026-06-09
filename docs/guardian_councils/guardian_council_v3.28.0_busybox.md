# Guardian Council — v3.28.0 run a STOCK Alpine binary (busybox) + MAP_FIXED mmap

**Task (no-corners):** run a real-world STOCK binary neither of us compiled — Alpine's dynamic busybox (ET_DYN, interp /lib/ld-musl-x86_64.so.1, no extra .so) — via the v3.27 dynamic-exec path; plus MAP_FIXED/addr-honoring mmap (for future multi-.so binaries like Node) + a `/`→`\` fix in the `linux` cmd path so `/bin/busybox` resolves. Report via the ENOSYS radar; iterate on gaps. Don't regress; boot_smoke green; suite >=5399.

## Architect
Dynamic busybox is ET_DYN needing only the already-staged ld-musl, so it rides the working dynamic-exec loader (load exe + interp, AT_BASE, jump to ld.so) with zero new loader code. busybox.static was ET_EXEC@0x400000 (fixed-addr, would collide with our low memory + needs AllocateAddress) — correctly avoided; the dynamic build is the clean path. MAP_FIXED honors the requested addr via AllocateAddress, falling back to in-place reuse when the region is already ours (ld.so's reserve-then-fixed / map-then-bss patterns). **Approve.**

## Sentinel
Honest: busybox is a real stock multi-call binary (808 KB) doing applet dispatch + many syscalls — a strong "any binary" probe. The ENOSYS radar reports exactly what it needs; we implement the top gaps and re-run, never fake. If it needs more than budget allows, ship MAP_FIXED + the radar gap list + scope. boot_smoke unaffected (busybox is user-invoked, not autorun); the safe-refuse fallback still guards missing interps. **Approve.**

## Scholar
busybox multi-call: argv[0]=busybox, argv[1]=applet (echo) → runs the echo applet. MAP_FIXED=0x10, MAP_ANON=0x20, AllocateAddress=2. `linux` path: strip leading `/`/`.`, `/`→`\`, prefix `\EFI\amni\programs\` → `/bin/busybox` → `\EFI\amni\programs\bin\busybox`. **Approve.**

## Engineer
efi_syscalls.c efi_sys_mmap MAP_FIXED branch (AllocateAddress + zero + reuse-fallback); efi_main.c `linux` path `/`→`\`+strip; build_all stages programs/rootfs/bin/busybox → guest /bin/busybox (committed binary). New scripts/qbusybox.ps1 (no net). Reuses staged ld-musl. suite + boot_smoke green. **Approve.**

## Pathfinder
A stock binary running unmodified is the proof that "ANY Linux binary" is real, not bespoke. busybox's syscall surface (it does a LOT) is the best coverage radar short of Node itself — every gap it names is a gap Node would hit too. **Approve.**

## Verdict
**5/5 APPROVE.** Run stock dynamic busybox via the dynamic-exec path + MAP_FIXED mmap + `/`→`\` path fix; report radar gaps, iterate; ship + scope if over budget. boot_smoke green; suite >=5399.
