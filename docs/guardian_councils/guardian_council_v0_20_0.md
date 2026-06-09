# Guardian Council — v0.20.0 "Curate"

**Date:** 2026-04-19
**Theme:** What a user does with their desktop. File browsing, trash, search, timers, kernel modules, notification history, calendar.

## Verdict: 5-0 BUILD

### Architect
Each module is something the user invokes daily on a Linux Mint box. file_manager and trash are paired — moving to trash is the file_manager's primary delete path; trash holds the indirection. desktop_search indexes the file_manager's tree. timers is the systemd timer model. modloader is the dynamic kernel module path. notifications_history persists what the live notification module already shows. calendar is the ICS event store + recurrence engine.

### Sentinel
- **file_manager**: rename refuses if target name exists in same dir; copy/move refuses if dest is the same path; size accounting always non-negative.
- **trash**: trashed entries hold original path + delete-time; restore must find the original parent (rejected_orphan); empty zeroes the lot; capacity bounded.
- **desktop_search**: query is case-insensitive substring; index dedupes by path; remove zeroes the slot; result count clamped.
- **timers**: interval timers fire at `now ≥ next_fire`; calendar timers match minute/hour/dow wildcards; never fire while disabled.
- **modloader**: load refuses duplicate name (rejected_dup); unload refuses if `ref_count > 0` (rejected_in_use); locked module rejects unload (rejected_locked).
- **notifications_history**: ring buffer; oldest evicted on overflow; per-app filter; severity ≤ 4.
- **calendar**: events sorted by start; recurrence DAILY/WEEKLY/MONTHLY; rejection on end<start.

### Scholar
- Nautilus / Nemo: directory listing, copy/move/rename/trash.
- freedesktop.org trash spec: `~/.local/share/Trash/{files,info}/`.
- recoll / mlocate: substring + content index.
- systemd timer units: `OnCalendar=` and `OnUnitActiveSec=`.
- Linux kernel modules: insmod/rmmod/lsmod, ref_count gating unload.
- Notification history: GNOME Shell calendar pane retains past notifications.
- iCalendar RFC 5545: VEVENT, RRULE FREQ=DAILY/WEEKLY/MONTHLY.

### Engineer
Files:
- `file_manager.c` / `file_manager.h`
- `trash.c` / `trash.h`
- `desktop_search.c` / `desktop_search.h`
- `timers.c` / `timers.h`
- `modloader.c` / `modloader.h`
- `notifications_history.c` / `notifications_history.h`
- `calendar.c` / `calendar.h`

Caps: 64 file entries, 32 trashed, 256 search index, 32 timers, 32 loaded modules, 64 history entries, 64 calendar events.

### Pathfinder
Independent modules. Target: +70 asserts, 0 failures.

## Decision
5-0 **BUILD**.
