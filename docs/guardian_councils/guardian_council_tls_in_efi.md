# Guardian Council — TLS compiled into the OS + in-VM self-test (v2.40.0)

**Task:** Compile the TLS 1.3 stack (tls.c + x25519.c + chacha20poly1305.c, crypto.c
already in) into `BOOTX64.EFI`, and prove it actually RUNS in the booted OS with a
`tlstest` shell command that executes the full handshake self-roundtrip in-VM. The
de-risking step before live network I/O.

- **Architect:** Move the self-roundtrip into one shared `amni_tls_selftest()` in a new
  `src/networking/tls_selftest.c` (no stdio — returns a bitmask), called by BOTH the in-VM
  `tlstest` command and a host test. That retires the now-redundant `test_tls_handshake_flow.c`
  (one server-stub, not two — DRY). Static buffers keep the firmware stack light.
- **Sentinel:** The freestanding build (-ffreestanding, -nodefaultlib, no libc) is a different
  world than the host test: memcpy/memset/memcmp come from string_efi.c, the 36 KB static
  reassembly buffers land in BSS, -O2 + Windows ABI. Running the EXACT handshake under that
  toolchain in QEMU is the real proof the crypto wasn't relying on host libc quirks. Boot
  smoke must stay green (no stack/BSS regression).
- **Scholar:** Nothing new cryptographically — this is the same RFC-verified path, now hosted
  in the OS image. The value is environmental: same code, real UEFI runtime.
- **Engineer:** Add networking/tls, networking/tls_selftest, kernel/chacha20poly1305,
  kernel/x25519 to build_efi.sh OBJS; include tls.h in efi_main.c; add the `tlstest` command
  printing each of the 5 checks + the result word (0x1F = all pass). Verify live in QEMU with
  a screenshot (qshot) — this one IS visual.
- **Pathfinder:** This proves the TLS stack executes correctly inside Amni-Core. Next: the
  live https path in coop_fetch_tick (pump the cooperative TCP socket through send/recv
  callbacks), then a real `fetch https://...`. Cert validation still deferred (honest note).

**Verdict (5/5):** Compile TLS into BOOTX64.EFI; add shared amni_tls_selftest() + `tlstest`
command; retire the duplicate flow test; verify in-VM with a screenshot. Ship v2.40.0.
Honest that this is the in-OS self-roundtrip, not yet a live network fetch.
