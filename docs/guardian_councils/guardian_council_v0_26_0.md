# Guardian Council — v0.26.0 "Daemon"

## Convened 2026-04-19 for /loop autonomous iteration

### Architect
Seven systemd-style per-service daemons that each manage one small piece of system state: hostnamed (hostname + chassis), timesyncd (NTP sync state), resolved (DNS stub resolver with cache), networkd (per-interface config), machined (running-machine registry), journald (binary journal with cursor), logrotate (log file rotation policy). Each is distinct from pre-existing modules: timesyncd is stateful vs ntp.h (protocol); resolved is a caching stub vs dns.h (protocol); networkd is per-interface config vs network_driver.h (driver); machined is running-machine state vs container.h (lifecycle); journald is binary indexed log vs syslog_ring.h (severity ring); logrotate is rotation policy vs klog.h (kernel log). Zero collisions against 186 existing headers. Verdict: **BUILD**.

### Sentinel
- **hostnamed**: set_hostname refuses empty; chassis ∈ {unknown, desktop, laptop, server, tablet, handset, vm}.
- **timesyncd**: poll_interval ∈ [16s, 2048s]; fallback servers capped; sync refuses without any server.
- **resolved**: query returns cached TTL-valid hit or stub-misses; cache capped 16 entries; stale entries evicted oldest-first.
- **networkd**: configure refuses duplicate interface; bring_up refuses not-configured; bring_down refuses not-up.
- **machined**: register refuses duplicate machine name; terminate refuses unknown; class ∈ {container, vm, host}.
- **journald**: write refuses severity > 7; cursor advances monotonically; get_next returns NULL past tail.
- **logrotate**: add refuses duplicate path; rotate refuses below min_size; max_keep caps retained generations.

### Scholar
- systemd-hostnamed (chassis types)
- systemd-timesyncd
- systemd-resolved (stub resolver)
- systemd-networkd
- systemd-machined
- systemd-journald (journal cursor format)
- Linux logrotate(8)

### Engineer
Caps: 1 hostnamed singleton, 1 timesyncd state + 4 servers, 16 resolved cache entries, 8 networkd interfaces, 4 machined machines, 128 journald entries (ring), 8 logrotate rules. All fixed-size.

### Pathfinder
Build order: hostnamed, timesyncd, resolved, networkd, machined, journald, logrotate. ~70 new T() calls projected.

## Verdict: **5-0 BUILD**
