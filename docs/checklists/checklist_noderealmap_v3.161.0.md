# Checklist — v3.161.0: source node's REAL region list (snapshot node's loaded layout)

- [x] Scan: v3.160 = per-region COW on a SYNTHETIC list; remaining = SOURCE node's real layout. FINDING: node is ET_DYN (PIE) -> identity-loaded (NOT the window path), so its layout is in the loader's amni_loaded_image_t (load_base/memory_size/stack_base/stack_size), NOT g_win_*/g_mmap_bump
- [x] Guardian council (docs/guardian_councils/guardian_council_noderealmap_v3.161.md) — unanimous, additive snapshot, gated report
- [x] Back up efi_syscalls.c + efi_main.c -> backups/*.v3.161.bak BEFORE editing (DONE)
- [x] First attempt (snapshot-on-next-set_window) FAILED: regions=0 -- the ET_EXEC probe doesn't call set_window + node (ET_DYN) doesn't use the window path. REVERTED, pivoted to snapshotting from limg
- [x] efi_syscalls.c: globals g_bm_valid/g_bm_img_base/g_bm_img_size/g_bm_stack/g_bm_stack_size; amni_efi_record_image(base,size,stk,stksz) setter (set_window left UNCHANGED)
- [x] efi_main.c: after a successful amni_elf_load, ADDITIVE gated call amni_efi_record_image(limg.load_base, limg.memory_size, limg.stack_base, limg.stack_size) ONLY when lsz>=0x100000 (big image = node; tiny probe doesn't overwrite)
- [x] efi_syscalls.h: declare amni_efi_record_image; efi_syscalls.c gated ioctl 0x41570015 -> nregions@0, valid@4, img_base@8, img_size@16, stack@24, stack_size@32
- [x] noderealmap.c (open /dev/fb0; 56-byte buf; ioctl 0x41570015; ok = valid==1 && img_size>=1MB && stack!=0 && stack_size>0 && img_base!=0; nregions=imgPresent+stackPresent; marker `noderealmap-17 node-real-layout-sourced regions=N imgMB=NN stkKB=NN r=1` via fd 2) + build.sh + build_all.sh staging
- [x] qnoderealmap.ps1 (serial, port 55850; runs `linux /usr/bin/node /thello.js` [95s drain] THEN `linux /noderealmap`)
- [x] Build clean: build_all.sh (BOOTX64.EFI 775168 bytes) + fetch_node.sh
- [x] VERIFIED `linux /noderealmap` after node: `noderealmap-17 node-real-layout-sourced regions=2 imgMB=50 stkKB=64 r=1` + exit 0 (kernel reported node's REAL 50MiB image extent + 64KiB stack)
- [x] SERIAL-VERIFIED kernel-probe result (no screenshot -- kernel probe)
- [x] NO regression (load-path KERNEL change, additive; verify broad): qreg covers qnode True/True (node load byte-identical) + qnoderegions/qnodecow/qcowfaultn/qcowfault/qforkcow3/qwmkbsh/qclaudecli
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map + node_cow_fork_design.md (sourcing half DONE) updated
- [x] VERSION bump 3.160.0 -> 3.161.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = kernel SOURCES node's real image+stack extents; mmap-heap/guard enumeration + building+running a forked node child from the snapshot is the remaining final step) + pushed origin/master
- [x] memory file updated
