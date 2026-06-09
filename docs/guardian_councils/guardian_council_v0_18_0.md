# Guardian Council — v0.18.0 "Restrict"

**Date:** 2026-04-19
**Theme:** Process isolation. What a process is allowed to see, touch, call, or execute. The building blocks Linux uses for containers and systemd sandboxing — and what Windows 11 calls AppContainer.

## Verdict: 5-0 BUILD

### Architect
Every module is a gate on an existing primitive. Namespaces partition existing PID / mount / net tables. Cgroups attach to process.c's pid set. Seccomp filters syscall_handlers.c dispatch. Capabilities gate privileged operations. Containers compose namespaces+cgroups+caps+seccomp+rootfs. Overlayfs layers onto vfs.c. MAC profile is orthogonal enforcement at file-open and connect time.

### Sentinel
- **namespaces**: unshare always creates a NEW ns (never reuses an existing id); PID 1 inside a PID ns cannot be killed by siblings.
- **cgroups**: memory.max > memory.low > memory.min (strict ordering); CPU weight in [1, 10000] per cgroup v2 spec.
- **seccomp**: a filter is ONLY allowed to narrow — adding a whitelist entry cannot re-allow a previously denied syscall once the filter is locked (matches real seccomp's no-new-privs semantics).
- **capabilities**: drops are permanent within a process; no re-grant except on explicit exec of a file-capable binary.
- **container**: rootfs must be set before start; cannot start a container that shares PID ns with init AND requests CAP_SYS_ADMIN (that's a container escape pattern).
- **overlayfs**: lower layers are immutable from the overlay perspective; writes always go to upper; whiteout entries mask lower files.
- **mac profile**: deny-by-default on profiles marked ENFORCING; ruleless profile in ENFORCING mode denies everything.

### Scholar
- Linux namespaces: PID, MNT, NET, UTS, IPC, USER, CGROUP, TIME.
- cgroups v2: unified hierarchy, controllers attach to subtree. io.weight / cpu.weight / memory.min/low/high/max.
- seccomp-bpf: strict mode + filter mode. We model filter mode only (whitelist/blacklist).
- POSIX capabilities: bounding, permitted, effective, inheritable sets. We model bounding + effective this pass.
- OCI runtime spec: config.json with process / root / mounts / linux sections.
- overlayfs: lowerdir, upperdir, workdir. Whiteout via character device in real overlayfs; we model by boolean.
- AppArmor/SELinux: path-based (AA) or label-based (SELinux). We use a hybrid name-match rule.

### Engineer
Files:
- `namespaces.c` / `namespaces.h`
- `cgroups.c` / `cgroups.h`
- `seccomp.c` / `seccomp.h`
- `capabilities.c` / `capabilities.h`
- `container.c` / `container.h`
- `overlayfs.c` / `overlayfs.h`
- `mac.c` / `mac.h`

Caps: 8 ns per type × 6 types, 16 cgroups, 8 seccomp filters × 64 rules, per-pid caps mask, 8 containers, 4 overlay mounts × 8 layers, 16 MAC profiles × 32 rules.

### Pathfinder
Independent modules. Target: +70+ asserts, 0 failures.

## Decision
5-0 **BUILD**.
