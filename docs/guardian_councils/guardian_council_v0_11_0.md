# Guardian Council — v0.11.0 "Userspace Front Door"

**Date:** 2026-04-18
**Scope:** 8 user-facing modules to make Amni-Core feel like a desktop OS — init/services, accounts, window manager, fonts, widgets, clipboard, DHCP, locale.

## Architect
> "Phase 2 ships the kernel. Phase 3 ships *the OS*. v0.11.0 is the first user-visible mile of Phase 3 — a service manager so the system can boot itself, a window manager so apps have somewhere to draw, accounts so multiple humans can use the same machine. These are the bricks that turn 'kernel runs in QEMU' into 'I logged in and opened a window.' Build all eight."
> **Vote: build, breadth-first.**

## Sentinel
> "Three high-risk surfaces here: (1) password storage — never plaintext, never reversible, use Reffelt+Keccak salting. (2) DHCP — accepts unauthenticated network responses, must validate XID match + magic cookie + bounded option length, reject overlong option values. (3) Clipboard — cross-process data sharing, must enforce size caps and MIME-type whitelist. Init must never respawn a service in tight crash loops (rate limit). WM hit-testing must bound z-order traversal."
> **Vote: build, with adversarial-input hardening on DHCP, clipboard, and login.**

## Scholar
> "Citations: RFC 2131 (DHCP) for option codes 1/3/6/51; PAM-style account model from POSIX.1; X11/Wayland for WM event semantics; CSS box model for widget layout; CLDR data shape for locale records (BCP-47 tags). Don't reimplement Unicode normalization yet — Amni-Core has Keccak; reuse it for password salting via PBKDF2-style iteration."
> **Vote: build, with cite-the-spec headers.**

## Engineer
> "Window manager and widgets share a coordinate type (`amni_rect_t`). Define it once, in `wm.h`, and reuse. Init's service struct should carry a function pointer for start/stop so users can register native services without process spawning. DHCP needs the existing UDP module — port 68 client, 67 server. Locale records are tiny structs — populate 6-8 common locales statically (en_US, en_GB, fr_FR, de_DE, ja_JP, zh_CN) so apps have something to query day one."
> **Vote: build, share types where it makes sense, no surprises.**

## Pathfinder
> "This is the version where 'Amni-Core' starts to look like a product. Before this, every demo screenshot is a framebuffer test pattern. After this, demo screenshots have a login prompt and a window. That's the wedge — investors, contributors, and the maintainer himself will start *using* what they see. Ship it."
> **Vote: build, ship as v0.11.0 'Userspace Front Door'.**

## Verdict
**5-0 BUILD.** Sentinel hardenings load-bearing on DHCP/clipboard/login. Shared `amni_rect_t` from wm.h. 6-8 statically-populated locales. Spec citations in file headers.
