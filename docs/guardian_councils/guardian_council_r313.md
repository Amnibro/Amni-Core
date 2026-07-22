# Guardian Council r313

## Problem
After preferred MAP of kernel32, `R309-PEB-LDR-NEW` installs empty fake LDR. Wine loses module list mid-load. Also PE remaps ntdll at 0x170000000 while unix ntdll lives at 0x6ffffff40000.

## Vote
Architect: never PEB-LDR-NEW once pem has entries.
Engineer: drop ensure_ldr from MAP path (fix only); alias ntdll size 0xaa000 to existing high MZ.
**Ship r313.**
