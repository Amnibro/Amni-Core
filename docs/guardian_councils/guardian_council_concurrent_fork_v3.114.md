# Guardian Council — v3.114.0: concurrent fork+EXEC — the shell→app-launch primitive

Question: a process must be able to fork a child that runs a DIFFERENT program (the model a WM/shell/browser uses to spawn helpers) while the parent keeps running. v3.112-113 gave concurrent fork; now make the child execve a new image.

## Architect
The serial cow: exec machinery (lx_execve_cb + amni_linux_cow_exec_jump + cow_exec_alloc) already loads a new ELF into a child window and jumps under the child CR3 — and it runs UNDER the child CR3 already (forkexec is proven). So the cow2 fork+exec is a small adaptation, not a rewrite: (1) case 59 refused exec from ANY pend context (`if(g_lx_clone_cur)return -13`) — relax it to allow a forkstyle child (`&& !(cur is forkstyle)`); (2) lx_execve_cb keyed `cowx` on `amni_linux_cow_active()` (the serial cow: flag, which cow2 doesn't set) — add a `cow2phys` path via new `amni_linux_cow2_exec_phys()` (returns the current forkstyle child's program phys, stored as `fk_progphys` in the pend entry) and use it for `g_cow_exec_phys`. Everything else (argv/envp snapshot, amni_elf_load, the stack build, the jmp) is byte-identical to the serial path.

## Sentinel
The child is already running under its dual-window fk_cr3 when it calls execve, so the loader (amni_efi_file_read + amni_elf_load writing to g_cow_exec_phys = the child's identity-mapped program phys) and the jmp all run in the right address space — exactly as the serial cow: exec does under ccr3. The exec'd ET_EXEC (a win_exec at 0x200000) loads at the same vaddr fk_cr3 already maps. case 59's relaxation is narrow: a clone THREAD still gets -13 (only a cow2 forkstyle child is allowed). VERIFY the serial fork+exec (forkexec/forkexec4 busybox) + node + claude + the concurrent forks all stay green (case 59 + lx_execve_cb are on every exec).

## Scholar
The probe `linux cow2:/forkcow3exec`: parent forks; child `execve("/exectest")`; parent does `g_pg+=100` then `wait4`. Output: `exec-win-17` (the exec'd DIFFERENT program ran) + `forkcow3exec-17 child-exec+parent-concurrent` (parent's OK: child reaped status 0, g_pg=1100 isolated) + exit 0. A probe gotcha caught honestly: the first RESULT read False because the PowerShell `-match` regex treated the literal `+` in the marker as a metacharacter — the OS output was correct all along; fixed the probe to match `forkcow3exec-17` AND `exec-win-17` literally.

## Engineer
linuxabi.c: pend `+fk_progphys` (stored in case 57 = pcp); `amni_linux_cow2_exec_phys()` accessor; case 59 gate relaxed for forkstyle children. efi_main.c: lx_execve_cb computes `cow2phys`/`cowphys`, uses `cowphys` for `g_cow_exec_phys`. forkcow3exec.c + build.sh + build_all.sh staging + qforkcow3exec.ps1.

## Pathfinder
This is the literal launch primitive: a process spawns a CHILD that becomes a DIFFERENT program, in its own isolated address space, and the parent reaps it. A window manager launching apps, a browser spawning a renderer, Steam launching a game — all this shape. Combined with v3.113's multi-child, Amni-Core can now fork+exec concurrent processes. Next: a longer-lived exec'd child that interleaves (yields) with the parent; then a real app drawing to the compositor.

## Decision
UNANIMOUS: ship concurrent fork+exec. VERIFIED `forkcow3exec-17` + `exec-win-17` + exit 0 (child exec'd a different program, parent reaped, g_pg isolated). NO regression: serial forkexec4 True/True, 2-child fork True, node True/True, claude 2.1.112, boot PASS, qreg ALL-REG-PASS. Gated `cow2:`/forkstyle (clone threads still -13; normal exec byte-identical). Shipped v3.114.0.
