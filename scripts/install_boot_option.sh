#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DRY_RUN=0
UNINSTALL=0
for arg in "$@"; do
  case "$arg" in
    --dry-run) DRY_RUN=1 ;;
    --uninstall) UNINSTALL=1 ;;
    *) echo "Usage: sudo $0 [--dry-run] [--uninstall]"; exit 1 ;;
  esac
done
run_cmd() {
  if [ "$DRY_RUN" -eq 1 ]; then
    echo "[dry-run] $*"
  else
    "$@"
  fi
}
if [ "$DRY_RUN" -eq 0 ] && [ "$(id -u)" -ne 0 ]; then
  echo "Please run with sudo: sudo $0"
  exit 1
fi
if [ "$UNINSTALL" -eq 1 ]; then
  echo "Removing Amni-Core boot option and login session..."
  run_cmd rm -f /etc/grub.d/42_amni_core
  run_cmd rm -rf /boot/efi/EFI/AmniCore
  run_cmd rm -f /usr/share/wayland-sessions/amni-core.desktop
  run_cmd rm -f /usr/share/xsessions/amni-core.desktop
  run_cmd rm -f /usr/local/bin/amni-core-session /usr/local/bin/amni-core-desktop \
                /usr/local/bin/amni_hw_bridge /usr/local/bin/amni_steam_bridge \
                /usr/local/bin/amni_agent_bridge
  if command -v grub-mkconfig >/dev/null 2>&1; then
    run_cmd grub-mkconfig -o /boot/grub/grub.cfg
  fi
  echo "Amni-Core boot option & session cleanly removed."
  exit 0
fi
for f in \
  "$ROOT/build/BOOTX64.EFI" \
  "$ROOT/build/amni-core-desktop" \
  "$ROOT/build/amni_hw_bridge" \
  "$ROOT/build/amni_steam_bridge" \
  "$ROOT/build/amni_agent_bridge"; do
  if [ ! -f "$f" ]; then
    echo "Missing build artifact: $f"
    echo "Build first with: make hybrid && bash scripts/build_efi.sh"
    exit 1
  fi
done
echo "==> 1/3 Installing Amni-Core Hybrid Dev binaries & SDDM login sessions..."
run_cmd install -Dm755 "$ROOT/build/amni-core-desktop" /usr/local/bin/amni-core-desktop
run_cmd install -Dm755 "$ROOT/build/amni_hw_bridge" /usr/local/bin/amni_hw_bridge
run_cmd install -Dm755 "$ROOT/build/amni_steam_bridge" /usr/local/bin/amni_steam_bridge
run_cmd install -Dm755 "$ROOT/build/amni_agent_bridge" /usr/local/bin/amni_agent_bridge
run_cmd install -Dm755 "$ROOT/scripts/amni-core-session" /usr/local/bin/amni-core-session
run_cmd install -Dm644 "$ROOT/packaging/amni-core-wayland.desktop" /usr/share/wayland-sessions/amni-core.desktop
run_cmd install -Dm644 "$ROOT/packaging/amni-core.desktop" /usr/share/xsessions/amni-core.desktop
echo "==> 2/3 Installing Bare-Metal UEFI BOOTX64.EFI to ESP (/boot/efi/EFI/AmniCore/BOOTX64.EFI)..."
run_cmd install -Dm644 "$ROOT/build/BOOTX64.EFI" /boot/efi/EFI/AmniCore/BOOTX64.EFI
if command -v sbsign >/dev/null 2>&1 && [ -f /etc/refind.d/keys/refind_local.key ] && [ -f /etc/refind.d/keys/refind_local.crt ]; then
  echo "    Signing BOOTX64.EFI with local MOK key for Secure Boot..."
  run_cmd sbsign --key /etc/refind.d/keys/refind_local.key --cert /etc/refind.d/keys/refind_local.crt \
    --output /boot/efi/EFI/AmniCore/BOOTX64.EFI /boot/efi/EFI/AmniCore/BOOTX64.EFI
fi
echo "==> 3/3 Adding GRUB menu entry (/etc/grub.d/42_amni_core) & refreshing grub.cfg..."
run_cmd install -Dm755 "$ROOT/packaging/42_amni_core" /etc/grub.d/42_amni_core
if command -v grub-mkconfig >/dev/null 2>&1; then
  run_cmd grub-mkconfig -o /boot/grub/grub.cfg
fi
echo ""
echo "DONE! Two ways to boot & develop inside Amni-Core:"
echo "  1. Login screen (SDDM): select 'Amni-Core Desktop (Wayland Dev)' -> full Hybrid Desktop"
echo "     with Antigravity (F9), Grok Bot (F10), Claude Code (F11), Dev Terminal (F12), and Steam."
echo "  2. GRUB Boot Menu: select 'Amni-Core (Bare-Metal Helium UEFI — PQE)' -> direct bare-metal boot."
