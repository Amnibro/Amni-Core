# Guardian Council — v3.91.0: generalize the COW-fork gate to an explicit `cow:` opt-in for ANY program (+ confirm the concurrency stack blocker)

v3.90 proved the concurrent-fork scheduling MODEL. Wiring it LIVE hit a real blocker found this iteration: the win_exec guest STACK is allocated separately (loader_elf.c:349 `alloc(stack_sz)`) — OUTSIDE the 0x200000 COW window — so it is identity-shared between the parent and child CR3s. Fine for the current vfork-SERIAL COW (child exits before the parent resumes), but a concurrent child reusing the guest stack would corrupt the parent's. The concurrent live fork therefore needs the child to get its OWN copied stack — a dedicated step. This iteration ships a safe, real generalization and scopes that.

## Architect
Generalize the COW-fork gate from the hardcoded "forkcow" name-substring to an explicit `cow:` path prefix: `linux cow:/<prog>` arms AMNI_COWFORK for ANY program. In the linux command, after argv parse: if largv[0] starts with "cow:", set cowpref=1 and advance largv[0] past it (so the file path + arm both see the stripped name). `int armcow = cowpref || (name contains "forkcow")` (keep the substring for back-compat). New `programs/coforked.c` (a fork-isolation test with a NON-forkcow name) proves the explicit opt-in works decoupled from the name: run `linux cow:/coforked` → child writes its global + _exit, parent checks its own global unchanged → coforked-prog-17 isolated.

## Sentinel
SAFE: a pure path-prefix parse + an OR in the existing armcow condition — when neither cow: nor forkcow is present, armcow=0 → the exact vfork path (forktest/node/busybox unchanged). No scheduler/CR3 code change at all. coforked.c is a normal staged ET_EXEC. Verify forktest + node green.

## Scholar
The name-substring gate was a v3.87 expedient; `cow:` is the clean, honest opt-in — any program can request COW fork explicitly. Proving it with a differently-named program (coforked) shows the mechanism is general, not tied to "forkcow". This is the right interface before the gate eventually becomes a real flag/clone-flag.

## Engineer
1. programs/coforked.c (fork isolation, non-forkcow name). 2. efi_main.c: cow: prefix parse + armcow OR. 3. programs/build.sh + build_all staging. 4. qcoforked.ps1 + add `linux cow:/coforked` to qreg. VERIFY coforked-prog-17 isolated + forktest/node green + boot_smoke + qreg.

## Pathfinder
The COW gate is now a clean explicit opt-in. NEXT (node_plan, the precise concurrency plan with the stack blocker resolved): give the COW child its OWN stack — at fork, alloc a child stack region + COPY the parent's current stack into it (so the child runs concurrently without corrupting the parent's stack); register the child as a g_lx_pend entry with cr3=childCR3 + child_stack=childStackCopy; extend lx_run_one/lx_park with the optional CR3 (0=clone path unchanged); sched_yield interleaves them → forkcow3.c concurrent. HONEST: explicit COW opt-in shipped; concurrent live fork (child-own-stack + g_lx_pend CR3) is the next dedicated step.

## Verdict
MAJORITY: ship the explicit `cow:` opt-in + coforked.c (Architect/Engineer/Scholar), a pure-parse change with the vfork/clone paths untouched (Sentinel), and scope the concurrent live fork with the now-identified child-own-stack solution (Pathfinder). HONEST: clean COW opt-in generalized; concurrency blocked on child-own-stack, scoped next.
