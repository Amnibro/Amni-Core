# Checklist — M1 GPU Auto Driver Selection (v0.6.0)

**Date:** 2026-04-17
**Scope:** First Phase 2 milestone. Enumerate every GPU on the PCI bus, detect vendor + architectural generation, auto-register the correct driver family into the driver registry. Detection + registration ONLY; actual command submission is M3-M5.

## Sequential Changes
- [ ] `include/amni_core/driver_vendor.h`: add `amni_gpu_generation_t` enum (AMD GCN1-5, RDNA1-4; NVIDIA Maxwell–Blackwell; Intel Gen9/11/12, Arc).
- [ ] `include/amni_core/driver_vendor.h`: add `amni_gpu_ident_t` struct (vendor, generation, device_id, family_name pointer).
- [ ] `include/amni_core/driver_vendor.h`: declare `amni_drv_detect_generation(uint32_t vendor_id, uint32_t device_id)` and `amni_drv_family_name(amni_gpu_generation_t)`.
- [ ] `src/drivers/driver_vendor.c`: implement generation table (static const array of vendor/device-id range rows), detection function, and family name lookup.
- [ ] `include/amni_core/pci.h`: extend `pci_device_t` with `class_code` and `subclass`; declare `pci_enumerate_gpus(pci_device_t* out, int max_count)`.
- [ ] `src/kernel/pci_sim.c`: extend sim table with a second AMD GPU (RDNA2) and an NVIDIA Ampere stub, plus an Intel Arc stub, so tests can exercise multi-vendor dispatch. Implement `pci_enumerate_gpus` scanning for class 0x03.
- [ ] `src/kernel/pci_real.c`: implement `pci_enumerate_gpus` via 0xCF8/0xCFC legacy config access (host-sim only; UEFI kernel path will use the PCI Root Bridge protocol in a later milestone).
- [ ] `include/amni_core/gpu_auto.h`: declare `amni_gpu_auto_register(amni_driver_registry_t* reg, const pci_device_t* gpu, amni_gpu_ident_t* out_ident)`.
- [ ] `src/kernel/gpu_auto.c`: implement auto-register — detect vendor + generation, look up stub descriptor, register into registry, populate ident.
- [ ] `src/drivers/gpu_amd.c`: stub probe/init/shutdown that logs `[gpu-amd] <family> detected` and returns success.
- [ ] `src/drivers/gpu_nvidia.c`: same pattern for NVIDIA families.
- [ ] `src/drivers/gpu_intel.c`: same pattern for Intel families.

## Verification
- [ ] Host-sim build (`make test`): 162 existing assertions still pass.
- [ ] New unit test exercising `amni_gpu_auto_register` across AMD/NVIDIA/Intel sim PCI entries — expect 3 distinct families registered with correct generation tag.
- [ ] No breaking changes to existing `pci_find_amd_gpu` signature (backward-compat kept).
- [ ] `amni_drv_detect_vendor` continues to return the same values for the 3 vendor IDs it knew about.

## Backups
- [ ] `backups/driver_vendor.{c,h}.v0.5.16.bak`
- [ ] `backups/pci.h.v0.5.16.bak`
- [ ] `backups/pci_sim.c.v0.5.16.bak`
- [ ] `backups/pci_real.c.v0.5.16.bak`

## Deferred to M2
- Wire `amni_gpu_auto_register` into `efi_main.c` boot path after GOP init.
- Replace `pci_real.c` I/O-port access with UEFI `EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL` in the kernel context.
- Report detected GPU in the kernel terminal startup banner.
