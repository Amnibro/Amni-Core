# Amni-Core

**A from-scratch operating system that runs real Windows, Linux, and macOS programs natively — with a GPU-forward, frosted-glass desktop.**

Amni-Core is written from zero: its own UEFI bootloader, kernel, memory manager, scheduler, drivers, binary loaders, and window system. No Linux, BSD, or NT underneath. It boots straight into a translucent desktop, and its headline capability is **universal binary execution** — real, unmodified `.exe` (Windows PE), ELF (Linux), and Mach-O (macOS) programs run directly on the kernel, with **no virtual machine and no emulator**.

![Amni-Core desktop](screenshots/desktop.jpg)

## What works today

- **Boots on UEFI** to a kernel-native, frosted-glass desktop — real windows, an icon dock, live wallpaper, a taskbar, and built-in apps (terminal, files, settings, …), all rendered by the kernel's own compositor with anti-aliased glass and adjustable translucency.
- **Runs real unmodified binaries** across three ABIs:
  - **Windows (PE / .exe)** — PE loader + base relocation + a growing Win32/UCRT surface. Real apps like `notepad.exe`, `chrome.exe`, and `NordVPN.exe` load and resolve their imports; **NordVPN.exe reaches 0 unresolved imports and executes natively**.
  - **Linux (ELF)** and **macOS (Mach-O)** — native loaders plus syscall/ABI shims.
- **Septidecimal (base-17)** computational encoding runs through the platform.
- **Modern crypto** — ChaCha20-Poly1305 AEAD, large-key SPN ciphers, and an integrity-checked boot chain.

| | |
|:--:|:--:|
| ![Frosted-glass window](screenshots/frosted-window.png) | ![Real binaries executing](screenshots/real-binaries.png) |
| Kernel-rendered frosted-glass window | Real Windows/Linux/macOS binaries executing + live import scan |

## How the binary execution works

Amni-Core doesn't ship a VM, Wine, or WSL. It implements the Windows, Linux, and macOS binary interfaces *itself*: native PE/ELF/Mach-O loaders map the image, apply relocations, and resolve every imported function against the kernel's own implementations of `kernel32` / `user32` / `gdi32` / UCRT (Windows), the Linux syscall table, and the macOS Mach-O + libc surface. x86-64 code runs directly on the CPU — no instruction emulation. A diagnostic `scan` pass logs every still-missing import to serial, so the API surface gets filled in against *real* programs instead of guesses.

## Status & roadmap

Active development. The desktop and native binary execution work today; the API surface is being expanded against real-world software.

| Phase | Focus | Status |
|---|---|---|
| Boot & Desktop | UEFI bring-up, framebuffer compositor, frosted-glass window manager | Working |
| Binary Execution | PE/ELF/Mach-O loaders + Windows/Linux/macOS ABI surface | In progress — real apps loading & running |
| Full Applications | Complete the API surface so browsers, productivity & AI tools, and games run end to end | Next |
| GPU-Native | Move display and the compute pipeline onto the GPU, boot to app layer | Planned |

## Build

`bash scripts/build_efi.sh` produces `build/BOOTX64.EFI`, which boots under QEMU/OVMF or from a UEFI USB stick.


## License

This repository is CC BY-NC 4.0. Free for personal, research, educational, and non-profit use. See [LICENSE](LICENSE). For commercial licensing, contact me through GitHub.

---

*Screenshots are preliminary, captured from real QEMU/OVMF boots. Part of the [Amni-Scient](https://amni-scient.com/amni-core) project family.*
