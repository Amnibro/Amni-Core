# Amni-Core v0.5.15 Comprehensive Status Checklist
**Date: 2026-02-22 | Post-Keyboard Fix Release**

---

## WORKING (Confirmed)

### Input — Mouse
- [x] VMMDev PCI driver (0x80EE:0xCAFE) — absolute mouse positioning
- [x] Cursor tracks physical mouse movement in VBox GUI
- [x] ps2_mouse_init() aux trigger for VMMDev integration
- [x] VMMDev ReportGuestInfo + SetMouseFeatures handshake
- [x] Mouse coordinate scaling (0-65535 → screen resolution)

### Input — Keyboard
- [x] kb_init() — clears i8042 config bit 4, re-enables keyboard port
- [x] kb_enforce() — periodic re-enable every 60 frames (firmware keeps disabling)
- [x] kb_poll() — direct PS/2 scan set 1 decode with ring buffer
- [x] UEFI read_key_stroke fallback (paravirtual path)
- [x] Shift key support (uppercase letters, symbols)
- [x] E0 prefix handling (arrow keys, Home/End/PgUp/PgDn/Delete)
- [x] Full ASCII: a-z, 0-9, punctuation, space, enter, backspace, tab
- [x] F1-F12 function keys
- [x] Virtual clicks: F9=left click, F10=right click, Enter/Space=left click

### Input — Clicks
- [x] Single left click (F9 or Enter/Space) — confirmed via serial log
- [x] Single right click (F10) — opens context menu on desktop
- [x] Click detection: ml_click / mr_click edge detection

### Window Management
- [x] Open windows from Start menu, desktop icons, F1-F8 hotkeys, context menu
- [x] Close windows (X button or ESC)
- [x] Minimize windows (taskbar restore, _ button)
- [x] Maximize / restore toggle
- [x] Window dragging (titlebar)
- [x] Window resizing (bottom-right corner)
- [x] Z-order / bring-to-front on click
- [x] Focus tracking (highlighted titlebar)
- [x] Tab key cycles focus between windows
- [x] Taskbar shows running windows
- [x] Up to 16 simultaneous windows

### Desktop
- [x] Procedural wallpaper (deep space + nebula + stars)
- [x] Taskbar with Start button
- [x] Start menu (8 app entries)
- [x] Right-click context menu (Terminal, SysInfo, Files, Settings, Refresh)
- [x] Desktop icons (left side, 8 apps)
- [x] Clock display in taskbar (from UEFI RTC)

### Apps — Working
- [x] Terminal: command input, help/info/mem/gpu/drivers/net/fs/bench/ver/clear/date/uptime/ps/echo
- [x] Notepad: text input with cursor, backspace, enter (newlines)
- [x] Calculator: digit entry, display, +, -, *, / operators, C clear, = evaluate
- [x] System Info: OS version, arch, firmware, RAM, GPU, resolution, drivers, tests
- [x] File Browser: directory listing, navigable subdirectories, back button
- [x] Benchmark: integer benchmark with bar chart visualization
- [x] Settings: display info, system info, theme colors, checkboxes (decorative)
- [x] Task Manager: running windows list, close buttons, memory, uptime, event log

### System
- [x] Serial debug (COM1 → file)
- [x] WaitForEvent timer-based main loop (~60fps)
- [x] UEFI boot sequence with progress bars
- [x] GOP framebuffer double-buffered rendering
- [x] Event log ring buffer (32 entries, timestamped)
- [x] Base-17 debug overlay on screen
- [x] Memory probing via UEFI memory map
- [x] Watchdog timer disabled

### Build / Deploy
- [x] Clang 21 + lld-link cross-compilation
- [x] FAT16 disk image builder (make_efi_disk.py)
- [x] VirtualBox VM provisioning (setup_vbox.bat)
- [x] VDI swap deploy pipeline

---

## BROKEN / NOT WORKING

### Input — Mouse (Critical)
- [ ] **Double-click not implemented** — no dbl_click timer/detection; single clicks only
- [ ] **Physical mouse buttons not readable** — VMMDev provides position only, not button state; relies entirely on keyboard virtual clicks (F9/F10)
- [ ] No mouse wheel / scroll support
- [ ] No drag-and-drop for desktop icons

### Input — Keyboard
- [ ] Caps Lock not tracked (only shift toggles case)
- [ ] Ctrl/Alt modifiers not detected or used
- [ ] No key repeat (hold-to-repeat)
- [ ] No numpad support

### Calculator (Bug)
- [ ] **Integer-only math** — `27 / 7` = `3` not `3.857...` — uses int64_t division, truncates to floor. No floating-point support.
- [ ] No decimal point button
- [ ] No negative number input (only result can be negative)
- [ ] Display overflow for large numbers
- [ ] No order-of-operations (strictly left-to-right, no parentheses)

### Settings (Non-functional)
- [ ] **Checkboxes are decorative** — clicking them does nothing (no toggle state, no callback)
- [ ] **No navigation** — no tabs, no scrollable sections, no sub-pages
- [ ] Cannot change resolution
- [ ] Cannot change theme
- [ ] Cannot toggle clock/shadows/logging
- [ ] No save/load of preferences
- [ ] Version string hardcoded to "v0.5.4" (stale)

### Context Menu
- [ ] Right-click only works on empty desktop (not on windows, taskbar, or icons)
- [ ] "Refresh" option doesn't visibly do anything meaningful

---

## MISSING FEATURES (Not Implemented)

### Core Architecture
- [ ] **Not GPU-first** — all rendering is CPU-side via UEFI GOP BLT; no GPU command submission, no compute shaders, no VRAM allocation used for rendering
- [ ] No GPU compute pipeline (PM4 ring buffer exists in Phase 1 sim only)
- [ ] No real process isolation / memory protection
- [ ] No actual filesystem (Files app shows hardcoded mock directories)
- [ ] No actual networking (Terminal `net` command shows static text)
- [ ] No actual driver model (Terminal `drivers` command shows static text)
- [ ] No multi-threading / async task scheduling in UEFI environment

### Missing Apps
- [ ] **Web Browser** — not implemented
- [ ] **Device Manager** — not implemented (no USB/PCI device enumeration UI)
- [ ] **Bluetooth Manager** — not implemented
- [ ] **WiFi / Network Manager** — not implemented
- [ ] **Audio / Sound** — no audio subsystem
- [ ] **Image Viewer** — not implemented
- [ ] **Clock / Calendar** — only taskbar clock, no standalone app
- [ ] **System Monitor** — Task Manager is basic (no CPU/GPU usage graphs)
- [ ] **Package Manager / App Store** — not implemented
- [ ] **Text Editor (advanced)** — Notepad has no select/copy/paste/save/load
- [ ] **File Manager (real)** — current file browser is mock data only
- [ ] **PDF / Document Viewer** — not implemented

### UI / UX Gaps
- [ ] **Flat / dated appearance** — no rounded corners, no transparency, no blur, no anti-aliased text
- [ ] 8x8 bitmap font only — no scalable fonts, no font selection
- [ ] No window snap (drag to edge)
- [ ] No window shadows (drop shadow code exists in gfx.c but minimal)
- [ ] No animations (window open/close/minimize are instant)
- [ ] No notification system / toast messages
- [ ] No scrollbars in app content (notepad, terminal truncate at window edge)
- [ ] Terminal has no scroll-back history
- [ ] No clipboard (copy/paste between apps)
- [ ] No system-wide keyboard shortcuts (only ESC, F1-F8, F9/F10, Tab)
- [ ] No on-screen keyboard (accessibility)
- [ ] Start menu items have no icons (text only)
- [ ] Desktop icon appearance is basic (colored squares + text)
- [ ] No tooltips on hover
- [ ] No loading indicators / spinners
- [ ] No dialog boxes (confirm close, error messages)
- [ ] No multi-monitor support

### Terminal Limitations
- [ ] No pipe / redirect support
- [ ] No tab-complete
- [ ] No command history (up arrow)
- [ ] No scripting / shell language
- [ ] Output is static text for most commands (info, gpu, drivers, net, fs)
- [ ] No scrollback — output clips at window boundary
- [ ] `echo` only — no variable expansion, no environment

### File Browser Limitations
- [ ] Directories are hardcoded mock data (not real filesystem)
- [ ] Cannot create/rename/delete files
- [ ] Cannot open files
- [ ] No search functionality
- [ ] No file properties / size display (only description text)

### Task Manager Limitations
- [ ] No CPU/GPU usage percentages or graphs
- [ ] No per-process memory tracking
- [ ] No process priority adjustment
- [ ] Close button may misalign when windows are closed/reordered

---

## HARDCODED / STALE VALUES
- [ ] SysInfo shows "GPU: VGPU (QEMU VGA)" — should say VBoxSVGA
- [ ] SysInfo shows "Scheduler: GPU-first preemptive" — not actually implemented
- [ ] SysInfo shows "Drivers: 8 loaded (all OK)" — static lie
- [ ] SysInfo shows "Tests: 162 passed, 0 failed" — from Phase 1/2 unit tests, not runtime
- [ ] Settings shows "OS: Amni-Core v0.5.4" — stale (now v0.5.15)
- [ ] Terminal `gpu` shows "RDNA3 VGPU" / "Wave64" — fantasy, not real GPU info
- [ ] Terminal `drivers` lists "gpu_radeon_vgpu" etc — fiction
- [ ] Terminal `net` shows "interface: vnet0" / "DHCP active" — no network exists
- [ ] Terminal `fs` shows "GPUFS v1.0 / 256 inodes" — no such filesystem
- [ ] File Browser shows mock dirs: /kernel, /drivers, /system, /media, /users
- [ ] Benchmark "Integer: DONE" / "Memory: DONE" with no timing metrics
- [ ] Boot progress bars run on timers, not actual init progress

---

## PRIORITY ACTION ITEMS

### P0 — Blocking / Broken
1. Double-click detection (timer-based, needed for icon open interaction)
2. Calculator integer division bug (add fixed-point or float)
3. Settings checkboxes non-functional

### P1 — Core Experience
4. Real mouse button support (read VBox absolute pointer button state or implement USB HID)
5. Scrollbar/scrollback for Terminal and Notepad
6. Settings navigation (tab panels or section expand/collapse)
7. Update all hardcoded version strings to current

### P2 — Architecture
8. GPU-first rendering (move framebuffer ops to GPU compute where possible)
9. Real filesystem support (read FAT16 from disk at minimum)
10. Actual process model beyond window management

### P3 — Feature Gap
11. Web browser (even basic HTTP + text rendering)
12. Device Manager (enumerate PCI/USB and display)
13. Clipboard / copy-paste
14. Modern UI (rounded corners, better fonts, transparency)

---

## Roadmap items carried over from the v1.0 master checklist
These are high‑level research/drift goals from the original GPU‑OS checklist that have not yet been reflected in the prototype. They should inform future work beyond the current UI bugfixes.

### Architecture & kernel
* GPU‑first rendering and compute pipeline (PM4 ring, GPU scheduler, VRAM allocator).
* Real GPU kernel with process scheduling, memory manager, system call interface running on GPU cores.
* GPU interrupt handling & I/O dispatcher.
* Process isolation, protection domains, context switching.
* Dynamic power/thermal management for GPU.

### HAL & drivers
* Unified GPU HAL for multiple vendors (AMD/NVIDIA/Intel) with real backends.
* USB HID/display/input drivers implemented and fully functional (not scaffold).
* Audio processing on GPU and real audio output drivers.
* Network interface drivers with GPU packet processing (Ethernet/WiFi/Cellular).
* Storage drivers (NVMe/HDD) with GPU‑direct I/O.
* Full USB host/peripheral support including enumeration/configuration/power.

### File system & storage
* GPU‑accelerated file system (GPUFS) with metadata, journaling, async I/O.
* Directory management, permissions, symbolic/hard links, backup/snapshot.
* Compression/decompression and GPU‑accelerated search/indexing.

### Testing & validation
* Bootable OS image with full hardware support (beyond VM).
* Unit and integration test suites exceeding 162 tests covering new modules.
* Performance benchmarks vs Windows targets.

> These roadmap items are tracked in the master checklist for overall project direction; they are **not** currently implemented in v0.5.15. Use them to prioritise post‑prototype development.

---

## Long‑term roadmap tasks (from master v1.0)
These are the uncompleted checklist items from the GPU‑OS master document. They are merged here as checkboxes so they cannot be missed.

- [ ] Research GPU architectures and compute capabilities (AMDGPU, Vulkan Compute)
- [ ] Analyze existing GPU-accelerated systems (e.g., GPU kernels, compute frameworks)
- [ ] Research GPU-based file systems and storage solutions
- [ ] Copy the prototype to a flash drive or VM for isolated testing
- [ ] Measure efficiency metrics (e.g., simulated performance benchmarks, resource usage estimates)
- [ ] If efficiency or completeness is subpar, iterate by revisiting research areas and refining plans

- [ ] Create GPU power management and thermal control
- [ ] Measure efficiency metrics (e.g., boot time, memory usage, CPU-GPU interaction latency)
- [ ] If efficiency or stability is subpar, iterate by debugging issues and optimizing code

- [ ] Create a bootable OS image with hardware support
- [ ] Copy the image to a flash drive or VM for hardware testing
- [ ] Measure efficiency metrics (e.g., driver performance, hardware compatibility, latency)
- [ ] Confirm completion of driver development through hardware tests and benchmarks
- [ ] If efficiency or compatibility is subpar, iterate by fixing driver bugs and optimizing HAL

- [ ] Implement file I/O operations on GPU
- [ ] Develop directory management and permissions
- [ ] Create backup and recovery mechanisms
- [ ] Implement file compression/decompression on GPU
- [ ] Build indexing and search capabilities using GPU
- [ ] Integrate file system and storage components into the OS image
- [ ] Create a bootable version with file system support
---

## NOTES
- VirtualBox config: `--firmware efi64 --mouse usbtablet --keyboard ps2 --graphicscontroller vboxsvga`
- Keyboard fix discovery: UEFI firmware sets i8042 config byte to 0xFA (bit 4=keyboard disabled). kb_init clears it, kb_enforce re-enables every 60 frames because firmware keeps re-disabling it.
- VMMDev mouse gives position only; AbsolutePointer protocol returns NOT_READY for button state (ConSplitter proxy). All clicks are virtual via keyboard.
- The hybrid keyboard approach (kb_poll + UEFI fallback) works because UEFI consumes port 0x60 data via timer callbacks between our polls, but read_key_stroke successfully returns the processed keys.
