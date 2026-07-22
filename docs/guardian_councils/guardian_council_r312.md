# Guardian Council r312 — post-preferred c000007b

## Problem
After preferred MAP×3, PE path does nr=0x78 many times then nr=0x50 then #UD c000007b.

## Evidence
ntdll PE stubs: **0x78=ZwProtectVirtualMemory**, **0x50=ZwInitializeNlsFiles** (not Protect). 0x78 was bare success (no OldProtect). 0x50 PE-OK with no BaseAddress/NLS setup.

## Vote
Engineer: write OldProtect=PAGE_EXECUTE_READWRITE; page-align base/size on Protect.
Scholar: InitializeNlsFiles allocate page + locale 0x409 + size.
Sentinel: keep scope tight; log R312-PROT/NLS.
**Ship r312.**
