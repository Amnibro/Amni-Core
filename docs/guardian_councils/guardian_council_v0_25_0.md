# Guardian Council — v0.25.0 "Fringe"

## Convened 2026-04-19 for /loop autonomous iteration

### Architect
Seven modules that bind the OS to the world beyond the screen: plymouth (boot splash), luks (encrypted volumes), sane_scan (scanner backend), smb_share (SMB/CIFS NAS mounts), nfs_share (NFS mounts), rtkit_sched (realtime priority broker), gvfs_mount (GNOME VFS virtual mounts). None collide with the 179 existing headers (smbios.h is System Management BIOS, distinct from smb_share.h). Verdict: **BUILD**.

### Sentinel
- **plymouth**: set_progress clamped to [0, 100]; set_message refuses empty; quit idempotent.
- **luks**: unlock refuses already-unlocked; unlock refuses wrong passphrase; lock refuses already-locked; add/remove volume dedup on device path.
- **sane_scan**: begin refuses busy device; commit only after begin; abort returns device to idle.
- **smb_share**: mount refuses duplicate local mount_point; server+share dup also rejected; credentials never logged.
- **nfs_share**: mount refuses duplicate mount_point; export path non-empty; version ∈ {3, 4}.
- **rtkit_sched**: grant refuses priority above ceiling (20 default); tid must be known; revoke refuses not-granted.
- **gvfs_mount**: mount refuses duplicate uri; supported schemes enumerated (smb, ftp, sftp, dav, trash, recent).

### Scholar
- Plymouth boot splash protocol
- LUKS2 header / cryptsetup
- SANE (Scanner Access Now Easy) backend model
- SMB3 / CIFS mount.cifs
- NFSv3 / NFSv4 mount.nfs
- RealtimeKit (rtkit) D-Bus service
- GVFS (GNOME Virtual File System) backends

### Engineer
Caps: 1 plymouth context (singleton boot state), 4 luks volumes × 64-char passphrase, 2 sane devices (flatbed + ADF typical), 8 smb mounts, 8 nfs mounts, 16 rtkit grants, 8 gvfs mounts. All fixed-size.

### Pathfinder
Build order: plymouth, luks, sane_scan, smb_share, nfs_share, rtkit_sched, gvfs_mount. ~60 new T() calls projected.

## Verdict: **5-0 BUILD**
