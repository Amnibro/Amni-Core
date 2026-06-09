# Checklist — PM4 PACKET3 Conformance v2.1.3 (GPU-native pillar, step 1)

Task: Make the AMD PM4 command-ring generation spec-correct (PACKET3 count = body-1).

- [x] Audit `pm4.c` vs AMD PACKET3 convention; confirm off-by-one in clear/dispatch/nop
- [x] Audit `sdma.c` — linear-copy 7-dword layout + `bytes-1` already correct; leave as-is
- [x] Convene guardian council (`guardian_council_pm4_conformance_v2.1.3.md`)
- [x] Backup `pm4.c` → `backups/pm4.c.v2.1.2.bak`
- [x] Add `AMNI_PM4_DISPATCH_INITIATOR` to `pm4.h`
- [x] Fix `write_clear` (count=0), `write_dispatch` (emit 4-dword body incl initiator), `write_nop` (count=N-2, require N>=2)
- [x] Host conformance test `tests/test_pm4_conformance.c`: walk ring, verify count+1 body + total==wptr — **PASS, 0 failures**
- [x] Confirm existing `test_kernel.c::test_pm4_ring` assertions still hold (wptr + type/opcode unaffected)
- [x] `pm4.o` compiles under EFI flags
- [x] Update changelog → v2.1.3, architecture-map
- [ ] **Honesty:** `pm4.c` not yet in the bootable `efi:` image; this is correctness groundwork, not live GPU rendering
- [ ] **Next GPU steps:** spec-correct DRAW_INDEX_AUTO / SET_SH_REG / EVENT_WRITE writers; real-backend submit path behind the `backend` facade (needs hardware to runtime-test)
