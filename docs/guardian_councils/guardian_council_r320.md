# Guardian Council — r320 host unblock + r319 retest + leak audit (2026-07-10)

**Question:** r319 code is in-tree but untested (VBox VERR_UNRESOLVED_ERROR; QEMU pc.ram/pagefile OOM, then -tb-size invalid option). User suspects memory leaks. What order of operations?

**Architect:** Separate host-capacity problems from guest bugs. The pagefile InitialSize=16MB is a host config defect (meant 16384). Diagnose commit consumers, retest with -m 4096 which fits current headroom. Don't conflate host OOM with guest leaks.

**Sentinel:** No killing user daemons (azno bot, health watch live there). No concurrent VMs (commit is tight). Check leaked VMs before AND after. Not elevated — do not attempt UAC prompts; document the pagefile fix for Anthony to apply.

**Scholar:** The r319 change is already reasoned (R311-style map_high+pool+force for high-VA NOREPLACE). The unknown is its effect on the FNR ENOMEM and whether preferred-base wineboot shifts the post-NLS c000007b. Evidence first: boot capture before any new code.

**Engineer:** _r319_qemu.ps1 is sound (no -tb-size); err320 came from a hand-run variant. Just run the existing harness; 300s; grep markers. If QEMU still OOMs, drop -Mem to 3072 before touching anything else.

**Pathfinder:** Parallel-track: while QEMU boots, audit the guest ppvm bump allocator (does munmap ever return VA to the pool? does the bump cap at 0x58000000?). That's the guest-side "memory leak" and it's causally linked to the 0x6c quirk wall from the earlier v3.6xx line.

**Vote:** All five agree — run existing harness first (Engineer's path), Sentinel's constraints binding, Pathfinder's allocator audit in parallel. Majority: retest now, no new kernel code until capture is read.
