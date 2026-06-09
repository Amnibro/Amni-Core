# Phase 1: Windows Feature Set & API Analysis

## Windows 10/11 Kernel Architecture
- NT Kernel: executive services layer, HAL beneath, kernel mode above HAL
- Executive: Object Manager, Process/Thread Manager, Memory Manager, I/O Subsystem, Security Reference Monitor, Cache Manager, Configuration Manager
- HAL (Hardware Abstraction Layer): isolates kernel from hardware specifics; Amni-Core equivalent is `compat_layer` + backend facade
- Kernel mode / User mode separation enforced via ring 0/3 on x86; Amni-Core equivalent: broker + capability ticket boundary

## Essential Windows API Surface → Amni-Core Equivalents
| Windows API          | Category       | Amni-Core Equivalent (planned)            |
|----------------------|----------------|-------------------------------------------|
| CreateProcess        | Process Mgmt   | amni_proc_create                          |
| TerminateProcess     | Process Mgmt   | amni_proc_terminate                       |
| CreateThread         | Threading      | GPU wavefront dispatch (Phase 2+)         |
| VirtualAlloc/Free    | Memory         | amni_vram_alloc / amni_vram_free          |
| WaitForSingleObject  | Sync           | amni_sem_wait / amni_mutex_lock           |
| CreateEvent          | Sync           | amni_semaphore_t (counting)               |
| ReadFile/WriteFile   | File I/O       | gpufs_read / gpufs_write (stub Phase 4)   |
| socket/connect/send  | Networking     | netstack_socket / netstack_send (Phase 5) |
| RegOpenKey           | Config         | config manager (Phase 7)                  |
| CryptEncrypt         | Security       | amni_ticket_issue / security_ticket.c     |
| CreateWindow/ShowWindow | UI          | compositor / framebuffer (Phase 6)        |

## Windows Subsystem → Amni-Core Component Map
| Windows Subsystem    | Role                          | Amni-Core Module                     |
|----------------------|-------------------------------|--------------------------------------|
| NT Executive         | Core OS services              | pipeline_phase1 + process + scheduler|
| Win32 Subsystem      | GUI + legacy API              | framebuffer_ppm (MVP) → Phase 6 UI  |
| HAL                  | Hardware abstraction          | backend.c + compat_layer             |
| NTFS Driver          | File system                   | gpufs (Phase 4)                      |
| NDIS/TCP-IP Driver   | Network stack                 | netstack (Phase 5)                   |
| WDM/WDF              | Driver framework              | driver_registry (Phase 3)            |
| LSA / Security       | Auth + access control         | security_ticket + core_broker        |

## Performance Benchmark Targets vs. Windows 11

### Boot Time
- Windows 11 cold boot: ~8–18s (SSD), ~25–45s (HDD)
- Amni-Core target: <10s cold boot (Phase 11 goal)
- Simulation baseline: Phase 1 pipeline init ~0.01ms (host sim)

### Process Creation Latency
- Windows: ~1–5ms (CreateProcess NTDLL roundtrip)
- Amni-Core target: <0.5ms (GPU process table, no ring-3 transition overhead)

### Memory Allocation Throughput
- Windows VirtualAlloc baseline: ~100–300ns per call (small, non-committed)
- Amni-Core target: <50ns for VRAM slab alloc (pool path, no OS call, on-die)

### Context Switch Overhead
- Windows thread context switch: ~1–3µs (kernel-mode, TLB flush)
- Amni-Core target: <200ns (cooperative wavefront yield, no TLB flush on GPU)

### GPU Task Dispatch Latency
- Windows (WDDM): 10–50µs GPU command submission latency
- Amni-Core target: <5µs ring buffer append + doorbell write (direct MMIO)

## LLVM amdgcn Compilation Performance Targets
- Kernel compile: <500ms for hot-path kernel objects
- Code object load into VRAM: <1ms for 64KB kernel
- ELF parse + wavefront dispatch: <2ms end-to-end
