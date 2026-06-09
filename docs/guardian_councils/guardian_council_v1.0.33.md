# Guardian Council — v1.0.33 System Package Managers Tier

**Date:** 2026-04-19
**Tier:** v1.0.33 System Package Managers
**Scope:** 7 `_gw` shim modules — apt_gw, yum_gw, dnf_gw, pacman_gw, apk_gw, portage_gw, zypper_gw.

## Collision Scan
- Base filenames: clear (0 collisions).
- Prefixes `aptg`, `yumg`, `dnfg`, `pcmg`, `apkg`, `ptgg`, `zypg`: all clear.
- 0 collisions, 0 pivots.

## Guardians

### Architect
Each system package manager gets a sentinel gate matching its native control: apt repository allowlist, yum transaction size cap (atomic-group size), dnf module stream pin (one active stream per module), pacman sync level cap (`-Sy` vs `-Syu` vs `-Syuu`), apk virtual package allowlist, portage USE flag count cap, zypper solver mode pin (install/verify/dup/up). Fixed-size; no heap.

### Sentinel
- apt_gw (aptg): `repository_mask` bitmap — `update(repository)` rejects when zero or outside mask (rejected_repository).
- yum_gw (yumg): `transaction_size_cap` — `commit(transaction_size)` rejects when zero or above cap (rejected_transaction).
- dnf_gw (dnfg): `module_stream_pin` equality — `enable(stream)` rejects when ≠ pin (rejected_stream).
- pacman_gw (pcmg): `sync_level_cap` — `sync(level)` rejects when zero or above cap (rejected_sync).
- apk_gw (apkg): `virtual_mask` bitmap — `add(virtual)` rejects when zero or outside mask (rejected_virtual).
- portage_gw (ptgg): `use_flags_cap` — `emerge(use_flags)` rejects when zero or above cap (rejected_useflags).
- zypper_gw (zypg): `solver_mode_pin` equality — `solve(mode)` rejects when ≠ pin (rejected_solver).

### Scholar
Gates map to real operational constraints in each package manager: apt's sources.list, yum's transaction atomicity, dnf's module streams, pacman's `-S` levels, apk's virtual packages, Gentoo's USE flags, zypper's solver modes. Library-faithful vocabulary.

### Engineer
Uniform structs, typed `rejected_*` counters. Single-op surface each: `update / commit / enable / sync / add / emerge / solve`. Zero comments, zero empty lines, ternary returns.

### Pathfinder
**Next tier proposal (v1.0.34):** Language Runtimes — cpython_gw, pypy_gw, node_runtime_gw, deno_gw, bun_gw, jvm_gw, dotnet_runtime_gw. Natural follow-on to the system package-manager layer.

## Vote
5/5 ratify. 0 pivots. Ship.
