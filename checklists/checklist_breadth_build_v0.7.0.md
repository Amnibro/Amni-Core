---
task: v0.7.0 Breadth Build (M2-M6 + TCP + TLS)
started: 2026-04-17
philosophy: "First it needs to exist, then we can make it better"
---

# v0.7.0 Breadth Checklist

## M2 — Wire gpu_auto into boot + real PCI
- [x] `src/kernel/pci_real.c`: add UEFI PCI Root Bridge protocol stub path (EFI-only via `__STDC_HOSTED__` guard)
- [x] `src/kernel/efi_main.c`: call `amni_gpu_auto_register_all` after `connect_all`; store count in global
- [x] Debug overlay: add GPU count line

## M3 — PM4 + SDMA rings
- [x] `include/amni_core/pm4.h`: `pm4_ring_t`, `pm4_write_clear`, `pm4_write_nop`
- [x] `src/kernel/pm4.c`: ring init, packet-3 header builder, host-side emulation
- [x] `include/amni_core/sdma.h`: `sdma_ring_t`, `sdma_copy_linear`
- [x] `src/kernel/sdma.c`: ring init, packet builder, host-side emulation
- [x] Tests: packet encoding round-trips

## M4 — GPU clear
- [x] `include/amni_core/render3d.h` already exists; add `amni_gpu_clear(uint32_t rgba)` to `compute.h` or new `gpu_draw.h`
- [x] `src/kernel/gpu_draw.c`: dispatches to PM4 ring (real) or framebuffer fill (sim)
- [x] Tests: sim fill produces expected color

## M5 — SDMA blit
- [x] `amni_gpu_blit(src,dst,bytes)` in `gpu_draw.c`
- [x] Tests: blit copies memory correctly

## M6 — GPU scanout
- [x] `include/amni_core/scanout.h`: `amni_scanout_init`, `amni_scanout_present`
- [x] `src/kernel/scanout.c`: records mode, presents via existing gfx path for now
- [x] Tests: scanout_init rejects invalid dims

## TCP FSM
- [x] `include/amni_core/tcp.h`: add `tcp_state_t` enum (11 states), `tcb_t` struct
- [x] `src/networking/tcp.c`: add `tcp_fsm_step(tcb, event)` with transition table
- [x] Tests: full 3-way handshake drives CLOSED→ESTABLISHED; close drives →TIME_WAIT

## TLS 1.3
- [x] `include/amni_core/tls.h`: `tls_ctx_t`, `tls_client_hello`, `tls_wrap`, `tls_unwrap`
- [x] `src/networking/tls.c`: record layer skeleton, HKDF placeholder, ClientHello builder
- [x] `src/networking/http.c`: `https_get` calls tls_wrap
- [x] Tests: ClientHello bytes include correct version + cipher suites

## Ceremony
- [x] Guardian council `docs/guardian_councils/guardian_council_breadth_build.md`
- [x] Backups of modified files in `backups/*.v0.6.0.bak`
- [x] Makefile updated with new sources
- [x] architecture-map.md updated with new modules + roadmap status
- [x] changelog.md v0.7.0 entry
- [x] `make test` passes
