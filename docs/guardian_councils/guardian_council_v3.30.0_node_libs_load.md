# Guardian Council — v3.30.0 Node's full lib closure loads + Node's own C++ runs

**Task:** debug the ld.so map_library failure so Node's 17-lib closure loads; push Node into its own init. Instrument, find root cause, fix, re-run. Don't regress; boot_smoke green; suite >=5399.

## Architect
Instrument open/mmap (gated trace, auto-on when a `.so` opens so boot stays clean). Trace revealed three stacked bugs: (1) ld.so searches `/lib` but libs were staged in `/usr/lib` -> stage in `/lib`; (2) `fstat` returned `st_ino=0` for every file, so musl's `(st_dev,st_ino)` duplicate-detection aliased all 18 libs to the first -> give each opened file a unique inode; (3) `rt_sigaction` left `oldact` untouched, so Node's PlatformInit `CHECK(sa_flags != -1)` fired -> zero the oldact. Each fix is surgical + additive. **Approve.**

## Sentinel
Honest + verified at each step: libs-loaded count went 1 -> 18, symbol-not-found 1241 -> 0, and Node advanced from "no libs" to running `node::PlatformInit` then deep V8/Node init (now a #UD at 0xA0000, the next gap, reported plainly — node --version not printed yet). The unique-inode and oldact fixes are correct Linux-ABI semantics, not hacks. boot_smoke green; stock busybox + dynhello still run. **Approve.**

## Scholar
musl map_library dedup: compares `st_dev`+`st_ino`; zero/zero collides across files -> aliasing. Unique per-file inode (open-time counter in g_files[].evcount, surfaced via sys_finode) + st_dev=1 fixes it. rt_sigaction(13): a2=oldact; kernel `struct sigaction` = handler(0)/flags(8)/restorer(16)/mask(24); zeroing 152 bytes => sa_flags=0 != -1. EFI_NFD 16->64 for fd headroom (real apps open many). **Approve.**

## Engineer
exec.h += sys_finode; efi_syscalls.c: g_ino counter + per-file inode at read-open + efi_sys_finode + hook + EFI_NFD 64 + gated open/mmap trace; linuxabi.c: fstat st_ino/st_dev, rt_sigaction oldact zero. fetch_node.sh stages libs in /lib. suite 5399/0 + boot_smoke + busybox regression green. **Approve.**

## Pathfinder
This is the breakthrough rung: Node's ENTIRE shared-library closure now loads and links on Amni-Core, and Node's own code executes. The remaining #UD is a single concrete fault deep in V8/Node init -- the climb is now "fix the next fault" not "can it even load". Directly on the path to Claude Code. **Approve.**

## Verdict
**5/5 APPROVE.** /lib staging + unique-inode (musl dedup) + rt_sigaction oldact -> all 18 Node libs load, 0 unresolved symbols, Node runs its own init; next gap = #UD at 0xA0000 in V8/Node init. Honest: node --version not printed yet. boot_smoke green; suite >=5399.
