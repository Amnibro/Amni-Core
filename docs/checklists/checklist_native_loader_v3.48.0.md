# Checklist — v3.48.0 full native ET_EXEC loader (paging-window)

- [x] Backups → `backups/{loader_elf.c,linuxabi.c,efi_main.c,loader.h,linuxabi.h}.v3.48.0.bak`
- [x] linuxabi.c: globals g_lx_win_cr3/g_lx_fw_cr3 + amni_linux_set_win_cr3; amni_linux_run saves firmware CR3, switches to window CR3 before the asm jump (prepended movq cr3), restores firmware CR3 in the jv!=0 exit-longjmp branch
- [x] loader_elf.c ET_EXEC (!is_pie): window path — round [min,max] to 2MiB, g_win_alloc(vstart,span) hook (efi_alloc block + amni_sub_map_window + set win_cr3), copy PT_LOAD to phys+(vaddr-vstart), win_exec=1, entry_addr=linked e_entry; new amni_elf_set_window_alloc + win_exec field (loader.h)
- [x] efi_main: lx_window_alloc hook + register (amni_elf_set_window_alloc); reset win_cr3=0 before each linux load; AT_PHDR=linked PT_PHDR p_vaddr for win_exec (has-interp/claude)
- [x] programs/exectest.c (raw-syscall write "exec-win-17"+exit) built ET_EXEC@0x200000 (-static -no-pie -Ttext=0x200000); added to programs/build.sh + build_all staging
- [x] VERIFIED in-VM: `linux /exectest` → entry=0x200000 → "exec-win-17" → exit 0, ENOSYS none = native ET_EXEC at a firmware-occupied address RUNS via the window loader
- [x] run_tests ALL GREEN (loader_elf win_exec field additive; test_linuxabi/PE untouched)
- [x] exectest re-confirm (OK) + boot_smoke PASS + flagship OK + busybox ls OK (ET_DYN unchanged)
- [x] native claude --version attempt: INCONCLUSIVE — qclaude serial ended at "AUTORUN: done" (2953B), the dhcp/claude commands were never captured (vvfat/boot-timing artifact with the 242MB binary in the FAT image; NOT a loader fault). Scoped v3.49.0 (longer boot wait + maybe stage claude via a separate path).
- [x] changelog + node_plan + arch-map + memory + USB (701952 B) + commit/push
- Next (v3.49.0): retry native claude --version with a longer post-boot wait / lighter FAT image; iterate on whatever it surfaces (interp under window CR3 / Bun threads / AT_PHDR / 233MB alloc) → native Claude Code version print.
