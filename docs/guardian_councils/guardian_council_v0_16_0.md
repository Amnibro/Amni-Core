# Guardian Council — v0.16.0 "Serve"

**Date:** 2026-04-19
**Theme:** OS as a network citizen. SSH, mDNS, DHCPv6, WireGuard, printing (IPP), AVRCP, signed OS updater.

## Verdict: 5-0 BUILD

### Architect
Every module slots in without new cross-cutting infra. SSH sits next to tls.c / https_client.c. mDNS reuses udp.c. DHCPv6 complements v0.14.0's dhcp.c for v4. WireGuard lives alongside netstack — it's a peer protocol, not a stack rewrite. Printing is a spooler (like service.c's supervisor pattern). AVRCP wraps bluetooth.c the same way a2dp.c does. Updater is a manifest+verify primitive, not a downloader.

### Sentinel
Hard constraints per module:
- **SSH**: refuse unknown host key types; max 16 sessions; password attempts rate-limited; never log keys.
- **mDNS**: reject queries for non-.local names (prevent recursion abuse); cap answer size; TTL floor.
- **DHCPv6**: validate transaction ID on reply; cap lease duration; reject zero-length DUID.
- **WireGuard**: reject handshakes with replayed counter; peer allowed-IPs enforced on both ingress + egress; reject unknown peer.
- **Printing**: per-job byte cap; reject jobs when queue full; strip device-control codes from banner page.
- **AVRCP**: require paired device (mirror A2DP pattern); volume clamped 0-100.
- **Updater**: manifest signature required; version must strictly increase; rollback slot preserved until next boot.

### Scholar
- SSH: RFC 4253 transport, 4252 auth. Algorithm negotiation Strings, so just track accepted set.
- mDNS: RFC 6762 + 6763. .local = special-use domain, A/AAAA/PTR/SRV/TXT records.
- DHCPv6: RFC 8415. SOLICIT/ADVERTISE/REQUEST/REPLY, DUID-LLT / DUID-EN / DUID-LL.
- WireGuard: Noise_IKpsk2 framework, ChaCha20-Poly1305, Curve25519. For v0.16.0 we model state machine + counters — crypto is hooked to existing crypto.c primitives.
- IPP 2.1 (RFC 8010/8011): operations Print-Job, Get-Jobs, Cancel-Job, job states pending/processing/completed/cancelled/aborted.
- AVRCP 1.6.2: CT/TG roles, passthrough commands PLAY/PAUSE/STOP/NEXT/PREV.
- OS update: ed25519 signature envelope, version monotonicity, A/B slot layout.

### Engineer
File layout:
- `src/kernel/ssh.c` + `include/amni_core/ssh.h`
- `src/kernel/mdns.c` + `include/amni_core/mdns.h`
- `src/kernel/dhcpv6.c` + `include/amni_core/dhcpv6.h`
- `src/kernel/wireguard.c` + `include/amni_core/wireguard.h`
- `src/kernel/printing.c` + `include/amni_core/printing.h`
- `src/kernel/avrcp.c` + `include/amni_core/avrcp.h`
- `src/kernel/updater.c` + `include/amni_core/updater.h`

Caps (Pathfinder): 16 SSH sessions, 32 mDNS records, 4 DHCPv6 leases, 8 WireGuard peers, 16 print jobs, 4 AVRCP controllers, 2 updater slots (A/B).

### Pathfinder
Minimal, independent, no behavior change to existing modules. Target: +60-70 passing assertions, still 0 failures.

## Decision
All five converge: **BUILD**.
