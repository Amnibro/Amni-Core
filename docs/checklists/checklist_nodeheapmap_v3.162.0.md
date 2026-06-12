# Checklist — v3.162.0: enumerate node's mmap heap + guard extents (complete node-fork sourcing)

- [x] Scan: v3.161 sourced image+stack from the loader descriptor; node's heap grows at runtime via the ET_DYN mmap path (efi_sys_mmap, NOT g_mmap_bump) -> need high-water tracking there
- [x] Guardian council (docs/guardian_councils/guardian_council_nodeheapmap_v3.162.md) — unanimous, wrapper-only observation, guard excluded from span
- [x] Back up efi_syscalls.c -> backups/efi_syscalls.c.v3.162.bak BEFORE editing (DONE)
- [x] efi_syscalls.c: globals g_mm_lo/g_mm_hi/g_mm_guard; amni_efi_record_image resets them (track THAT program's mmaps)
- [x] efi_syscalls.c: rename efi_sys_mmap body -> efi_sys_mmap_impl (byte-identical); new efi_sys_mmap WRAPPER calls impl + observes: if (prot==0 && len>=4GiB) g_mm_guard=base; else fold [base,base+roundup(len)) into [lo,hi); returns impl's pointer UNCHANGED (pure observation, hot path untouched)
- [x] efi_syscalls.c: extend gated ioctl 0x41570015 -> heap_lo@40, heap_extent@48 (=hi-lo), guard@56; nregions = img + stack + heap + guard
- [x] noderealmap.c: 96B buf; read heap_extent@48 + guard@56; ok adds heap_extent>0; marker `noderealmap-17 ... regions=N imgMB=NN heapMB=NN guard=N r=1`
- [x] Build clean: build_all.sh (BOOTX64.EFI 775168 bytes) + fetch_node.sh
- [x] VERIFIED `linux /noderealmap` after node: `noderealmap-17 node-real-layout-sourced regions=3 imgMB=50 heapMB=799 guard=0 r=1` + exit 0 (kernel now sources node's COMPLETE working region list: 50MiB image + stack + 799MiB heap mmap footprint)
- [x] SERIAL-VERIFIED kernel-probe result (no screenshot -- kernel probe)
- [x] NO regression (efi_sys_mmap HOT-path wrapper, pure observation; node green): qreg covers qnode True/True + qnoderegions/qnodecow/qcowfaultn/qcowfault/qforkcow3/qwmkbsh/qclaudecli
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map + node_cow_fork_design.md (full sourcing DONE) updated
- [x] VERSION bump 3.161.0 -> 3.162.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = kernel now sources node's COMPLETE region list [image+stack+heap]; guard not triggered by trivial thello [needs WASM]; building+running a forked node child from these extents is the remaining final step) + pushed origin/master
- [x] memory file updated
