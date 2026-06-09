# Phase 1: Minimal Hardware Requirements

## Minimum GPU Specifications
- Architecture: AMD RDNA2 (gfx1030) or newer; RDNA3 (gfx1100) preferred for mesh shaders
- Compute Units: 16 CUs minimum (entry workloads); 36+ CUs recommended (full OS + compositor)
- VRAM: 4GB GDDR6 minimum for kernel + FS cache + framebuffer; 8GB recommended
- VRAM Bandwidth: 128 GB/s minimum to sustain parallel OS + render workloads
- Feature req: PCIe 4.0 x16 (BAR1 resizable to ≥256MB for direct CPU-mapped VRAM writes)
- Feature req: Hardware PM4 Command Processor (all RDNA2/GCN3+ have this)
- Feature req: Compute partition support (RDNA3 MES preferred; RDNA2 MES optional)

## Minimum CPU Specifications
- Architecture: x86-64 (only used for PCIe init, UEFI hand-off, and interrupt routing)
- Cores: 2 physical cores minimum (1 for PCIe/MMIO setup, 1 idle/fallback `CPU_HANDOFF` path)
- Clock: ≥1 GHz (pure setup role; not performance-critical after GPU takes over)
- Instruction set: SSE2 required (UEFI firmware dependencies); AVX2 optional
- PCIe Root Complex: Must expose GPU BAR0/BAR2 in physical memory map
- UEFI/BIOS: ReBAR support strongly recommended; legacy BIOS acceptable with 32-bit BAR0

## RAM Requirements
- Minimum: 8GB DDR4/DDR5 system RAM
  - 4GB: OS kernel + UEFI boot environment
  - 2GB: CPU-GPU DMA transfer staging buffer (GART-mapped system RAM)
  - 2GB: Compatibility layer syscall translation buffers + process table shadow
- Recommended: 16GB (leaves headroom for compatibility layer ABI translation caches)
- NUMA: Single-node preferred to avoid cross-node PCIe latency on CPU_HANDOFF path

## Storage Requirements
- Boot device: NVMe SSD with UEFI GPT partition; minimum 8GB for OS image
- NVMe preferred for GPU-direct storage (Phase 4): PCIe 3.0 x4 or better
- HDD fallback supported at reduced I/O throughput (no GPU-direct path on spinning disk)

## Power and Cooling
- PSU: Minimum 550W for entry-class RDNA2 (16–20 CU); 750W for full 36+ CU GPU
- GPU power connector: 2x 8-pin or 1x 16-pin (PCIe 5.0) depending on GPU model
- Cooling: Dual-fan GPU cooler minimum; triple-fan or AIO recommended for sustained 84°C governor threshold
- Thermal policy: Governor transitions to `CPU_HANDOFF` at 84°C (see `gpu_governor.c`)

## Development / Test Environment
- Host simulation: Any x86-64 PC with clang ≥14, libstdc++; no GPU required for sim backend
- Bare-metal test: RDNA2 GPU in dedicated PCIe slot; UEFI boot from USB
- VM test: QEMU 7.0+ with `iommu=on` and GPU passthrough (requires IOMMU in BIOS/UEFI)
