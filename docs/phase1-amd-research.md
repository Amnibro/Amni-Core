# Phase 1 Research: AMD Bare-Metal GPU OS

## 1. AMD GPU Architecture (RDNA/GCN)
- **Compute Units (CUs):** The fundamental processing blocks. Each CU contains SIMD units (ALUs) that execute instructions in parallel.
- **Wavefronts:** AMD's term for a group of threads executing the same instruction simultaneously (typically 32 or 64 threads per wavefront).
- **Memory Hierarchy:**
  - **VGPRs (Vector General Purpose Registers):** Private to each thread.
  - **SGPRs (Scalar General Purpose Registers):** Shared across a wavefront.
  - **LDS (Local Data Share):** Fast memory shared among threads within a Workgroup (running on the same CU).
  - **L1/L2 Cache:** Global caches.
  - **VRAM (Video RAM):** The main global memory of the GPU.

## 2. PCIe BAR Mapping (The CPU-GPU Bridge)
To communicate with the GPU without a driver, the CPU must map the GPU's Base Address Registers (BARs) into its own physical memory space.
- **BAR0/BAR1:** Typically maps the GPU's VRAM (Frame Buffer). This allows the CPU to write data directly into GPU memory.
- **BAR2/BAR3:** Typically maps the GPU's MMIO (Memory-Mapped I/O) registers. This is how we configure the GPU, set up ring buffers, and ring the "doorbell" to start execution.
- **BAR4/BAR5:** Often used for I/O ports or other specific functions.

## 3. Ring Buffers and PM4 Packets
The GPU's Command Processor (CP) reads commands from a circular queue in memory called a Ring Buffer.
- **PM4 Packets:** The specific format of commands understood by the AMD CP. They tell the GPU to change states, draw primitives, or dispatch compute kernels.
- **Initialization:**
  1. Allocate memory for the Ring Buffer (in VRAM or system RAM accessible via GART).
  2. Write the physical address of the Ring Buffer to specific MMIO registers (e.g., `CP_RB_BASE`).
  3. Set the read/write pointers (`CP_RB_RPTR`, `CP_RB_WPTR`).
- **Execution:**
  1. The CPU writes PM4 packets into the Ring Buffer.
  2. The CPU updates the `CP_RB_WPTR` (Write Pointer) register.
  3. The GPU's CP notices the updated pointer, reads the new packets, and executes them.

## 4. LLVM `amdgcn` Backend
LLVM can compile C/C++ code directly into AMD GPU machine code (Code Object).
- **Target:** `amdgcn-amd-amdhsa`
- **Output:** An ELF file containing the compiled kernel and metadata (register usage, workgroup size requirements).
- **Execution:** The CPU bootloader must parse this ELF file, load the code into VRAM, configure the GPU registers (via PM4 packets) to match the kernel's requirements, and dispatch the wavefronts.

## Next Steps for Implementation
1. Write a minimal CPU bootloader (in C or Assembly) that scans the PCI bus to find the AMD GPU.
2. Read the PCI configuration space to find the physical addresses of the BARs.
3. Map the MMIO BAR into the CPU's virtual memory space so we can read/write GPU registers.