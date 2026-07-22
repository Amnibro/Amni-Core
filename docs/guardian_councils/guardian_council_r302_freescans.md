# Guardian Council — r302 free-scan

## Architect
Free-scan must not call map_high (burns pool). Zero-COW 2MB first for high non-image NP faults.

## Sentinel
Exclude g_wine_img range from zero-first so image pages still map_from_boot/map_high.

## Scholar
r301b: 1996× pf e=0 at 0x17fff…, ZP2M=0, NEST-PF write — confirms map_high path.

## Engineer
Ship ZP-first + batch 255 + pipe_live data bypass + epoll re-scan.

## Pathfinder
Majority ship. Retest when host allows longer stable QEMU; prove R302-ZP2M after VFORK.

## Vote
5/5 ship code; retest pending stability.
