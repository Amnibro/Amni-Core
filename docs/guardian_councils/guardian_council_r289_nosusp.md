# Guardian Council r289

## Problem
r288 NOSUSP never fired: tracked request **write fd** but wine reads replies on a **different reply_fd**.

## Decision
| Guardian | Vote |
|----------|------|
| Architect | Per-thread last-req index array | Yes |
| Sentinel | Zero suspend when err=0 && last_req[idx]==4 | Yes |
| Scholar | Break VFORK spin after saw_initdone | Yes |
| Engineer | Patch wineserver binary | No |
| Pathfinder | Ship Architect+Sentinel+Scholar | Yes |

Majority: per-idx NOSUSP + early VFORK return after init write.
