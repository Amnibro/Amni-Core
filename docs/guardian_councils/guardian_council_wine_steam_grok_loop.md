# Guardian Council: Wine + Steam + Grok Code continuous loop
Date: 2026-07-08
Baseline: v3.666.0 (round 255 KUSD/SCM_RIGHTS fix)

## Architect
Approach: Stay on the wine64 cascade first — gen 6+ is new territory after KUSD. Do not branch into Steam or Grok Code until WINE64-TARGET-MMAP + a real window exist; those depend on wine process bring-up.
Vote: wine-first depth.

## Sentinel
Approach: Environment kills (rounds 251/254) are the highest risk to false conclusions. Keep discardstate in vbox_test, require 2 clean captures before any keep-fix, poweroff+no-leak every run.
Vote: wine-first + tooling hardening.

## Scholar
Approach: After each wall, fetch real wine source before inventing kernel patches. Prefer named wine errors and WINEDEBUG over opaque #PF dumps when protocol is already working.
Vote: wine-first + source-grounded fixes.

## Engineer
Approach: One hypothesis per round, reversible diagnostics, revert on no-progress. Keep genuine general fixes even if they miss the wall (rounds 235/247/250 precedent).
Vote: wine-first.

## Pathfinder
Approach: Parallel track Grok Code only when wine is idle on env flakiness — node/cli path already proven for Claude Code; Grok Code is mostly staging + env. Steam remains after d3d9 REF path is ready.
Vote: primary wine; opportunistic Grok Code on blocked boots.

## Majority decision
**Wine cascade first (4/5).** Harden boot tooling (discardstate). Characterize post-gen-6 wall next. Grok Code secondary when wine boots are blocked by environment. Steam after real Wine GUI.
