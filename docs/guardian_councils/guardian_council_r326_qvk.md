# guardian_council_r326_qvk
## Architect
Return proper KEY_VALUE_PARTIAL_INFORMATION (class 2): Type=REG_SZ, DataLength=0, ResultLength=12. Empty success is valid and matches wine null-terminate at Data+0.
## Sentinel
Do not return SUCCESS without writing buffer; that caused #SS (non-canonical stack index from garbage DataLength). Prefer STATUS_OBJECT_NAME_NOT_FOUND only when buffer path is unused.
## Scholar
Wine @ RVA 0x67600: NtQueryValueKey class=2 len=0x7e; on success reads DataLength at info+8, shr 1, writes null at info+12+DataLength. DataLength=0 is safe.
## Engineer
PE arg map: a3=r10=KeyHandle, a2=rdx=ValueName, a4=r8=Class, a5=r9=Info, [rsp+0x28]=Length, [rsp+0x30]=ResultLength.
## Pathfinder
Also log value name WCHAR prefix; optional SystemRoot REG_SZ later if still stuck.
## Vote
Majority: Engineer+Architect+Scholar — fill partial info with DataLength=0 REG_SZ.
