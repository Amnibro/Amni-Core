# Guardian Council r290

## Problem
r289 NOSUSP skipped `wait_suspend`; `signal_start_thread` continued without proper context → RSP=0 #PF.

## Decision
Keep suspend=1; after init_process_done reply, **lx_park** so parent CreateProcess can NtResumeThread; optional force select SUCCESS (WAKESEL) if still PENDING.

Majority: Architect+Sentinel+Pathfinder yes.
