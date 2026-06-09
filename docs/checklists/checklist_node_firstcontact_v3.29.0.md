# Checklist — v3.29.0 stock Node first-contact + mmap MAP_FAILED fix

- [x] Guardian council (5/5) + backup efi_syscalls.c.v3.29.0.bak
- [x] Scope stock Node: Alpine nodejs-22.22.2-r0, 52MB binary + 17-lib closure (14 apks), interp /lib/ld-musl
- [x] scripts/fetch_node.sh: download nodejs + dep apks, stage node->/usr/bin + libs(sonames)->/usr/lib (+ /etc/ld-musl-x86_64.path); binaries NOT committed (gitignored build/)
- [x] scripts/qnode.ps1: run `linux /usr/bin/node --version`, save full serial to build/node_serial.txt
- [x] programs/linuxopen.c probe (open/fstat/read/mmap/MAP_FIXED of staged libs) + build.sh + build_all staging
- [x] FIRST CONTACT (qnode): ld.so loaded 52MB node + entered + attempted all 19 libs; ENOSYS none; libs failed "No error information"
- [x] linuxopen probe: open/fstat/read/mmap/MAP_FIXED of staged libz + ld-musl ALL work in isolation (magic ok, MAP_FIXED overlay ok)
- [x] FIX: efi_sys_mmap returns -ENOMEM (not NULL) on alloc failure so musl detects MAP_FAILED; mmap_fd propagates -errno
- [x] Re-run: error now "Exec format error" (ENOEXEC) -- the real precise gap (NULL-misread fixed), still ENOSYS none, exit 127
- [x] run_tests (5399/0) + boot_smoke PASS (kernel changed by mmap fix)
- [x] Regression: dynhello/busybox/static unaffected (mmap fix only changes failure return)
- [x] docs/node_plan.md: Node first-contact + dep closure + precise next gap (map_library ENOEXEC under ld.so)
- [x] changelog + arch-map + memory + version bump 3.29.0
- [x] refresh USB D: (build_all THEN copy)
- [x] commit + push origin/master (tooling + fix; NO node binaries)
