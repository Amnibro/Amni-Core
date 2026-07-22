# Checklist: Wine pipe generation tags r261 v1

- [x] Guardian council majority on approach
- [x] Backup efi_syscalls.c to backups/efi_syscalls.c.v261.bak
- [x] Add g_pipes[].gen + efi_file_t pipe_gen/pipe_gen2
- [x] pipe_live() + PIPE-STALE / PIPE-GEN-MISMATCH serial markers
- [x] Tag gens on pipe/socketpair/connect/accept alloc
- [x] Bump gen on pipe free (close)
- [x] SCM send/recv carry gens (scm_data/scm_size for non-memfd)
- [x] Guard UNIX/PIPE read/write/readable with pipe_live
- [x] efi_fd_alloc zeros pipe_gen fields
- [x] Build BOOTX64.EFI
- [x] make_efi_disk + vbox_test r261 Mem=4096
- [x] r261 hard reject: REGRESSED gen6 (no open_mapping; gen==0 false neg)
- [x] r261b observe mode: open_mapping restored; ZERO gen mismatches
- [x] Finding: reply steal is same-pipe dual-use (UXW fd=18 pi=13 + STR fd=27 pi=13), NOT UAF
- [ ] r262: fix reply vs msg_fd sharing pi (fd identity diag + ownership)
- [x] Update changelog.md + wine_investigation_status
- [ ] User confirms before claiming complete
