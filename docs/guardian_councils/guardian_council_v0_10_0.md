# Guardian Council — v0.10.0 "Enumeration Pass"

**Date:** 2026-04-17
**Scope:** 8 hardware-enumeration + observability modules (PMM, ACPI, RTC, SMBIOS, MSI-X, notifier, FAT32, tracepoints).

## Architect
> "We've been building up from nothing and now we need to *find* the machine we're running on. ACPI + SMBIOS + RTC read the real firmware; PMM owns the physical layout; MSI-X, notifier, tracepoints wire everything together. FAT32 is the bridge — it's how we actually *read* an EFI System Partition. Build all eight; they depend on each other less than you'd think."
> **Vote: build breadth-first.**

## Sentinel
> "Every parser in this batch reads untrusted firmware bytes. Bound every length. Verify every checksum. RSDP has a checksum, ACPI headers have checksums, SMBIOS entry has a checksum — *fail closed* on mismatch. PMM bitmap must never over-run its backing buffer. FAT32 cluster chain walker must detect cycles (loop counter). Tracepoints drop under backpressure, never block."
> **Vote: build, with invariants — every parser validates structure size AND checksum before dereferencing anything."**

## Scholar
> "References to cite inline: ACPI 6.5 §5.2 (tables), SMBIOS 3.7 §4–7 (structures), Microsoft FAT spec §6–8 (BPB + FAT + dir). RTC: MC146818A bank 0 registers 0–9, status A Update-In-Progress bit 7. PMM: bitmap is the right choice for a 4K-page allocator when total RAM <~256 GB; buddy is overkill at our phase. MSI-X: PCI 3.0 §6.8.2 (table + PBA)."
> **Vote: build, with explicit citations in file headers pointing to the spec sections used.**

## Engineer
> "All 8 can be host-tested without real hardware. ACPI/SMBIOS/FAT32 take raw-byte inputs → parse → return structs; easy to fuzz with crafted buffers. PMM wraps a caller-owned bitmap buffer. MSI-X uses a synthetic allocator (no real MMIO writes). Notifier + tracepoints are pure C. Don't over-engineer: no dynamic allocation inside these modules — every buffer is caller-provided or fixed-size."
> **Vote: build, all 8, host-testable.**

## Pathfinder
> "v0.9.0 closed out the foundation layer. v0.10.0 is the bridge from 'software works' to 'software knows the hardware.' Once this lands, real-HW boot in QEMU can start enumerating CPUs from MADT, reading the RTC for wall time, parsing the ESP via FAT32, and emitting traces. This is the enabler for Phase 3."
> **Vote: build, ship as v0.10.0.**

## Verdict
**5-0 BUILD.** All parsers validate length + checksum before dereferencing. No dynamic allocation; buffers are caller-provided. Each file header cites the spec section it implements.
