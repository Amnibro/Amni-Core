---
task: v0.34.0 — Serve
date: 2026-04-19
verdict: 5-0 BUILD
---

# Guardian Council — v0.34.0 "Serve"

## Proposal
Seven network file/remote-access daemons: **smbd**, **nfsd**, **vsftpd**, **sshd_server**, **tftpd**, **nbd_server**, **rsync_daemon**.

## Architect
- Daemon-level connection/session tables, distinct from protocol/record layers:
  - `smbd` vs. existing `smb_share.h` — server with 16 client sessions, not share descriptor.
  - `nfsd` vs. existing `nfs_share.h` — export table + mount sessions, not share record.
  - `vsftpd` — FTP control channel sessions (anonymous flag, user, mode PASSIVE/ACTIVE).
  - `sshd_server` vs. existing `dropbear.h` — distinct listener-mode ssh daemon (host keys, key types {RSA, ED25519}, listen port).
  - `tftpd` — UDP trivial file transfer with per-session mode (NETASCII / OCTET).
  - `nbd_server` — network block device export (8 exports × flags {READONLY, WRITABLE}).
  - `rsync_daemon` — rsync modules × (path, read_only, auth_users).
- **Verdict:** BUILD.

## Sentinel
- Typed rejections:
  - smbd → rejected_dup_session, rejected_bad_share, rejected_not_authed, rejected_full.
  - nfsd → rejected_dup_export, rejected_unknown_export, rejected_readonly_write.
  - vsftpd → rejected_bad_mode, rejected_not_authed, rejected_anon_denied.
  - sshd_server → rejected_bad_keytype, rejected_dup_port, rejected_no_hostkey, rejected_full.
  - tftpd → rejected_bad_mode, rejected_empty_file, rejected_unknown.
  - nbd_server → rejected_dup_name, rejected_readonly_write, rejected_unknown.
  - rsync_daemon → rejected_dup_module, rejected_readonly_write, rejected_unknown.
- **Verdict:** BUILD.

## Scholar
- 0 collisions against 266 existing headers (smbd/nfsd chosen to coexist with smb_share/nfs_share).
- **Verdict:** BUILD.

## Engineer
- Fixed-size arrays, zero heap. Target +~125 T() assertions.
- **Verdict:** BUILD.

## Pathfinder
- Progression: v0.33.0 (3136) → v0.34.0 target ~3260 passes / 0 fails.
- **Verdict:** BUILD.

## Outcome
**5-0 BUILD.** Proceed with smbd / nfsd / vsftpd / sshd_server / tftpd / nbd_server / rsync_daemon.
