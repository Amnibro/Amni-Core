# Phase 1: GPU Memory Management Design

## VRAM Allocation Strategy

### Region Layout (4GB VRAM reference map)
| Region          | Base Offset   | Size      | Purpose                               |
|-----------------|---------------|-----------|---------------------------------------|
| Kernel Code     | 0x00000000    | 32 MB     | GPU kernel .text + rodata             |
| Ring Buffers    | 0x02000000    | 8 MB      | CP command rings (1024 dwds each)     |
| Framebuffer     | 0x03000000    | 16 MB     | Display surface (640×360 to 4K)       |
| Process Heap    | 0x04000000    | 512 MB    | Per-process VRAM slab pools           |
| FS Cache        | 0x24000000    | 512 MB    | GPU filesystem read cache             |
| Network Buffers | 0x44000000    | 64 MB     | GPU net stack TX/RX ring buffers      |
| Shader/Code     | 0x48000000    | 128 MB    | Loaded GPU code objects (ELF)         |
| Scratch         | 0x50000000    | 128 MB    | Temporary wavefront scratch space     |
| Reserved        | 0x58000000    | ~1.7 GB   | Future expansion                      |

### Slab Allocator Design (implemented in gpu_mem.c)
- Pool-of-blocks model: each alloc appends a block descriptor, aligned to caller-specified boundary
- O(n) free by offset scan; suitable for Phase 2 with ≤256 concurrent allocations
- Upgrade path: buddy-system allocator for Phase 3+ when fragmentation becomes an issue
- No-op GC: freed blocks leave holes; compaction pass planned for Phase 2 maintenance cycle

### CPU-GPU Data Transfer (PCIe DMA)
- Write path (CPU → GPU): CPU writes to BAR1 (VRAM aperture) via mapped 256MB window; bandwidth ~25 GB/s on PCIe 4.0 x16
- Read path (GPU → CPU): GPU writes results to GART-mapped system RAM; CPU polls or interrupt-on-complete
- Optimization target: keep hot OS data on-die; only spill to system RAM on `CPU_HANDOFF` transition
- Zero-copy target: DMA descriptors pass GPU VA directly to NVMe/network for GPU-direct paths

### Virtual Memory on GPU (planned Phase 2+)
- AMD hardware IOMMU (IOMMU + GPU GPUVM): each process gets a GPUVM address space (per-page-table)
- Page size: 4KB base; 2MB/1GB huge pages for kernel code and FS cache regions
- TLB shootdown: GPU hardware handles within-wavefront; cross-CU shootdown via PM4 `WRITE_DATA` + `EVENT_WRITE` sequence
- Swap: no GPU swap (no spinning disk access from GPU); process killed on OOM, state serialized to NVMe via CPU_HANDOFF

### Memory Defragmentation (planned Phase 3)
- Trigger: free ratio <20% of pool with >10 fragmented holes
- Method: sort live blocks by address, copy to compacted positions, update all process GPUVM PTEs
- Requires: process suspension during compaction (cooperative yield via scheduler)

### GPU Local Data Share (LDS) Strategy
- LDS is per-CU, 64KB shared among all threads in a workgroup
- Kernel scheduler allocates LDS based on wavefront requests in ELF metadata
- OS operations that fit in LDS (ring buffer push, ticket verify, governor decide) run zero-VRAM-latency

## Kernel Synchronization Design (implemented in sync.c)
- Spinlock mutex (`amni_mutex_t`): CAS-equivalent spin; suitable for short critical sections on single-thread host, GPU LDS atomics on real hardware
- Counting semaphore (`amni_semaphore_t`): resource-bounded; used for ring buffer slot availability
- Barrier (`amni_barrier_t`): fixed-count rendezvous; used in Phase 2 multi-wavefront dispatch

## GPU-Based System Call Interface (planned Phase 2)
- Syscall table: 256-entry packed array of function pointers in GPU constant memory (SGPRs)
- Dispatch: wavefront issues `s_trap` instruction → trap handler reads syscall ID from SGPR → jumps to table entry
- User separation: unprivileged wavefronts run in COMPUTE_PGM_RSRC2 USER mode; kernel wavefronts set PRIV bit
- Ticket guard: syscalls that touch MMIO or broker resources must present a valid `amni_ticket_t` in register pair
