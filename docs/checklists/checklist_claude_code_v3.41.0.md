# Checklist — v3.41.0 REAL Claude Code staged + ET_EXEC loading + shutdown(48)

- [x] Backups → `backups/{linuxabi.c,fetch_node.sh,loader_elf.c,loader.h}.v3.41.0.bak`
- [x] shutdown(48) → 0 (FIN still sent at close; python http.server needs no half-close — documented simplification)
- [x] DISCOVERY: @anthropic-ai/claude-code npm = thin installer; real product = native binaries incl **claude-code-linux-x64-musl 2.1.170**: 242MB ELF, ET_EXEC (0x200000→~0xE8A0000), interp /lib/ld-musl-x86_64.so.1 — exactly our personality's ABI
- [x] ET_EXEC fixed-address loading: `amni_elf_set_fixed_alloc` hook (loader_elf.c) + `efi_alloc_at` (AllocateAddress) in efi_main; mem at min_vaddr + base_offset=min_vaddr → all existing loader math unchanged; registered BEFORE the main-ELF load
- [x] fetch_node.sh stages the musl binary (cached tarball gitignored) → guest /usr/bin/claude
- [x] New scripts/qclaude.ps1 (-m 2048, dhcp, 180s drain, build/claude_serial.txt)
- [x] First attempt: 242MB file READ from vvfat OK; "ELF load failed" → instrumented efi_alloc_at (prints addr/pages/status on AllocateAddress failure)
- [x] Diagnosed: `fixalloc FAIL addr=0x200000 pages=0xe69e st=0xe(EFI_NOT_FOUND)` — the linked range is NOT free under OVMF boot services (firmware ~0x800000 inside LOAD1) → identity placement impossible without owning paging. Paths scoped: JS-era claude-code on our Node (v3.42) OR paging-window remap (substrate).
- [x] run_tests ALL GREEN; boot_smoke PASS
- [x] Regressions green: FLAGSHIP all-four, execve uname→Linux, qdyn muslthread, qnodenet HTTP 200 (shutdown(48) verified harmless)
- [x] changelog + node_plan + arch-map + memory + USB + commit/push
