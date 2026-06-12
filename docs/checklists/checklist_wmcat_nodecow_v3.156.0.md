# Checklist — v3.156.0: busybox cat of a real file + node-COW-fork design doc

- [x] Scan: terminal+desktop complete; pivot toward Electron north star; investigate parked node-COW-fork; found a PROVEN IDT framework (amni_sub_idt_probe) + page-COW (amni_sub_cow_probe) in ksubstrate.c = the two hard ingredients
- [x] Guardian council (docs/guardian_councils/guardian_council_wmcat_nodecow_v3.156.md) — unanimous: design doc (strategic) + wmcat (safe verified win)
- [x] Attempted a gated mmap-capture (linuxabi case 9 log) for the doc -> the trace gate (systrace==2, only fires for ELF>=64MiB) does NOT fire for node (52MiB) -> REVERTED cleanly rather than add prefix surface; `git status src/kernel include` clean (byte-identical to v3.155)
- [x] docs/design/node_cow_fork_design.md: the Electron-unlock plan -- node's real layout (52MiB ET_DYN, V8 ~10GiB PROT_NONE WASM guard [v3.106], mmap heap/stacks), the COW-fault primitive (#PF gate vector 14 + CR2 + copy frame + repoint PTE RW + invlpg + iretq), CR0.WP requirement, and a STAGED gated-probe plan (#PF gate -> COW-fault -> frame allocator -> node-fork) grounded in the existing IDT + page-COW infra
- [x] wmcat.c (cow2: present 160x120 console; fork; child dup2(pf1,1)+execve("/bin/busybox",{busybox,cat,/hello.txt}); parent wait4 + read 512 + AMNI_WM_WRITE; ok = id>=0 + pipe + reaped + n>0 + rows>=2 + output contains "Amni") + build.sh recipe + build_all.sh staging
- [x] qwmcat.ps1 (serial, port 55836) + qwmcat_shot.ps1 (screendump, ports 55838/55840)
- [x] Build clean: build_all.sh (rebuilt the CLEAN kernel 765440 + staged wmcat) + fetch_node.sh
- [x] VERIFIED `linux cow2:/wmcat`: busybox cat /hello.txt read the REAL 257-byte file from the OS FS -> `wmcat-17 busybox-cat-real-file-in-window n=257 rows=6 amni=1` + exit 0 (full file, "Amni" in the content; ENOSYS 40 sendfile fallback benign)
- [x] SCREENSHOT delivered: the real file's contents in a console window
- [x] NO regression (pure userspace; kernel reverted clean): qwmls, qwmexec, qforkcow3exec, qwmkbsh wmkbsh-17, qnode True/True
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.155.0 -> 3.156.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = big-move content is a DESIGN DOC, the #PF-COW probe is the NEXT gated step; the mmap-capture probe was reverted when its gate didn't fire for node) + pushed origin/master
- [x] memory file updated
