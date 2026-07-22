# Guardian Council r314

## Problem
Post-NLS #UD stack c000007b; QVM (0x9c) MBI layout wrong; GetNlsSectionPtr (0x4d) missing (NOT_IMPLEMENTED).

## Vote
Engineer: fix MEMORY_BASIC_INFORMATION offsets; pem regions as MEM_IMAGE.
Scholar: 0x4d return NLS view; stash last NLS base from 0x50.
**Ship r314.**
