---
task: v0.31.0 — Guard
date: 2026-04-19
verdict: 5-0 BUILD
---

# Guardian Council — v0.31.0 "Guard"

## Proposal
Seven access/audit/time daemons: **pam**, **sudo**, **logind**, **kerneloops**, **ufw**, **timedatectl**, **chrony**.

## Architect
- Clean seven-module addition to kernel subsystem. All distinct from prior layers:
  - `pam` vs. existing auth/account — PAM is a *stack* of pluggable auth services, not a single credential check.
  - `sudo` — policy table, not a caller of capabilities.h.
  - `logind` — session/seat/lock state distinct from accountsservice's user record.
  - `kerneloops` vs. `syslog_ring` / `journald` — kernel-oops collector with subsystem+signature, distinct from general log stream.
  - `ufw` vs. any packet-filter stub — high-level policy table over iptables-equivalent semantics.
  - `timedatectl` vs. `ntp.h` — daemon-level API (set_tz, set_ntp_enabled, set_local_rtc), not an NTP client.
  - `chrony` vs. `ntp.h` — NTP *source* selection + stratum/offset tracking, peer algorithm.
- **Verdict:** BUILD.

## Sentinel
- Each module needs typed rejection:
  - pam → `rejected_unknown_service`, `rejected_stack_full`, `rejected_bad_result`.
  - sudo → `rejected_dup_rule`, `rejected_not_authed`, `rejected_empty_cmd`.
  - logind → `rejected_bad_state`, `rejected_unknown_session`, `rejected_dup`.
  - kerneloops → `rejected_empty_msg`, `rejected_full` (ring overflow counter).
  - ufw → `rejected_bad_direction`, `rejected_bad_action`, `rejected_bad_proto`, `rejected_bad_port`.
  - timedatectl → `rejected_bad_tz` (empty or too long), `rejected_ntp_busy` (can't set time while ntp_enabled).
  - chrony → `rejected_bad_stratum` (>16), `rejected_dup_source`, `rejected_full`.
- **Verdict:** BUILD.

## Scholar
- Collision check against 245 existing headers: 0 conflicts. Initial candidates pulseaudio_server/sudo_policy/pam_stack were shortened to daemon-level names. journald / resolved / networkd / polkit_authz / rtkit_sched / syslog already exist and were **not** proposed.
- **Verdict:** BUILD.

## Engineer
- Fixed-size arrays, no heap, single-file pairs. Line count targets: pam ~40, sudo ~30, logind ~35, kerneloops ~25, ufw ~30, timedatectl ~30, chrony ~30. Total ~220 LOC + headers.
- Tests: +~110 T() assertions. Compile via extract_srcs.awk → clang pipeline.
- **Verdict:** BUILD.

## Pathfinder
- Progression: v0.26.0 (2363) → v0.27.0 (2477) → v0.28.0 (2592) → v0.29.0 (2714) → v0.30.0 (2828) → v0.31.0 target ~2940 passes / 0 fails.
- **Verdict:** BUILD.

## Outcome
**5-0 BUILD.** Proceed with pam / sudo / logind / kerneloops / ufw / timedatectl / chrony.
