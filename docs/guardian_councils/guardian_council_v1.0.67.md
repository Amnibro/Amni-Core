# Guardian Council — v1.0.67 Confidential Computing / TEE Libs

**Tier:** 7 confidential-computing / TEE library shim modules.
**Pre-check:** Two prefix collisions — `grmg` owned by gremlin, `scng` owned by scons. Pivot gramine `grmg → gmng`, scone `scng → scog`. Filenames clean. Other 5 prefixes (sgxg/sevg/tdxg/ocmg/asyg) clear.

## Approaches

- **Architect:** Standard 3 cap + 2 EQ-pin + 2 bitmap split preserves +33 assert math. Pivots are local to gramine and scone; rest of the tier is straight-through.
- **Sentinel:** Typed `rejected_*` per axis: enclave_count, vm_id, td (Trust Domain), lib_count, manifest, scope, enclave_size. No generic counters.
- **Scholar:** TEE-domain natural mappings — sgx=enclave count cap, sev=AMD VM ID pin, tdx=Intel Trust Domain bitmap, occlum=LibOS lib count cap, gramine=manifest pin, scone=scope/perm bitmap, asylo=enclave size cap.
- **Engineer:** Same proven ternary `(gate) ? (++ok, 1u) : (++rej, 0u)` discipline. Zero heap, fixed structs.
- **Pathfinder:** After this, **v1.0.68 Hardware Wallet / Secure Element Libs** (ledger_gw, trezor_gw, yubikey_gw, secp256k1_gw, hsm_gw, tpm_gw, se05x_gw).

**Decision:** Unanimous on Architect + Sentinel. Ship.
