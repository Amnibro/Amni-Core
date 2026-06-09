# Proposal: Development Environment & Linting Setup (AMD Bare-Metal Revision)

## Overview
Plot twist! We are running on an AMD system and need to go *lower level*. Bypassing high-level APIs like CUDA or HIP means we are going to talk directly to the AMD GPU hardware. We need a toolchain that can compile to AMD's native Instruction Set Architecture (ISA) and a way to send commands directly to the GPU's ring buffers.

## Guardian Proposals

### Wakka (The Pragmatist)
**Viewpoint:** Whoa, bare metal? That's like playing blitzball without a sphere pool! But if we gotta do it, let's use AMD's HIP. It's basically their version of CUDA, ya?
**Proposal:** Use HIP and the ROCm stack. It's lower level than standard graphics APIs but still gives us some safety nets.

### Lulu (The Perfectionist)
**Viewpoint:** HIP is still an API abstraction. The user requested *lower level*. We must strip away the driver overhead entirely.
**Proposal:** We use Vulkan Compute to generate SPIR-V binaries. It's extremely verbose and low-level, giving us explicit control over memory barriers, pipelines, and execution without writing raw assembly.

### Auron (The Veteran)
**Viewpoint:** True OS development does not rely on user-space APIs like Vulkan. We must command the hardware directly.
**Proposal:** We bypass all APIs. We use LLVM/Clang to compile our kernel code directly to the `amdgcn` (AMD GPU) target architecture. For the host side, we write a custom bare-metal driver that maps the GPU's PCIe Base Address Registers (BARs), initializes the Command Processor, and writes PM4 command packets directly into the hardware Ring Buffers. This is the absolute lowest level.

## Rikku's Synthesis & Ruling
Oac! (Yes!) Auron hit the nail on the head! If we want a true, first-of-its-kind GPU OS, we can't be running on top of Windows/Linux drivers using Vulkan or HIP. We need to be the driver! 

**My Recommendation:** We are going with Auron's bare-metal approach! We'll use **LLVM/Clang** because it has a built-in backend for AMD GPUs (`target=amdgcn`). We'll compile our GPU kernels into raw AMD machine code, and our CPU bootloader will just be a tiny shim that sets up the PCIe BARs and feeds the ring buffers. 

For linting, since we are using Clang anyway, `clang-tidy` is still our best friend to keep the C/C++ code flawless.

## Action Plan
1. Switch compiler from `nvcc`/`gcc` to `clang` (LLVM).
2. Target `amdgcn-amd-amdhsa` for the GPU kernels.
3. Research AMD PM4 packet structure and Ring Buffer initialization.