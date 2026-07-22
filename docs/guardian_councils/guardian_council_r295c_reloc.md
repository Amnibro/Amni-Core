# Guardian Council — r295c PE relocations

## Problem
MapView maps real PE images (kernel32 img=63000, ntdll-scale img=295000) at low VA (0x4020000) while preferred ImageBase is high (~0x178000000). Ldr exits STATUS_INVALID_IMAGE_FORMAT (c000007b). Reloc patch landed but failed to compile: lx_pe_map_image used g_lx_ser/lxhex before declaration.

## Guardians
| Guardian | Proposal | Vote |
|----------|----------|------|
| Architect | Forward-decl serial helpers; keep map_image early near PE tables | yes |
| Sentinel | Bound reloc walks to SizeOfImage; skip bad types | yes |
| Scholar | PE32+ DIR64 (10) + HIGHLOW (3); rewrite ImageBase | yes |
| Engineer | Minimal fix: decl order only, rebuild, prove RELOC on serial | yes |
| Pathfinder | If still c000007b: imports/entry RVA next (r296) | yes |

## Majority
Forward-decl + existing reloc body; rebuild; vbox; analyze RELOC and TERM path.
