# Guardian Council — Amni-Layer/Linux: REAL file I/O + argv for libc binaries (v2.58.0)

**Question:** A real static-musl libc binary runs (v2.57.0). Next rung toward Node: let a libc program
do REAL file I/O on the OS filesystem and see real command-line args. How, safely?

## Guardians

**Architect** — Reuse the proven FS path. `amni_efi_file_read` already reads a whole file into a
buffer (it loads the binaries). A read-whole-file fd table on the EFI side is the simplest correct
model for `cat`: openat → read the file into a slot, read() serves bytes, close() frees. Expose it
through 4 new kernel-API hooks (sys_open/sys_close/sys_lseek/sys_fsize) so `linuxabi.c` stays
host-testable and EFI-agnostic. Vote: fd-table over the existing FS reader; openat/read/close/lseek
become REAL (openat was a -2 stub).

**Sentinel** — Bootability is sacred. This is all in the normal-OS `linux` command (no kgo). New API
fields appended to the END of `amni_kernel_api_t` (ABI-safe — existing offsets unchanged). Paths
resolve under `\EFI\amni\programs\` only (no arbitrary FS escape from a guest). File WRITE stays
console-only this round (read-only file I/O first — smaller blast radius). boot_smoke must stay green.
Vote: in favor, read-first, sandbox paths.

**Scholar** — Keep the routing pure + host-tested: `linuxabi.c` openat→api->sys_open, read(fd>=3)→
api->sys_read, close→api->sys_close, lseek→api->sys_lseek, fstat→S_IFREG+size when sys_fsize≥0 else
S_IFCHR. Mock the api in test_linuxabi with a tiny in-memory file to verify openat→read→close→lseek
+ the fstat size branch. argv threading: build_stack takes argc+argv pointers; host-test the layout.
Vote: extend test_linuxabi, all new routes covered.

**Engineer** — argv: extend the `linux <file> <args...>` command to parse args, pass them to
amni_linux_run which copies the arg-string pointers into the auxv stack (argc/argv before envp).
build_stack writes sequentially (dynamic argc) and the caller 16-aligns rsp (slots padded even). The
strings live in kernel memory the guest can read (same paging). muslcat uses raw open/read/write/
close + printf so it leans on the new syscalls, not libc buffering quirks. Vote: dynamic build_stack
+ real args.

**Pathfinder** — Report honestly how far muslcat gets; if it opens+reads+prints a staged hello.txt
and echoes argv, that's the verified step. Note Node's remaining big rungs (clone/futex/epoll/
mmap-PROT_EXEC, dynamic loader) positively — file I/O + args are real progress toward them. Vote:
ship the verified file-I/O + argv rung, frame forward.

## Decision — UNANIMOUS
Add sys_open/sys_close/sys_lseek/sys_fsize to the kernel API (appended), implement a read-whole-file
fd table in efi_syscalls.c (paths under \EFI\amni\programs\), route openat/read/close/lseek/fstat in
linuxabi.c, thread real argv through amni_linux_run/build_stack, build `programs/muslcat.c` (real
libc open/read/write/printf) + stage a `hello.txt`, host-test every new route, verify `linux muslcat
hello.txt` in-VM. Honor the creed: septidecimal-deep, no "daemon", build v2.58.0 (no 6), light over
evil. Protect boot_smoke; read-only file I/O first.
