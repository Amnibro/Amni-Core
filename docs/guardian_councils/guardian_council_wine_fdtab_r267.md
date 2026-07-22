# Guardian Council — r267 fdtab always / PEER-SAME

## Problem
r266c: PEER-SAME cgrp=cur=01S; wine client Bad file descriptor; REEXEC wineboot; epoll spin 7.7MB.
spawn=0 all gens; g_lx_spawned_wine never set (no preloader path).

## Architect
fdtab_switch gated on spawned_wine||cowfork_child. Main wine has neither → after wineserver creates g=01, live table stays server's; connect writes client end into wineserver table → PEER.

## Sentinel
Always-switch on g_wine_test is safe: wine_test boot is wine-only after autorun. Bootstrap group0 absorbs early syscalls.

## Scholar
Serial: FDGRP-NEW g=01 tidx=02 for wineserver; first ACCEPT PEER-SAME cgrp=01; CONNECT never logged group0. Disproves "same tid key"; proves missing switch on client.

## Engineer
Ship: (1) always fdtab_switch when g_wine_test (2) lx_run_one fdtab restore (3) accept prev restore (4) q_cgrp shift (5) FORK-FROM-0 save (6) spawn on wine64 path.

## Pathfinder
If PEER remains, next: per-fd owner group stamp at socket() time; migrate client end on accept.

## Vote
4/5 for always-switch + restore. Pathfinder secondary if residual PEER.
