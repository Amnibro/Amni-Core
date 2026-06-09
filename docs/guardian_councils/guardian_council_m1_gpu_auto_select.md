# Guardian Council — M1 GPU Auto Driver Selection (v0.6.0)

**Convened:** 2026-04-17
**Subject:** Phase 2 milestone M1 — enumerate every GPU on the PCI bus, identify vendor + architectural generation, and auto-register the right driver family.

## Five Guardians

### 1. Architect — "Strategy pattern with vtable per generation"
Proposed a `gpu_driver_vtable_t` struct with function pointers for `clear`, `blit`, `submit_pm4`, `ring_init`, etc., and one implementation per generation (GCN, RDNA1, RDNA2…, Maxwell, Pascal…). `gpu_auto_select` picks the vtable and hands it to the compositor. Maximally flexible. Concern: overkill for M1 — we only need *detection + registration* now, not the command-submission layer (that's M3-M5).

### 2. Sentinel — "Don't add new files; extend existing scaffolding"
Proposed cramming everything into `driver_vendor.c` — generation enum, range table, dispatch. Rejected: `driver_vendor.c` already has a well-focused purpose (vendor detect + opt profile). Mixing in the dispatch logic and PCI class scan would bloat it and tangle concerns.

### 3. Scholar — "Table-driven generation detection"
Proposed a static `const` table of `(vendor, device_id_low, device_id_high, generation, family_name)` rows, iterated linearly. Easy to extend by adding rows when a new generation ships. Self-documenting (the table *is* the knowledge). Matches how Linux `drivers/gpu/drm` and Mesa dispatch. Minimal new surface.

### 4. Engineer — "PCI enum via EFI_PCI_ROOT_BRIDGE_IO, not raw 0xCF8/0xCFC"
Argued that on UEFI we already have `EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL` and `EFI_PCI_IO_PROTOCOL` — using the raw legacy config mechanism bypasses firmware resource claims and risks races. For the kernel context (efi_main.c side), prefer the protocol. For the Phase 1 host-sim library (`pci_real.c`), raw config access is fine because it's a Linux/Windows host stub. Two code paths, one for each world. Accepted as a split concern.

### 5. Pathfinder — "Ship detection first, stubs for the rest"
Proposed: for M1, implement only (a) multi-vendor PCI class-0x03 scan, (b) generation table + detection, (c) registry auto-register with per-(vendor,generation) driver *stubs* that log identification. No PM4, no VRAM, no rings yet — those earn their own milestones (M3-M5). Keeps M1 shippable and testable in isolation.

## Vote
- **Scholar + Pathfinder (table-driven detection, stubs for now)** — 4 votes (Architect conceding since a vtable can layer on top of this later without refactor; Engineer conceding on the split-path design).
- **Sentinel (single-file cramming)** — 1 vote.

## Resolution
**Scope M1 to detection + registration only.** The deliverable:
1. `driver_vendor.h/.c`: add `amni_gpu_generation_t` enum, family name helper, and a `amni_drv_detect_generation(vendor_id, device_id)` function backed by a static `const` table of device-ID ranges.
2. `pci.h` + `pci_sim.c` + `pci_real.c`: add `pci_enumerate_gpus(pci_device_t* out, int max_count)` that scans for PCI class code 0x03 (display controller) across all vendors.
3. New `src/kernel/gpu_auto.c` + `include/amni_core/gpu_auto.h`: `amni_gpu_auto_register(registry, pci_device_t*)` dispatches to a per-(vendor,generation) `amni_driver_desc_t`.
4. New stub drivers: `src/drivers/gpu_amd.c`, `gpu_nvidia.c`, `gpu_intel.c` — probe/init/shutdown stubs that record identification into an `amni_gpu_ident_t` passed as `hw_ctx`.
5. **Deferred to M2-M5:** real PCI config I/O, MMIO BAR mapping, PM4/SDMA rings, VRAM slab wiring, GPU scanout.

No changes to `efi_main.c` yet — this milestone lives in the amni_core library tree. Wiring into the EFI kernel boot path is M2.
