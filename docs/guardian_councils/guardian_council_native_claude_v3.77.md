# Guardian Council — v3.77.0: COW/CR3 fork ARC begins — the address-space-isolation PRIMITIVE

THE gate for real multi-process apps = true per-process address spaces (the v3.71 wall: vfork shares the space so exec at 0x200000 overwrites the parent). BIG + RISKY (page tables + scheduler + CR3 switch). Do it like pgwin/pgrun did the window-CR3: build + VERIFY the PRIMITIVE in isolation first (a gated probe), wire it into fork(57) NEXT iter. SAFETY ABOVE ALL.

## Architect
The COW-fork primitive: TWO independent CR3s mapping the SAME vaddr (2MiB page) to DIFFERENT phys, identity elsewhere — reusing the two existing page-table sets (g_sub_* and g_win2_*, the ones amni_sub_map_window_probe + amni_sub_map_window already use). amni_sub_cow_probe(vaddr, parent_phys, child_phys): build parent tables (vaddr→pp) + child tables (vaddr→cp); under parent CR3 write A to vaddr; copy pp→cp (the fork snapshot, under firmware identity); under child CR3 verify it reads A (copy) then write B; under parent CR3 read → still A (ISOLATION). Restore firmware CR3. Return 1 iff child-saw-A && parent-still-A.

## Sentinel
SAFEST POSSIBLE: a gated `pgcow` shell cmd (like pgwin/pgrun), NOT in autorun/boot, NOT in any program path → zero risk to boot_smoke/qreg/qrg/existing binaries. cli around the CR3 switches; ALWAYS restore the firmware CR3 (the existing probes do exactly this and boot stays green). No change to the linux fork path this iter. Verify boot_smoke + qreg green after the build.

## Scholar
This is the literal core of COW fork: same vaddr → different physical → writes isolated, with the parent's page COPIED into the child at fork. Proving it in a probe de-risks the real fork(57) wiring (process table + CR3-switching scheduler + child-CR3 from amni_sub_map_window) which is the NEXT rung. Honest: the PRIMITIVE is verified; the fork-path wiring is scoped.

## Engineer
1. ksubstrate.c: amni_sub_cow_probe(vaddr,pp,cp) (build 2 windows via a static helper into g_sub_* and g_win2_*, write/copy/isolate/verify, restore firmware CR3) + decl in ksubstrate.h. 2. efi_main.c: `pgcow` cmd (efi_alloc 2× 2MiB-aligned phys, call probe, print result + "pgcow-ok-17" on success). 3. qcow.ps1 runner (send "pgcow", grep pgcow-ok-17). VERIFY isolation + boot_smoke + qreg.

## Pathfinder
Ship the verified COW/CR3 isolation PRIMITIVE = the foundation of real fork. NEXT rungs (scope in node_plan): wire it into fork(57) — process table {pid,cr3,...} + copy the parent's window image to a child CR3 + a CR3-switching scheduler + wait4; then fork-and-both-diverge (forkcow.c) + fork+exec (forkexec.c). Be HONEST: primitive verified; fork-path wiring next.

## Verdict
MAJORITY: implement amni_sub_cow_probe + a gated `pgcow` cmd (Architect/Engineer) — the address-space-isolation primitive, fully isolated from program paths + firmware-CR3-restored (Sentinel), the verified core of COW fork (Scholar), with the fork(57) wiring scoped next (Pathfinder). HONEST: primitive only this iter.
