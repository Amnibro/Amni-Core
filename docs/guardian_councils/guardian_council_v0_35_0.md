# Guardian Council — v0.35.0 "Host"
**Date:** 2026-04-19
**Task:** Ship 7 new server daemons — the back-office tier: mail, directory, proxy, web, key-value, database.

## Candidate modules
1. **postfix.c/h** — SMTP mail transfer agent daemon (distinct from `mta.h` record-level)
2. **dovecot.c/h** — IMAP/POP3 mail retrieval daemon
3. **bind9.c/h** — authoritative DNS server (distinct from `dns.h` client resolver)
4. **squid.c/h** — forward/reverse HTTP proxy daemon
5. **nginx.c/h** — L7 HTTP reverse-proxy / load-balancer daemon
6. **redis.c/h** — in-memory key-value store daemon
7. **postgres.c/h** — relational database daemon (connections, queries, transactions)

## Guardians

### Architect — BUILD
All 7 slot in as daemons at the application tier. Naming is daemon-level (postfix/dovecot/bind9/squid/nginx/redis/postgres) so no overlap with existing records (`mta.h`, `dns.h`, `proxy_cfg.h`, `mdns.h`). Fixed-size arrays per the pattern. No new subsystems needed.

### Sentinel — BUILD
Every module carries typed rejection counters: dup-name, unknown, full, plus domain-specific (relay-denied for postfix, not-authed for dovecot, zone-missing for bind9, acl-denied for squid, backend-down for nginx, key-missing for redis, txn-conflict for postgres). Observability stays first-class.

### Scholar — BUILD
Linux Mint parity stack: postfix is the default MTA, dovecot the default IMAP, bind9/named the reference DNS server, squid the canonical proxy, nginx increasingly default for web, redis for session/cache, postgres for durable state. Seven daemons cover the "everything downstream of the browser" server tier.

### Engineer — BUILD
Each module ≤ ~60 LOC .c + ≤ ~30 LOC .h, consistent with v0.31-v0.34. No heap, no threading, just state + counters + typed rejections. Expected +90-100 tests.

### Pathfinder — BUILD
Projection: 3227 + ~95 ≈ **3322 passes / 0 fails**. Cadence stays on-rails.

## Vote
**5-0 BUILD.**
