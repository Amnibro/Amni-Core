# Guardian Council — Amni-Layer/Linux: directory listing (getdents64) (v2.71.0)

**Question:** Fast, high-value verified step toward Node/a shell: let a libc binary list a directory.

- **Architect:** Reuse the read-whole model. On open of a directory, serialize the EFI dir entries
  (amni_efi_file_list) into a linux_dirent64 buffer in the fd slot; getdents64(217) then just serves
  bytes like read(). No new api hook. Vote: dir-mode fd + getdents64→sys_read.
- **Sentinel:** Normal-OS only, paths under \EFI\amni\programs\, bounded buffer freed on close.
  boot_smoke green. Vote: in favor.
- **Scholar:** fstat must report S_IFDIR for dir fds (musl opendir verifies via fstat) — overload
  sys_fsize to return -2 for dirs; host-test the dir-mode + getdents64 routing. Vote: extend tests.
- **Engineer:** amni_efi_file_read currently SUCCEEDS on a directory (reads raw dir bytes) -> make it
  reject dirs (EFI_FILE_DIRECTORY attr) so open falls to the dir-list branch; strip the trailing
  backslash for the dir-itself path. fcntl(72)->0 for opendir's cloexec. Vote: implement.
- **Pathfinder:** Verified step = a real `ls` of the OS FS. Honors "pick up the cadence" (fast,
  concrete) while the clone/threads epic gets its own dedicated run. Vote: ship it.

## Decision — UNANIMOUS
Dir-mode fd (serialize amni_efi_file_list -> linux_dirent64), getdents64(217)->sys_read, fstat dir via
sys_fsize=-2 -> S_IFDIR, amni_efi_file_read rejects directories, fcntl->0; `programs/musldir.c`
(opendir/readdir); host-test + in-VM verify. Creed: v2.71.0 (no 6), septidecimal, light over evil.
