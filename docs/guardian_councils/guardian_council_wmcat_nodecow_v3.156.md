# Guardian Council — v3.156.0: busybox cat of a real file + the node-COW-fork design doc

**Question:** The terminal+desktop are complete; pivot toward the Electron north star. Investigate the parked node-COW-fork frontier (the Electron unlock) and ship a real verified capability without risking bootability.

## Architect
Two threads. (1) A real verified capability that's safe and not redundant: busybox `cat /hello.txt` rendering an actual file's contents in a window — a distinct core tool (open/read of the real FS), reusing the proven exec+pipe+console path. (2) The strategic deliverable: a node-COW-fork DESIGN DOC, since a live #PF handler is too high-risk for one iteration. **Vote: wmcat (verified win) + the design doc (strategic).**

## Sentinel
A live #PF + CR3-switch COW probe carries genuine triple-fault risk to boot. The honest, bootability-first move is to DOCUMENT the plan (zero risk) and ship a safe userspace win, rather than rush a risky kernel change. I attempted a gated mmap-capture for the doc but the trace gate (systrace==2, ≥64MiB) doesn't fire for node (52MiB) — I REVERTED that cleanly (kernel byte-identical) rather than add prefix-parsing surface. **Vote: yes; revert the probe, keep the kernel clean, ship the doc from known node behavior.**

## Scholar
The design doc is grounded in real findings: the proven IDT framework (`amni_sub_idt_probe`) and page-COW (`amni_sub_cow_probe`) ARE the two hard ingredients for fault-driven COW; node's layout (52MiB ET_DYN, V8's ~10GiB PROT_NONE WASM guard from v3.106, mmap heap/stacks) is enumerated; the CR0.WP requirement (supervisor writes only fault on RO pages when WP=1) is captured. wmcat's marker requires the real file content ("Amni") in the output, so it only passes if cat actually read the FS. **Vote: yes; the doc is concrete and wmcat is end-to-end verified.**

## Engineer
wmcat.c (cow2): present a console; fork; child dup2(pipe,1) + execve busybox cat /hello.txt; parent reads + AMNI_WM_WRITE; ok = window + reaped + n>0 + rows + output contains "Amni". The design doc (`docs/design/node_cow_fork_design.md`) lays out the staged, gated probe plan (#PF gate → COW-fault → frame allocator → node-fork). **Vote: yes.**

## Pathfinder
Shipping the design doc turns the parked frontier into a concrete, staged plan that the next iterations can execute one gated probe at a time — exactly the discipline that carried the project this far. wmcat keeps the cadence (a real tool, verified, screenshotted) while the big unlock gets a proper map instead of a risky lunge. **Vote: yes — plan the hard thing, ship a safe thing.**

## Verdict
**Unanimous (5/5):** ship busybox `cat /hello.txt` in a window (wmcat-17, the real file's 257 bytes rendered, "Amni" verified) + the node-COW-fork design doc (the Electron-unlock plan grounded in the existing IDT + page-COW infra and node's real layout). Kernel byte-identical (the trace-gated mmap-capture attempt was reverted cleanly when its gate didn't fire for node). Honest note: this iteration's big-move content is a DESIGN DOC + analysis (the #PF-COW probe is explicitly the NEXT gated step), paired with a small real verified capability; bootability is fully protected.
