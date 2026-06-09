# Guardian Council — v1.0.66 Privacy Libraries

**Tier:** 7 privacy / homomorphic-encryption library shim modules.
**Pre-check:** `tnsg` taken by tianshou — pivot tenseal `tnsg → tslg`. All other 4-letter prefixes clear; no filename collisions; `sealed_secrets` uses `ssg` (distinct from `mssg`).

## Approaches

- **Architect:** Honor existing sentinel discipline. 3 cap + 2 EQ-pin + 2 bitmap split keeps assert math at +33. Pivot tenseal to `tslg` rather than dropping it — preserves Pathfinder's seven.
- **Sentinel:** Each module owns a typed `rejected_*` counter named after the rejection axis (sample_size, scheme, context, party_count, security_level, scheme_mask, ctxt_count). No generic counters.
- **Scholar:** Privacy/HE domain natural mappings — opacus=DP sample-size cap, pyfhel=BFV/CKKS scheme pin, tenseal=context allowlist, crypten=MPC party-count cap, ms_seal=security-level pin, palisade=scheme allowlist, helib=ciphertext count cap.
- **Engineer:** Reuse the proven ternary `(gate) ? (++ok, 1u) : (++rej, 0u)` pattern. Zero heap, fixed-size struct, single .c+.h. No deviation.
- **Pathfinder:** Ship — next tier candidate is **v1.0.67 Confidential Computing / TEE Libraries** (sgx_gw, sev_gw, tdx_gw, occlum_gw, gramine_gw, scone_gw, asylo_gw).

**Decision:** Unanimous on Architect's lineup with Sentinel's typed rejection counters. Ship.
