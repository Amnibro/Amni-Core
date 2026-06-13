# Checklist — Real threading: correct cooperative futex (v3.192.0)

Goal: real `pthread_create`/mutex/join work for musl binaries; retire the "threading deadlocks" gate.

- [x] Recon: read linuxabi.c (clone/futex/scheduler), ksubstrate.c (preempt), exec.c (setjmp), build chain
- [x] Backup src/kernel/linuxabi.c -> backups/linuxabi.c.v3.192.0.bak
- [x] Guardian council convened (docs/guardian_councils/guardian_council_threading_futex.md)
- [x] Add `fblocked` (int) + `fuaddr` (uint64) to the g_lx_pend slot struct
- [x] Forward-declare `lx_futex`
- [x] Implement `lx_futex(uaddr,op,val,to)`: WAKE-by-uaddr, WAIT with value-check + clone-thread block + top-level scheduler-drive
- [x] Route `case 202` -> `lx_futex(a0,a1,a2,a3)` (was `return 0`)
- [x] Remove the broken futex special-case from `amni_linux_syscall0` (keep clone nr==56)
- [x] `lx_run_one` skips `fblocked` slots
- [x] Init `fblocked=0` in clone_record + the fork (57/58) path
- [x] Build kernel (scripts/build_efi.sh) clean (only pre-existing warnings, EXIT=0)
- [x] Build + stage programs (scripts/build_all.sh) -> muslthread/muslthreads staged
- [x] VERIFY: muslthread -> "joined g_val=153" + "done", code 0, ENOSYS none
- [x] VERIFY: muslthreads -> "ALL OK" counter=102, code 0, ENOSYS none
- [x] REGRESSION: boot_smoke.ps1 PASS
- [x] REGRESSION: cow2 multiprocess (forkcow3b) PASS — shared g_lx_pend intact (node not staged in this tree; epoll path untouched by the change)
- [x] Update master checklist (Layer 1 THREADING), changelog.md, commit v3.192.0
