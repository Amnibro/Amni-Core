# Guardian Council — v0.23.0 "Secure"

## Convened 2026-04-19 for /loop autonomous iteration

### Architect
Initial picks (bluetooth, printer, locale, keyring, backup, firewall, network_manager) all collided with v0.12–v0.18 modules. Pivoted to seven adjacent "outward security" modules that have no existing implementation: polkit_authz (authorization rules), xdg_portal (sandboxed app permission gates), vpn (tunnel state), proxy_cfg (HTTP/SOCKS), hosts_file (/etc/hosts manager), xkb_layout (keyboard layouts), syslog_ring (syslog-style ring buffer distinct from klog). Verdict: **BUILD**.

### Sentinel
Sentinel rules per module:
- **polkit_authz**: check refuses unknown action id; ALLOW/DENY/AUTH_SELF/AUTH_ADMIN verdicts; root uid always allowed.
- **xdg_portal**: request refuses unknown portal id; revoke refuses already-revoked permission; audit trail counter.
- **vpn**: connect refuses already-connected tunnel; disconnect refuses idle tunnel; bytes_rx/tx counters.
- **proxy_cfg**: set refuses port 0 or > 65535; enable without host rejected (rejected_no_host); bypass list dedup.
- **hosts_file**: add rejects duplicate hostname; remove rejects unknown; resolve returns 0 on miss.
- **xkb_layout**: switch refuses unknown layout id; at most one active; variant string optional.
- **syslog_ring**: push on full overwrites oldest (evictions counter); severity ∈ [0, 7] (RFC 5424).

### Scholar
- PolicyKit — authorization framework
- freedesktop XDG Portal spec — sandboxed permission gates
- WireGuard/OpenVPN — VPN protocols
- glibc GAI/HTTP proxy envs
- /etc/hosts — POSIX hostname resolution
- libxkbcommon / XKB — keyboard layout model
- RFC 5424 syslog severity levels

### Engineer
Caps: 16 polkit actions × 8 subjects, 8 portals × 16 permissions, 4 VPN tunnels, 1 proxy cfg, 32 hosts entries, 8 layouts, 128 syslog ring. Fixed arrays, zero heap.

### Pathfinder
Build order: syslog_ring → hosts_file → proxy_cfg → xkb_layout → vpn → polkit_authz → xdg_portal. ~55 new T() calls.

## Verdict: **5-0 BUILD**
