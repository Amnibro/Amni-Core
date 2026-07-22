# Guardian Council r288 — post-init_process_done suspend wall

## Problem
r287b: child reaches `init_process_done()=0 {suspend=1}` then `select()=PENDING`. Parent 0024 last seen at `get_handle_fd INVALID_HANDLE` then VFORK-EXEC of wineboot; never `resume_thread` / `set_event`.

## Evidence
- `new_thread flags=1` (CREATE_SUSPENDED) → thread.suspend=1 → reply.suspend=1
- Parent must NtWaitForSingleObject(process_info) then NtResumeThread after spawn
- Serial: `[VFORK-EXEC pid=5 d=2 ...wineboot...]` then no `[VFORK-RUN]` ever
- VFORK-EXEC spins up to 8000 on `execd&&parked` while child never parks (busy RLOOP) → parent intermediate never `_exit`s → outer never resumes

## Approaches
| Guardian | Approach | Vote |
|----------|----------|------|
| Architect | Early-return VFORK-EXEC after brief schedule; mark execd; let intermediate exit | Yes |
| Sentinel | Force `suspend=0` on REQ_init_process_done reply (req=4) as safety net | Yes |
| Scholar | wait4 treat spawn_exec as intermediate exit (status 0) | Yes |
| Engineer | Patch wineserver binary only | No (no rebuild path) |
| Pathfinder | Ship Architect+Sentinel+Scholar together | Yes |

## Decision
Majority: (1) VFORK-EXEC spin 8000→16 + execd=1 early, (2) zero suspend in 64-byte reply when last_ws_req==4, (3) wait4 spawn_exec as reaped.

## Success criteria
Serial: `[R288-VFORK]`, `[R288-NOSUSP]`, no hang on select after init, progress to wineboot work / `set_event`.
