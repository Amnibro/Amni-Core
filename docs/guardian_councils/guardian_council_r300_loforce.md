# Guardian Council — r300 map_free_area / LOFORCE

## Architect
Force-split identity huge pages only on wine FIXED*_NOREPLACE in a low safe band; elsewhere return EEXIST so wine's free-area search continues without clobbering stack/KUSD.

## Sentinel
Global amni_map_phys force-split is too dangerous (r300 #DE wiped stack). Keep force in dedicated helper; guard with guest RSP + VA band; never early-EEXIST KUSD 0x7ffe0000.

## Scholar
Linux MAP_FIXED_NOREPLACE fails with EEXIST if any page is mapped. Our identity map makes all low RAM "present". Treat identity as reclaimable only in 16MB–512MB; real Linux-like free holes via private pool pages after huge split.

## Engineer
Implement amni_map_phys_force; LOFORCE path: map_phys then force; log [R300-LOFORCE]; pool-backed zero pages; restore KUSD fallthrough.

## Pathfinder
Majority: scoped force + EEXIST elsewhere + KUSD exempt. Ship r300e. Next wall: get_handle_fd INVALID_HANDLE after new_process (SCM child path), not map_free.

## Vote
Architect+Sentinel+Scholar+Engineer+Pathfinder = 5/5 scoped LOFORCE. Shipped.
