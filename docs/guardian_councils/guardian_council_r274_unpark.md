# Guardian Council r274

## Architect
Child STASH without TAKE; parent TAKE. Post-unpark path must preserve per-thread globals until syscall completes.

## Sentinel
RLOOP after lx_park() called lx_run_one() — other threads overwrite g_lx_ret_rip/rsp/a0-a5 before child retries read and returns.

## Scholar
Park already runs peers via longjmp to scheduler. Nested run_one after unpark is redundant and unsafe with global (not TLS) syscall state.

## Engineer
Remove for(lx_run_one) after lx_park in read and write blocking loops; retry I/O immediately.

## Pathfinder
Majority: ship unpark clobber fix; expect RPL-TAKE fd=4 + open_mapping.

## Decision
5/5 unpark clobber fix.
