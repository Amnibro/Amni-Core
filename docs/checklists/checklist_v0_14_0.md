# v0.14.0 "Resilient" — Checklist

Theme: kernel & system-layer resilience. No new UI surface. Every module answers "what happens when something goes wrong?"

## Modules
- [ ] **Swap manager** (`swap.h` + `swap.c`) — page-out store, pressure levels (LOW/MED/HIGH), swap-in/out counters, bounded swap slots.
- [ ] **OOM killer** (`oom.h` + `oom.c`) — score process by rss+age+nice, kill highest; protect PID 1 + kernel threads; kills counter.
- [ ] **Service supervisor** (`service.h` + `service.c`) — register services with restart policy (never/on-failure/always), exponential backoff, dependency graph, `amni_service_tick` advances state.
- [ ] **Suspend/resume** (`suspend.h` + `suspend.c`) — S0/S1/S3/S4 states, transition machine, wake sources (RTC, keyboard, lid, network), `amni_suspend_enter(state)` / `amni_suspend_wake(source)`.
- [ ] **Partition table** (`parttab.h` + `parttab.c`) — GPT primary+backup header validation (signature `EFI PART`), MBR 55AA signature + 4-entry legacy parse, hybrid GPT-with-protective-MBR.
- [ ] **NTP client** (`ntp.h` + `ntp.c`) — SNTPv4 48-byte packet build/parse, offset+delay compute, sanity-cap offset (reject > 1000s jump per Sentinel), server pool, drift tracking.
- [ ] **Firewall** (`firewall.h` + `firewall.c`) — 64 rule slots, 5-tuple match (src_ip, dst_ip, src_port, dst_port, proto), ACCEPT/DROP/REJECT verdicts, default-deny policy, per-rule hit counter.

## Ceremony
- [ ] Backup Makefile / arch-map / changelog / test_kernel.c as `.v0.13.0.bak`
- [ ] Makefile CORE_SRCS: +7 sources
- [ ] test_kernel.c: 7 new test functions (~65 assertions)
- [ ] arch-map §3.7: 7 new entries
- [ ] changelog.md: v0.14.0 entry with philosophy + per-module breakdown + run results
- [ ] Compile via Scoop LLVM, target 1346 + ~65 = ~1411 passed, 0 failed

## Order of construction
swap → oom → service → suspend → parttab → ntp → firewall → ceremony
