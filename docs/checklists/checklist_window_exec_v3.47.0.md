# Checklist — v3.47.0 window-exec primitive (run code under a non-identity CR3)

- [x] Backups → `backups/{ksubstrate.c,ksubstrate.h,efi_main.c}.v3.47.0.bak`
- [x] `amni_sub_map_window(vaddr_base,size,phys_base)→cr3` (ksubstrate.c): resident multi-2MiB-page window (g_win2_*), identity 16GiB elsewhere
- [x] `amni_sub_run_window_probe(vaddr,phys)`: write stub→phys, map window, switch CR3, CALL stub@vaddr (reads+incs+writes identity scratch, returns 17), restore CR3. Diagnostic return codes.
- [x] BUG fixed: kernel = Win64 ABI (first arg RCX not RDI) → stub `8B 01`(mov eax,[rcx]) not `8B 07`. (Guest ELF still SysV via amni_linux_run asm jump.)
- [x] `pgrun` cmd (efi_main, gated/manual) + `scripts/qpgrun.ps1`
- [x] VERIFIED in-VM: pgrun → result 0x1 = **WINDOW EXEC VERIFIED** (code at vaddr 0x200000 runs from fresh phys 0x7BE00000 + touches identity scratch), firmware CR3 restored, boot services intact
- [x] run_tests ALL GREEN (test_linuxabi untouched)
- [x] boot_smoke PASS + pgrun (re-verified) + pgwin v3.45 (still verified) + flagship OK
- [x] changelog + node_plan + arch-map + memory + USB (701440 B) + commit/push
- Next (v3.48.0): WIRE the loader — loader_elf ET_EXEC path = alloc contiguous block + amni_sub_map_window over [min_vaddr,max_vaddr] + copy segments to identity-phys + set global window CR3; amni_linux_run switches CR3 before jump + restores after exit longjmp; prove on a tiny -Ttext=0x200000 static ET_EXEC THEN the 233MB native claude --version.
