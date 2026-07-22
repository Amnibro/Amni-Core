# checklist wine r285 create_mapping mfs dup v1

- [x] Scan r284 wall: create_mapping(file_handle=0004)=INVALID_HANDLE
- [x] Root: wineserver dup_fd_object calls dup(mfs_fd); mfs had no dup â†’ EBADF â†’ INVALID_HANDLE
- [x] Guardian council r285
- [x] Backup linuxabi.c â†’ backups/linuxabi.c.v285.bak
- [x] Implement mfs dup(32)/dup2(33)/dup3(292)/fcntl F_DUPFD
- [x] Bump MFS_N 48â†’128; fillstat st_dev + exec bits + st_blocks
- [x] Build BOOTX64.EFI
- [x] vbox_test r285b
- [x] Serial: MFS-DUP + create_mapping=0; set_event not yet
- [x] Update changelog / architecture-map / status

