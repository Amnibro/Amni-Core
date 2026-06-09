---
task: v0.7.0 Breadth Build
date: 2026-04-17
question: How do we scaffold M2-M6 + TCP/TLS in one pass without breaking existing tests?
---

# Guardian Council — Breadth Build v0.7.0

## Architect
Build one thin API per milestone, stubbed but callable. Every module exports exactly the signature its *future* real implementation needs, so M8-M12 replace the stub without touching callers. Priority: API stability over feature completeness.

## Sentinel
Zero-risk scaffolding rule: every new module must either (a) be unreferenced by the EFI boot path until explicitly opted in, or (b) fall back cleanly to existing CPU-side behavior when the GPU path is not ready. No new crash surface.

## Scholar
TCP FSM should follow RFC 793 state names exactly (CLOSED, LISTEN, SYN_SENT, SYN_RCVD, ESTABLISHED, FIN_WAIT_1, FIN_WAIT_2, CLOSE_WAIT, CLOSING, LAST_ACK, TIME_WAIT). TLS 1.3 record layer matches RFC 8446 — even if crypto is placeholder, the wire format must be correct. PM4/SDMA packet formats match AMD ISA docs.

## Engineer
Host-side simulation path is king. Every GPU API gets a `#ifdef __STDC_HOSTED__` or `gAmniBackend==SIM` branch that runs correctly on Linux/Windows userspace so tests and phase1 keep working. Real MMIO writes are guarded behind runtime capability check.

## Pathfinder
One monolithic v0.7.0 ships everything at stub quality — then v0.7.1..v0.8.x specialize. Breadth-first matches user's explicit directive: "First it needs to exist, then we can make it better." Don't perfect one module while others are missing.

## Vote
**Majority: Architect + Engineer + Pathfinder** — ship API-stable stubs with sim-mode fallbacks across all milestones in one pass. Sentinel's "opt-in from boot" is adopted for M4-M6 (not called until explicitly wired in M7). Scholar's RFC-accurate wire formats are adopted for TCP and TLS.

## Decisions Applied
1. PM4/SDMA rings: host-side ring buffer that records emitted packets; real MMIO deferred. Packet encoders use AMD-accurate header layouts.
2. TCP FSM: full 11-state transition table, events are RFC 793 signal names.
3. TLS 1.3: ClientHello/ServerHello builders produce correct RFC 8446 bytes; AEAD is a placeholder XOR until qcrypto hook is wired.
4. GPU clear/blit/scanout: callable APIs that route through backend selector; sim path fills local buffer, real path records packet (not yet dispatched).
5. efi_main M2 wiring: call `amni_gpu_auto_register_all` behind a feature flag `AMNI_FEATURE_GPU_AUTO`; off by default until M2 hardware validation.
