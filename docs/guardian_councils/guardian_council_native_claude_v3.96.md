# Guardian Council — v3.96.0: fork+exec launcher argv passthrough

Question: extend the v3.95 serial fork+exec launcher so the exec'd program receives the REAL argv the parent passed to execve() (the rung toward launching a parameterized GUI app — `browser <url>`, `claude --flag`). The hazard: argv strings live in the child's OLD image memory, which `amni_elf_load` OVERWRITES when it loads the new program into the child's COW window.

## Architect
`amni_linux_build_stack` stores argv POINTERS, not copied strings — so the pointed-to strings must stay valid when the new program runs. In the cow path the new ELF is loaded INTO the child window phys (0x200000), which is exactly where forkexec2's rodata strings (the argv contents) live. After the load they're gone. VERDICT: copy the argv strings to a kernel identity buffer BEFORE `amni_elf_load`, and point the new stack's argv at the copies. Kernel identity memory is mapped under the child CR3 (g_win3 = identity except the 0x200000 window), so the exec'd program reads them fine.

## Sentinel
Gate-perfect again: the copy only happens when `cowx` (cow active). The non-cow execve path is untouched (still computes eargc inline, calls amni_linux_exec). The buffers are static file-scope (no stack pressure). No change to the clone/thread/vfork default. Verify boot_smoke + node + the v3.95 forkexec (argv=0 case must still work: g_cowargc=0 → cow_exec_jump uses its default "exec" argv).

## Scholar
exec argv semantics: a real kernel snapshots argv/envp into kernel space before tearing down the old mm, then materializes them on the new user stack. We do the same in miniature — strings into g_cowargbuf[1024], pointer array g_cowargp[16], passed to cow_exec_jump which build_stacks them. The exec'd program's freestanding `_start` must read argc/argv via an asm trampoline (`movq %rsp,%rdi; call lstart2`) because `-mstackrealign` would otherwise corrupt the stack-relative argc offset — the linuxauxv.c pattern.

## Engineer
Minimal surface, all in lx_execve_cb: (1) static g_cowargbuf/g_cowargp/g_cowargc; (2) before the load, when cowx, copy argv[k] strings into the buffer + build the pointer array; (3) pass g_cowargc/g_cowargp to cow_exec_jump (was passing the now-dangling guest argv). Plus programs/exectest2.c (echoes argv[1]) + forkexec2.c (execve with {"/exectest2","argpass17",0}) + qforkexec2.ps1 (port 55621).

## Pathfinder
This is the exact primitive a shell/launcher needs to start a NAMED, PARAMETERIZED program — the difference between "run a fixed binary" and "run THIS url in a browser". Direct progress to the GUI multiprocess foundation. Low risk (serial path, gated).

## Decision
UNANIMOUS: copy argv strings to a kernel buffer before the load; pass the copies to cow_exec_jump; gate on cow:. VERIFIED `linux cow:/forkexec2` → exectest2-arg=argpass17 (exec'd child received + echoed argv[1]) + forkexec2-prog-17 launched (parent reaped), exit 0, ENOSYS none; boot_smoke PASS, node + v3.95 forkexec green. Shipped v3.96.0.
