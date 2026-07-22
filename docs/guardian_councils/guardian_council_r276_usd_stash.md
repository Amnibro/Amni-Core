# Guardian Council r276 — USD status 0x014c8664

## Diagnosis
r275 skip-second-read left `reply_stash` holding init_first machines (`0x8664`,`0x014c` = AMD64+I386). Next `wait_reply` read TAKEs 4 bytes into open_mapping reply header → client status `0x014c8664`. Server open_mapping still `=0`.

## Guardians
- **Architect:** FILL already writes reply_data; with ntdll skip, never stash when rd set.
- **Sentinel:** If ntdll unpatched, second read needs stash — only stash when `!rd`.
- **Scholar:** `0x014c8664` LE = machines word pair; smoking gun.
- **Engineer:** Export `reply_stash_clear`; FILL→clear; else put.
- **Pathfinder:** Same as Engineer; retest USD path.

## Vote
Unanimous: clear/no-stash on successful FILL to rd.
