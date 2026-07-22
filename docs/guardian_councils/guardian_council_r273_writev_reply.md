# Guardian Council r273 — child silent after init_first

## Architect
Attach path works (pid=0028, info_size=1334). Hang is post-reply, pre-open_mapping. Prefer transport correctness (writev/reply pipe) over wine-side hacks.

## Sentinel
writev adding negative EAGAIN into tot can yield partial-write kill or wrong short count. PIPE_W returning 0 when full is also wrong. Fix both.

## Scholar
Wine send_reply uses writev(header, data). If only header lands, reply_size>0 and client blocks on second read; POLLOUT must complete variable bytes. Correct short-write semantics enable that path.

## Engineer
Ship: (1) writev stop on error/short like readv; (2) PIPE_W -EAGAIN when full; (3) RPL-HDR dump of first 8 reply bytes; (4) WVV log.

## Pathfinder
Majority: transport fix first, then retest. If still stuck, RPL-HDR shows whether reply_size is 0 vs machines pending.

## Decision
Majority (4/5): implement writev + PIPE_W fix + diagnostics. Re-run VBOX r273.
