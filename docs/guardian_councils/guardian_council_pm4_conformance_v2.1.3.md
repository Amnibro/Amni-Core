# Guardian Council — PM4 PACKET3 Conformance — v2.1.3

**Convened:** 2026-06-07
**Subject:** First step on the GPU-native pillar (the website headline). Audited the AMD PM4 command-ring generation (`pm4.c`) and found a PACKET3 count off-by-one: on real silicon the command processor would misparse the ring.

## Finding
AMD PACKET3 header: `count = (body dwords) - 1` (a `DISPATCH_DIRECT` with count=3 is followed by **4** dwords). The writers passed `count = body` and emitted the wrong body length:
- `write_clear`: count=1 but only 1 body dword → declares 2, writes 1.
- `write_dispatch`: count=3 but only 3 body dwords (missing `dispatch_initiator`) → declares 4, writes 3.
- `write_nop`: count=dwords-1 but dwords-1 body → declares dwords, writes dwords-1.
Each packet overran its declared boundary; a real CP reading the ring would desync.

## Five Guardians
1. **Architect** — keep `amni_pm4_header(op, count)` as the faithful PACKET3 macro (raw n field); fix the callers. Adopted.
2. **Sentinel** — `write_clear` count=0 (1 body dword). Adopted.
3. **Scholar** — `write_dispatch`: emit the real 4-dword body (dim_x, dim_y, dim_z, dispatch_initiator), count=3, matching `PACKET3_DISPATCH_DIRECT`. Adopted.
4. **Engineer** — `write_nop`: a type-3 NOP of N dwords has count=N-2 (N-1 body), require N>=2. Adopted.
5. **Pathfinder** — host conformance test: walk the ring, verify each packet's `count+1` body length and that total parsed dwords == wptr (no misalignment). Adopted.

## Vote
- **Unanimous.** SDMA `copy_linear` audited too — its 7-dword layout + `bytes-1` bias already matches the real SDMA linear-copy packet; left unchanged.

## Resolution & Verification
Fixed the three writers + added `AMNI_PM4_DISPATCH_INITIATOR`. Host test `tests/test_pm4_conformance.c`: 3 packets (NOP count=2/body=3, CLEAR count=0/body=1, DISPATCH count=3/body=4), **0 failures, ring parses cleanly — PASS**. Existing `test_kernel.c::test_pm4_ring` assertions still hold (they check wptr + type/opcode, not the count field). `pm4.o` compiles under EFI flags.

## Honesty / scope
`pm4.c` is **not yet in the bootable `efi:` link set** — the EFI image still composites via GOP/CPU. This makes the GPU command generation *correct* (foundation for real ring/doorbell submission); wiring it into the boot path requires real GPU MMIO/PCI-BAR/doorbell bring-up, which needs actual hardware (not available in VBox/QEMU). Next GPU steps: spec-correct DRAW_INDEX_AUTO / SET_SH_REG / EVENT_WRITE writers + a real-backend submit path behind the existing `backend` facade.
