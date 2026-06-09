# Guardian Council — v0.14.0 "Resilient"

Theme: kernel + system-layer resilience. What does the OS do when memory runs out, a daemon dies, the laptop lid closes, the disk shows up with an unfamiliar partition table, the clock is wrong, or a rogue packet arrives?

## Architect
v0.13.0 wired us into the world; v0.14.0 makes us survive the world. Seven modules, all below the desktop surface, all answering a failure mode. Kernel: swap, oom, service supervisor, suspend/resume. Storage: partition tables. Network: ntp, firewall. Each is small and independent; no cross-module coupling beyond the existing clock/block/netstack. BUILD.

## Sentinel
Red flags to harden:
- **Swap:** must not page out kernel-locked pages (mark pages as pinnable); swap slots must be zeroed on free or an attacker reads neighbor memory.
- **OOM:** never kill PID 1, kernel threads, or pinned services; score must include an `oom_score_adj` bias so users can protect critical procs.
- **Service supervisor:** exponential backoff MUST cap (e.g., 60s max), else a crash-loop burns cycles forever. Max restart-in-window (10 in 60s) → mark service as failed-hard and stop.
- **Suspend:** must quiesce DMA before transition, else a running controller corrupts RAM during S3. We'll gate with a "quiesce callback" registry.
- **Partition table:** validate GPT CRC32 of header AND of partition array; reject any partition entry that overlaps another or extends past the disk. Hybrid MBR: the protective MBR entry must cover the whole disk or we reject.
- **NTP:** clamp offset applied per tick (Sentinel: reject a >1000s jump, treat as attack/misconfig). Require server stratum ≤ 15. Reject packets with leap=3 (unsynchronized).
- **Firewall:** default policy is **DENY**. Rules are ordered, first-match-wins. REJECT emits an RST (TCP) or ICMP-unreach (UDP); DROP is silent.

## Scholar
Relevant specs/citations:
- **Swap:** no single standard; Linux uses 4KB pages + swap slots in a swapfile/swap partition. We'll do bounded in-memory swap store (no real disk I/O, matches existing scaffolding style).
- **OOM:** Linux-style score = rss / (1 + nice_adj) with `oom_score_adj` bias in [-1000, 1000].
- **Service:** systemd's Type=simple with Restart=on-failure and StartLimitBurst/StartLimitIntervalSec semantics.
- **Suspend:** ACPI 6.5 §7.4 — S0 working, S1 CPU halt, S3 suspend-to-RAM, S4 suspend-to-disk, S5 off. We'll model S0/S1/S3/S4.
- **Partition table:** UEFI spec §5 (GPT), "INT 13H Extensions" legacy (MBR). Signature `EFI PART` at LBA 1; MBR signature 0x55AA at offset 510.
- **NTP:** RFC 5905 SNTPv4, 48-byte packet, T1/T2/T3/T4 timestamp algebra for offset = ((T2-T1)+(T3-T4))/2.
- **Firewall:** netfilter-style 5-tuple match. We'll use iptables-like verdict model (ACCEPT/DROP/REJECT), not nftables' more general expression grammar.

## Engineer
Scope check against existing tree:
- `swap` is new — no collision. Needs `amni_swap_ctx_t` + `amni_swap_slot_t`.
- `oom` — check `process.h` for existing kill primitive. Will call `amni_process_terminate` if it exists, else record the kill in a counter (scaffolding style).
- `service` — `init.h` has a service concept already; need to namespace mine `amni_svc_*` to avoid collision, OR extend `init.c`. Council vote: new `service.c` module, namespace `amni_service_*`, independent of init.
- `suspend` — `power.h` exists with ACPI manager. Mine should be `amni_suspend_*` and keep out of the power_profile / power namespace. Independent ctx.
- `parttab` — new, no collision.
- `ntp` — new, but depends on `amni_udp_*` + `amni_clock_*`. Will be a pure packet builder/parser (doesn't do real I/O), offset compute, and `amni_clock_apply_offset` call.
- `firewall` — new, no collision. Will take a 5-tuple + direction and return verdict; actual hook-in to `netstack.c` packet path can wait a version.

No bloat. Each header ≤60 lines, each .c ≤120 lines, test ~10 assertions per module.

## Pathfinder
Hard caps to prevent scope creep:
- Swap: 64 slots, 4KB each (1 byte per slot is fine — we're not actually paging, we're simulating the bookkeeping).
- OOM: scan up to 256 procs; `oom_score_adj` in [-1000, 1000].
- Service: 32 service slots, 10 deps per service max.
- Suspend: 4 states (S0/S1/S3/S4), 8 wake sources, 16 quiesce callback slots.
- Parttab: GPT supports up to 128 partitions (per spec); we accept up to 32. MBR is fixed at 4.
- NTP: single active server + 4-server pool; no broadcast mode; no MD5 auth.
- Firewall: 64 rules, 5-tuple exact-match + wildcard (0=any) per field; no connection tracking (stateless only this pass).

## Verdict
**5-0 BUILD.** Order: swap → oom → service → suspend → parttab → ntp → firewall → ceremony.
