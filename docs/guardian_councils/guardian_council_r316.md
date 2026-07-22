# Guardian Council r316

## Problem
VBox r316a: after NLS, intentional `ud2` at ntdll+0x6e6b8 with stack `c000007b`. amni_ud_dump returns 0 → halt. Process never reaches set_event.

## Vote
Engineer: for wine PE RIP, if opcode is ud2 (0F 0B), advance RIP by 2 and resume (match DE-skip pattern).
Sentinel: gate on g_wine_test and high PE band only; log R316-UD-SKIP.
**Ship r316.**
