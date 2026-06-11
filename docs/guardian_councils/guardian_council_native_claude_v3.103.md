# Guardian Council — v3.103.0: REAL wall-clock (CMOS RTC) — TLS cert validation now sees the right date

Question: pursuing verified TLS (rejectUnauthorized:true, the real api.anthropic.com security model) via NODE_EXTRA_CA_CERTS through the v3.102 envp passthrough surfaced a hard blocker: node returned CERT_NOT_YET_VALID. Root cause: the OS clock returns seconds-since-boot (rdtsc/1e9 ≈ 10), so "now" looks like ~1970, BEFORE every cert's notBefore. Fix the clock.

## Architect
The Linux time syscalls (228 clock_gettime, 96 gettimeofday, 201 time) all computed time from `__builtin_ia32_rdtsc()/1e9` — a monotonic count since boot, NOT wall-clock. That is fine for CLOCK_MONOTONIC (node's event-loop timers) but WRONG for CLOCK_REALTIME (Date, TLS cert validity). VERDICT: read the real epoch from the CMOS RTC (ports 0x70/0x71, BCD/binary per status-B, Y/M/D H:M:S → Unix seconds) ONCE, anchor it, and advance with the TSC. Branch case 228 on the clockid: a0==0 (REALTIME) → RTC-anchored; else → rdtsc (MONOTONIC preserved). 96/201 are REALTIME → RTC.

## Sentinel
This touches time for ALL linux programs — must not break node's timers. node's setTimeout/event loop uses CLOCK_MONOTONIC (a0=1), which we KEEP on rdtsc, so timers are unaffected (verified: thello.js amni-timer:17 still fires in qreg). REALTIME going from ~1970 to real 2026 is strictly more correct. The CMOS read is bounded (UIP wait capped, sane-range check, fallback epoch if the RTC is garbage). Re-verify boot + node + the TLS handshake (forkexec7 still 200) + qreg.

## Scholar
CMOS RTC: wait for UIP (status A bit 7) clear; read sec/min/hour/day/month/year; if status B bit 2 clear, the values are BCD → convert; year is 2-digit → +2000; accumulate days from 1970 (leap-aware) + month-table (+1 for leap past Feb) + day-1; ×86400 + h·3600 + m·60 + s. Anchor: capture (epoch, tsc) on first call; realtime_ns = epoch·1e9 + (tsc_now − tsc0). Frequency drift over seconds is irrelevant for a 30-day cert window — the anchored epoch is what matters.

## Engineer
Surface: linuxabi.c adds lx_cmos (two port-I/O asm stmts, `outb %al,$0x70` / `inb $0x71,%al` via "a" constraints), lx_rtc_epoch, lx_realtime_ns + the 3 case edits. Plus the verified-TLS exploration: fetch_node.sh generates thello2-adjacent thello4.js (Date year) + thello_tls2.js (rejectUnauthorized:true) + stages untrusted.crt; forkexec9.c (envp NODE_EXTRA_CA_CERTS) + qforkexec9.ps1; qthello4.ps1 (direct clock probe).

## Scholar-2 (cert note)
After the clock fix, node's TLS error progressed CERT_NOT_YET_VALID → DEPTH_ZERO_SELF_SIGNED_CERT — i.e. node now sees the right date AND validates the chain, correctly rejecting a non-CA self-signed test cert. So node's cert-validation machinery WORKS; a clean rejectUnauthorized:true 200 just needs a proper CA cert (CA:TRUE) + a server cert signed by it — a test-PKI follow-up, not an Amni-Core gap. envp delivered NODE_EXTRA_CA_CERTS correctly (node printed ca=/untrusted.crt).

## Decision
UNANIMOUS: ship the RTC wall-clock as the headline (real, host-verified, unblocks TLS date validation — directly toward api.anthropic.com), preserving MONOTONIC for node timers. VERIFIED: node `new Date().getUTCFullYear()` → 2026 (was 1970); TLS handshake still 200; boot + node + timers green. Document node's cert-validation-works + the proper-CA follow-up. Shipped v3.103.0.
