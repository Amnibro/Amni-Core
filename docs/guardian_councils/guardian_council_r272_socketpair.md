# Guardian Council r272 — wineboot event wait / WINESERVERSOCKET

## Architect
fdtab_fork must keep socketpairs (both ends in parent table) so NtCreateUserProcess child inherits WINESERVERSOCKET; still drop one-sided server connections to avoid PEER dual-ends.

## Sentinel
Do not re-enable full connected-AF_UNIX copy (regressed PEER). Peer-in-table test is the precise carve-out.

## Scholar
Wine run_wineboot: creator of __wineboot_event spawns wineboot via NtCreateUserProcess; wineboot attaches via WINESERVERSOCKET and uses init_startup_info (no nested run_wineboot). Fresh connect → build_initial_params → waits on existing event → deadlock.

## Engineer
Ship FORK-KEEP-PAIR in amni_efi_fdtab_fork + SCM-STDIO-MAT for stderr alloc_file_handle in run_wineboot.

## Pathfinder
VBOX serial: expect FORK-KEEP-PAIR, child pid match new_process, set_event, past select, progress to hellowin/WINE64-TARGET.

## Majority
Architect + Sentinel + Engineer + Scholar + Pathfinder → ship socketpair keep + stdio materialize.
