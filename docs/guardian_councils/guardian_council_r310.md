# Guardian Council r310 — apiset c0000482

## Problem
map_view of apisetschema succeeds at high VA but content is zeros (anonymous mmap only). ntdll uses path-based mfs mmap + MODLD copy; section-fd path does not.

## Vote
Engineer+Pathfinder: post-mmap fill from mfs when dest empty and name matches apiset.
Sentinel: scope to child + 64KB + high VA only (r310b) after broad fill regressed.
**Ship r310b.**
