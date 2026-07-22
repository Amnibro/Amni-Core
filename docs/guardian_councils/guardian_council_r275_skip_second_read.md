# Guardian Council r275 — child never second-reads init_first

## Problem
Child 002c: RPL-FILL+STASH (machines in reply_data), never RPL-TAKE. wait_reply needs second read_reply_data for reply_size>0. Parent TAKE works; child never issues syscall. machines_count uses reply_size field (must stay 4).

## Guardians

### Architect
Skip second read in ntdll when kernel FILL already wrote variable data into reply_data. Keep reply_header.reply_size for wine_server_reply_size.

### Sentinel
Risk: replies where FILL fails leave empty variable data. Mitigate: FILL covers rs<=256 with valid rd; parent already relies on FILL+TAKE.

### Scholar
Wine 9.17 wait_reply: read_reply_data(64) then if reply_size read_reply_data(reply_data, rs). init_first set_reply(supported_machines). FILL targets a1+0x48.

### Engineer
Patch site 0x33a86: `mov esi,[rbx+4]` → `xor esi,esi; nop` so test/jne skips second read; header field untouched.

### Pathfinder
Alternate: force child resume for second read. Tried r273–r274 (stash/CR3/pump) without TAKE. Skip-read is shorter path to open_mapping.

## Vote
Majority: Engineer + Architect + Pathfinder → ntdll skip second read + keep FILL.
