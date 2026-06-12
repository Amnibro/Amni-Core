# Checklist — v3.168.0: selective fork isolation over node's REAL image + heap (the capstone)

- [x] Scan: tie v3.163 (child shares node's REAL image phys) + v3.167 (selective isolation) over node's ACTUAL address space
- [x] Guardian council (docs/guardian_councils/guardian_council_noderealfork_v3.168.md) — unanimous, real image read-shared + pool heap COW + parent unchanged
- [x] Back up ksubstrate.c + efi_syscalls.c -> backups/*.v3.168.bak BEFORE editing (DONE)
- [x] ksubstrate.c: amni_sub_noderealfork_probe — amni_efi_get_sourced -> g_bm_img_base (return -3 if 0); base_al=2MiB-align; img[3]={base_al,+2MiB,+4MiB}; kref[k]=direct kernel read of node's real image; build CHILD set (3 IMAGE windows iva[k] 0x40000000+k*2MiB -> img[k] RO P|PS [node's real image, shared], 2 HEAP windows hva[k] 0x80000000+k*2MiB -> pool horig[k] RO->COW, identity else RW); mode 1 copy_base=2; test IDT (#PF gate); save firmware CR3 (PARENT) + CR0; CR0.WP; switch to CHILD; READ 3 image pages (ci[k]) + WRITE 2 heap pages (hvc[k]); switch BACK to PARENT + restore IDT/CR0; read node's image (pimg[k]) + pool (porig[k]); VERIFY trap_count==2 (only heap writes; image reads 0 faults) + vec==14 + handled==2 + next==2 + per image page: ci==kref (child read node's REAL bytes) & child-PTE==img phys (shared) & pimg==kref (node image UNCHANGED) + per heap page: hr==hvc & child-PTE off horig (private copy) & copy holds hvc & porig==hv0 (parent heap UNCHANGED)
- [x] ksubstrate.h + efi_syscalls.c: declare amni_sub_noderealfork_probe; gated ioctl 0x4157001B -> result@0, trap_vec@4, nhandled@8
- [x] noderealfork.c (ioctl 0x4157001B; ok = r==1 && tv==14 && nh==2; marker via fd 2) + build.sh + build_all.sh staging
- [x] qnoderealfork.ps1 (serial, port 55862; runs `linux /usr/bin/node /thello.js` [95s] THEN `linux /noderealfork`)
- [x] Build clean: build_all.sh (BOOTX64.EFI 786432 bytes; FIRST try EXIT=1 "rg Device busy" = a leftover qemu [the v3.167 record qreg] held the ESP -> killed qemu + retried EXIT=0) + fetch_node.sh
- [x] VERIFIED `linux /noderealfork` after node: `noderealfork-17 child-shares-node-real-image-3pg + cows-heap-2pg parent-unchanged n=2 vec=14 r=1` + exit 0 (child shared 3 of node's REAL image pages [0 faults, read node's actual bytes] + COWed 2 heap pages [private], node's image + parent heap UNCHANGED = selective fork isolation over node's REAL address space)
- [x] SERIAL-VERIFIED kernel-probe result (no screenshot -- kernel probe)
- [x] NO regression (KERNEL change, GATED; verify broad): qforkcowlazyn forkcowlazyn-17 + qcowfaultn cowfaultn-17 + qforkcow (cow2 fork byte-unchanged); (qreg covers qnode/all probes)
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN (node True/True, fully clean -- ESP left untouched during qreg this time)
- [x] CHANGELOG + node_plan + arch-map + node_cow_fork_design.md (capstone: fork isolation over node's real regions) updated
- [x] VERSION bump 3.167.0 -> 3.168.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = selective fork isolation over node's REAL image [share] + heap [COW], parent unchanged; the SCHEDULED cow2 child is the remaining deferred integration) + pushed origin/master
- [x] memory file updated
