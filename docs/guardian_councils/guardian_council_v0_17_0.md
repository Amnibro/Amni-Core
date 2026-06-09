# Guardian Council — v0.17.0 "Steward"

**Date:** 2026-04-19
**Theme:** The OS as a long-term steward of resources. Storage hierarchies (LVM, RAID, snapshots), time-based automation (cron), user-facing state (keyring, quota), and discovery (automount).

## Verdict: 5-0 BUILD

### Architect
None of these modules touch GPU, scheduler, or networking internals. They layer cleanly on existing primitives: LVM sits above block.c, RAID above LVM, snapshot above parttab. Keyring is a slot table with encryption via crypto.c (conceptually — this pass just tracks ciphertext). Quota is stateful bookkeeping. Automount listens to usb_hotplug.c semantics. Cron is a tick-driven scheduler already prototyped in service.c.

### Sentinel
Hard rails:
- **cron**: cap 64 jobs; reject negative or overflow minute/hour/dom fields; never execute with wildcard permissions.
- **lvm**: never destroy a volume group containing an active logical volume; reject overlapping extent allocations.
- **raid**: RAID 1/5 require ≥2 devices; reject degraded+degraded (double failure); reject mismatched device sizes beyond ±5%.
- **snapshot**: never delete the last snapshot if marked protected; copy-on-write integrity — track parent chain.
- **keyring**: reject store of zero-length secret or duplicate key; mask all key material in telemetry (never log plaintext).
- **quota**: hard > soft; grace period capped at 7 days; usage over hard = always reject.
- **automount**: refuse to mount a device that is already mounted; require fs_type whitelist (ext4, vfat, exfat, ntfs, iso9660).

### Scholar
- cron: POSIX cron fields minute/hour/day-of-month/month/day-of-week. Star = any; comma-list and ranges deferred (track single value or star per field for v0.17).
- LVM2: PE (physical extent) = 4 MiB default. PV → VG → LV layering. LV extent = int count × PE.
- mdadm: metadata superblock with level/raid_disks/chunk_size. For v0.17, track topology only, no block mapping.
- Copy-on-write snapshots: parent + delta list; restore walks chain.
- Secret Service API (freedesktop.org): collection + item; per-collection unlock.
- Disk quota (RFC-style): soft limit + hard limit + grace period + over_quota_since_ms.
- Automount: /etc/fstab entry + udev-style hotplug handler.

### Engineer
Files:
- `cron.c` / `cron.h`
- `lvm.c` / `lvm.h`
- `raid.c` / `raid.h`
- `snapshot.c` / `snapshot.h`
- `keyring.c` / `keyring.h`
- `quota.c` / `quota.h`
- `automount.c` / `automount.h`

Caps: 64 cron jobs, 8 PVs × 4 VGs × 16 LVs, 4 RAID arrays × 8 devices, 16 snapshots, 32 keyring items × 4 collections, 64 quota users, 8 automount entries.

### Pathfinder
All modules independent. Target: +70+ assertions, 0 failures.

## Decision
5-0 **BUILD**.
