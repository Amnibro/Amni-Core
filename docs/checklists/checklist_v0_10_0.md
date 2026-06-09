# Checklist — v0.10.0 "Enumeration Pass"
Scope: bridge from "software works" to "software knows the hardware." 8 modules, all API-stable + host-testable.

## Modules
- [x] `amni_core/pmm.h` + `src/kernel/pmm.c` — bitmap page allocator
- [x] `amni_core/acpi_tables.h` + `src/kernel/acpi_tables.c` — RSDP/XSDT/MADT/FADT
- [x] `amni_core/rtc.h` + `src/drivers/rtc.c` — CMOS RTC via callback
- [x] `amni_core/smbios.h` + `src/kernel/smbios.c` — DMI walker
- [x] `amni_core/msix.h` + `src/kernel/msix.c` — synthetic MSI-X allocator
- [x] `amni_core/notifier.h` + `src/kernel/notifier.c` — named topic bus
- [x] `amni_core/fat32.h` + `src/filesystem/fat32.c` — read-only FAT32
- [x] `amni_core/tracepoint.h` + `src/kernel/tracepoint.c` — tracepoint ring

## Ceremony
- [x] Guardian council convened (`guardian_council_v0_10_0.md`)
- [x] Backups: Makefile, test_kernel.c, architecture-map.md, changelog.md → `.v0.9.0.bak`
- [x] Makefile: add 8 new `.c` files to CORE_SRCS
- [x] Tests: `test_pmm/rtc/notifier/msix/tracepoint/fat32_smbios_stubs` in `tests/test_kernel.c`
- [x] WSL gcc compile check: `gcc -O2 -Wall -Wextra -Iinclude -c <file>` clean on all 8 sources
- [x] `docs/architecture-map.md`: append v0.10.0 modules under §3.6
- [x] `changelog.md`: v0.10.0 entry with all 8 modules
- [x] Rikku summary to user
