---
task: v0.8.0 Fill the Gaps
date: 2026-04-17
question: Which subsystems genuinely don't exist yet, and how thin should the stubs be?
---

# Guardian Council — Fill the Gaps v0.8.0

## Architect
Every subsystem gets (a) a header with the final API, (b) a .c with host-side working behavior, (c) test coverage. No placeholder `TODO` comments — either it works host-side or it doesn't ship.

## Sentinel
klog must never crash the caller. RNG must never return all zeros. Clock must never return monotonic-going-backwards. Input queue must reject writes when full rather than corrupt.

## Scholar
UDP: RFC 768, 8-byte header, 16-bit checksum (pseudo-header over IP). ICMP: RFC 792, echo request type 8, echo reply type 0, one's-complement checksum. RNG: Keccak as the CSPRNG core (already in tree via keccak.c).

## Engineer
Clock: one header, multiple backends (EFI gRT->GetTime, rdtsc, host gettimeofday) — selected at runtime. Shell: single-string parser, command table is static const — no malloc. Power: ACPI write-port abstraction on top of existing acpi.c.

## Pathfinder
Ship all 8 stubs in one v0.8.0. Separate commits per module so the user can bisect. TLS AEAD and PM4 doorbell are more valuable once these foundations exist — fill first, sharpen later.

## Vote
**Unanimous: ship all 8 stubs** with scholar-accurate wire formats (UDP/ICMP) and engineer's multi-backend clock. Sentinel's crash-safety rules are non-negotiable.
