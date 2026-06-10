# Guardian Council — v3.72.0: shared memory (memfd_create + shared mmap + ftruncate)

GUI rung 3. The compositor model: clients render pixels into a shared-memory buffer, pass the fd over the unix socket, compositor mmaps it + blits to the GOP framebuffer. Need memfd_create + a shared mmap of it.

## Architect
New FK_MEMFD fd kind: an fd backed by an anonymous region. memfd_create(319) → fd (no backing yet). ftruncate(77) → allocate `len` bytes (efi_sys_mmap) as the backing. mmap(fd) → return the SAME backing pointer (shared) — in our single identity-mapped address space, returning one backing for all mappers IS shared memory (writes via one mapping visible to all). offset honored (data+offset).

## Sentinel
DOUBLE-FREE HAZARD: the backing is an efi_sys_mmap (free_pages) allocation; the guest's mmap(memfd) goes through case-9 which lx_mt_add-tracks the returned backing → reclaim frees it on exit. So memfd close must NOT free it (would double-free) AND must NOT fall into the close path's default FK_FILE branch (which free_pool's — corruption on a free_pages region). Add an explicit FK_MEMFD close branch that frees nothing (reclaim handles the tracked mapping; unmapped memfd leaks minorly — acceptable). Additive kind → existing fds untouched. boot_smoke + qreg + qrg green.

## Scholar
Real Linux: mmap(memfd, MAP_SHARED) maps the same physical pages; MAP_PRIVATE = COW. For shm/compositor MAP_SHARED is used — return shared for FK_MEMFD (note MAP_PRIVATE-COW as a scope item). ftruncate grows the backing (copy old on grow). memfd_create flags (MFD_CLOEXEC etc.) ignored — harmless.

## Engineer
1. FK_MEMFD kind. 2. efi_sys_memfd_create(name,flags)→fd. 3. efi_sys_ftruncate(fd,len): FK_MEMFD→alloc/grow backing+size; else return 0. 4. mmap_fd: FK_MEMFD top branch → return data+offset (shared, no fresh alloc/copy). 5. close: explicit FK_MEMFD no-free branch. 6. api wiring + linuxabi cases 319/77. 7. programs/shmtest.c (memfd_create→ftruncate(4096)→mmap ptrA→write pattern→mmap ptrB→B sees pattern→shmtest-ok-17). Add to qreg.

## Pathfinder
Ship memfd+shared-mmap verified by shmtest = rung 3. With socketpair (v3.71) + shm + the GOP framebuffer we already own, an IN-PROCESS first-window demo (client surface → compositor blit → framebuffer) is the next visible milestone — defer multiprocess (CR3-fork) and named sockets.

## Verdict
MAJORITY: implement memfd_create + ftruncate + shared mmap of FK_MEMFD (Architect/Engineer), guarding the double-free/free_pool hazard with an explicit close branch (Sentinel), MAP_SHARED semantics (Scholar), verified by shmtest (Pathfinder).
