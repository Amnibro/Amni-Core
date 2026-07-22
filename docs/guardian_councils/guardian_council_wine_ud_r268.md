# Guardian Council — r268 wineboot #UD

## Architect
r267 PEER fix kept always-fdtab. Secondary spawn-on-wine64 forced lx_high_alloc for nested `/usr/bin/wine` (sp=1 cx=0 lb=0x18000000000) → execute 0xff pages → #UD. r266c loaded wine low with sp=0, no #UD.

## Sentinel
Revert spawn flag change only; do not touch fdtab always-switch.

## Scholar
Serial proof: r266c exld wine lb=0x3fde4000/#82000 sp=0; r267 lb=0x18000000000 sp=1 + #UD code=ff.

## Engineer
Also widen #UD recovery to 0x18… range so high-image crashes kill/reexec instead of halt dump.

## Pathfinder
If PEER returns after revert, set spawn only for memfs without high_alloc gate.

## Vote 5/5 revert spawn-on-wine keep always-fdtab.
