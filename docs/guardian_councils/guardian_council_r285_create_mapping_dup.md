# Guardian Council r285 — create_mapping INVALID_HANDLE

## Problem
r284: create_file wineboot = 0 handle=0004; create_mapping(file_handle=0004, SEC_IMAGE) = INVALID_HANDLE; close_handle(0004) still works.

## Guardians

### Architect
close_handle success means handle exists → not get_handle miss. INVALID_HANDLE from file_set_error(EBADF) path is more likely (dup/fstat).

### Sentinel
wine create_mapping → get_fd_object_for_mapping else dup_fd_object → `dup(unix_fd)`. MFS open returns 4096+; no mfs case for syscall 32.

### Scholar
file_set_error: EBADF → STATUS_INVALID_HANDLE. Matches log exactly.

### Engineer
Add mfs_syscall cases 32/33/292 + fcntl F_DUPFD; refill same inode; log [MFS-DUP]. Bump MFS_N.

### Pathfinder
After create_mapping=0 expect get_image_params pread PE + map_view / set_event.

## Vote
5/5 Engineer path.

## Decision
Ship mfs dup family as r285.
