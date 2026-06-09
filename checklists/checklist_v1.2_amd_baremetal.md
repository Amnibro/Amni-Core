# Task: AMD Bare-Metal GPU OS - Phase 1 Implementation
## Version: v1.2 (February 21, 2026)

## Environment & Toolchain
- [ ] Install LLVM/Clang with `amdgcn-amd-amdhsa` target support
- [ ] Configure Makefile for cross-compiling C to AMD Code Object (ELF)
- [ ] Set up QEMU or physical testbed for PCI passthrough testing

## CPU-GPU Bridge (PCIe & MMIO)
- [x] Write PCI bus scanner in C to locate AMD GPU (Vendor ID 0x1002) (host-sim)
- [x] Read PCI configuration space to extract BAR0 (VRAM) and BAR2/5 (MMIO) physical addresses (host-sim)
- [x] Map MMIO BAR into CPU virtual memory (simulated backend)
- [x] Verify read/write access to a safe MMIO register (simulated MMIO map)
- [ ] Replace simulation backend with real PCI config access (`inl/outl` or ECAM)
- [ ] Replace simulation MMIO with `/dev/mem` or UEFI map implementation

## Command Processor & Ring Buffers
- [x] Define AMD PM4 packet header/opcode constants (host-sim)
- [x] Allocate ring buffer and initialize `CP_RB_RPTR` and `CP_RB_WPTR` (host-sim)
- [x] Write Ring Buffer physical address to `CP_RB_BASE` register (host-sim)
- [x] Implement packet submission function (write to ring, update WPTR doorbell) (host-sim)
- [ ] Move PM4 constants/types into shared headers for kernel+driver reuse

## Initial Execution Test
- [x] Craft a simple PM4 NOP packet sequence (host-sim)
- [x] Submit to Ring Buffer and verify `CP_RB_RPTR` advances (host-sim CP consume)
- [ ] Validate same flow on physical AMD hardware

## Displayable MVP
- [x] Produce GPU-path visual output artifact (`build/phase1_display.ppm`) from host-sim pipeline
- [x] Add one-command display runner (`scripts/run-phase1-display.ps1`)
- [ ] Replace host-sim rendering with real framebuffer path (UEFI GOP/KMS)

## v1.3 Growth-Safe Modularization
- [x] Add backend selector facade (`sim`/`real`) decoupled from pipeline orchestration
- [x] Add real backend stubs (`pci_real.c`, `mmio_real.c`) without breaking sim path
- [x] Keep entrypoint stable while swapping backend implementations under shared interfaces

## Implemented Artifacts
- [x] `src/kernel/phase1_amd_bootstrap.c`
- [x] `src/kernel/pipeline_phase1.c`
- [x] `src/kernel/pci_sim.c`
- [x] `src/kernel/mmio_sim.c`
- [x] `src/kernel/ring_buffer.c`
- [x] `src/kernel/framebuffer_ppm.c`
- [x] `include/amni_core/*.h` shared interfaces
- [x] `Makefile` target: `phase1_host`
- [x] `scripts/test-phase1-amd.sh` runs executable test
