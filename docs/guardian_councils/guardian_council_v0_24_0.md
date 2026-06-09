# Guardian Council — v0.24.0 "Mount"

## Convened 2026-04-19 for /loop autonomous iteration

### Architect
Seven modules that bind the OS to the desktop metaphor: env_vars (environ store), dbus_bus (message router), fstab (mount table), kbd_shortcuts (global shortcut dispatch), wm_rules (window placement rules), vt_tty (virtual terminals), touch_gestures (multi-touch recognition). None collide with the 172 existing headers. Verdict: **BUILD**.

### Sentinel
- **env_vars**: set refuses empty name; unset refuses unknown; export-count capped.
- **dbus_bus**: send refuses unknown destination; reply_serial must match call serial; unique-name generated deterministically.
- **fstab**: add refuses duplicate mount_point; mount refuses already-mounted; unmount refuses not-mounted.
- **kbd_shortcuts**: bind refuses duplicate (mod, key) combo; dispatch returns 0 on no match.
- **wm_rules**: add refuses empty class pattern; match first-hit by insertion order.
- **vt_tty**: switch refuses unknown vt id; max 6 VTs per Linux convention.
- **touch_gestures**: recognize returns enum (NONE/TAP/SWIPE_*/PINCH/ROTATE); contact count ∈ [1, 10].

### Scholar
- POSIX environ / glibc setenv/unsetenv
- freedesktop D-Bus spec
- Linux /etc/fstab format
- X11 keysym + Wayland wl_keyboard modifier masks
- Sawfish/Devilspie window rules
- Linux VT ioctl (VT_ACTIVATE)
- libinput gesture recognition

### Engineer
Caps: 32 env vars × 64-char name × 128-char value, 16 dbus objects × 32 msgs, 8 fstab entries, 32 shortcuts, 16 wm rules, 6 VTs, 10 touch contacts. All fixed-size.

### Pathfinder
Build order: env_vars, fstab, kbd_shortcuts, wm_rules, vt_tty, touch_gestures, dbus_bus. ~55 new T() calls.

## Verdict: **5-0 BUILD**
