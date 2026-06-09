# Guardian Council — v0.21.0 "Discover"

**Date:** 2026-04-19
**Theme:** How a user finds and launches what they want. MIME → default app → launcher → autostart, with recent files, bookmarks, thumbnails, icons as the discovery surface.

## Verdict: 5-0 BUILD

### Architect
mime_db is the dispatcher: extension → MIME type → default app id. application_launcher reads `.desktop`-style entries and exposes `launch(app_id, file_id)`. autostart fires entries at session start (gated by enabled flag). recent_files holds an LRU of paths; bookmarks holds named pinned paths. thumbnailer caches PPM-byte counts keyed by source path + size. icon_theme resolves icon-name → file path with fallback to Hicolor. They compose: file_manager → mime_db → application_launcher; bookmarks/recent_files surface from history; thumbnailer/icon_theme paint the file_manager.

### Sentinel
- **mime_db**: extension lookup is case-insensitive; setting a default app for unknown mime is rejected; ambiguous extension resolves to first registered.
- **application_launcher**: launch refuses unknown app_id; refuses if `Hidden=1`; counts launches per app.
- **autostart**: only `enabled=1` entries run; `run_once` entries don't re-fire after first run; `delay_ms` honored.
- **recent_files**: LRU push moves existing entry to head (no duplicate); evicts oldest at cap.
- **bookmarks**: rejects duplicate path; rename refuses to collide with existing label.
- **thumbnailer**: cache key = (path, size); cache hit returns existing thumb; eviction LRU when full.
- **icon_theme**: resolve walks themes in order, falls back to Hicolor; missing icon returns null without panic.

### Scholar
- freedesktop.org shared-mime-info: `application/pdf`, `image/jpeg`, etc; `mimeapps.list` for defaults.
- XDG Desktop Entry spec: `[Desktop Entry]` with `Type=Application`, `Exec=`, `Hidden=`, `OnlyShowIn=`.
- XDG Autostart spec: `~/.config/autostart/*.desktop`.
- XDG Recently Used: `~/.local/share/recently-used.xbel`.
- GTK bookmarks: `~/.config/gtk-3.0/bookmarks` — one URI per line, optional label.
- XDG Thumbnail spec: md5(uri) → `~/.cache/thumbnails/{normal,large}/<hash>.png`.
- XDG Icon Theme spec: theme inheritance, size dirs, fallback to Hicolor.

### Engineer
Files:
- `mime_db.c` / `mime_db.h`
- `application_launcher.c` / `application_launcher.h`
- `autostart.c` / `autostart.h`
- `recent_files.c` / `recent_files.h`
- `bookmarks.c` / `bookmarks.h`
- `thumbnailer.c` / `thumbnailer.h`
- `icon_theme.c` / `icon_theme.h`

Caps: 64 mime types, 32 apps, 16 autostart entries, 32 recent files, 32 bookmarks, 64 thumbs, 8 themes × 64 icons.

### Pathfinder
Independent modules. Target: +70 asserts, 0 failures.

## Decision
5-0 **BUILD**.
