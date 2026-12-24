# Installing Amni-Core on a UEFI PC

Amni-Core is a single UEFI application. You can boot it from a USB stick or install it next to Windows or Linux on the existing EFI System Partition (ESP) without touching the other systems.

Secure Boot must be off, because the image is unsigned.

## What is in the zip

```
EFI/BOOT/BOOTX64.EFI              removable-media fallback, for USB sticks only
EFI/amni/amnicore.efi             the same image at the Amni-Core vendor path
EFI/amni/skins/amni-os/*.jpg      Amni-OS wallpapers for the Amni-OS skin
EFI/amni/programs/                sample Windows, Linux and Mac programs
docs/INSTALL-EFI.md               this file
```

Amni-Core keeps its settings in `\EFI\amni` next to the image: `keyboard.cfg`, `skin.cfg`, `autorun.txt` and debug reports.

## USB stick

Format the stick as FAT32 and copy the whole `EFI` folder to its root. Pick the stick in the firmware boot menu (usually F12, F11, F10, F8 or Esc).

## Next to Windows or Linux on an existing ESP

Copy only `EFI/amni` into the ESP. Do not copy `EFI/BOOT/BOOTX64.EFI` onto an internal disk: on many PCs that file is the Windows fallback loader, and replacing it can stop Windows from booting.

Firmware does not scan vendor folders by itself, so the ESP needs a boot entry that points at `\EFI\amni\amnicore.efi`. Use one of these.

### From inside Amni-Core

Boot Amni-Core once from a USB stick that also carries `EFI/amni`, or from the firmware's "boot from file" menu, then open the terminal:

```
bootentry          shows whether the Amni-Core entry exists
bootentry add      adds an "Amni-Core" entry and appends it to BootOrder
bootentry first    adds the entry and puts it first in BootOrder
```

The entry points at `\EFI\amni\amnicore.efi` on the volume Amni-Core booted from when that file exists, otherwise at the image that is running. Existing entries are reused, so running it twice does not create duplicates.

### From Linux

Mount the ESP (usually `/boot/efi`), copy `EFI/amni` into it, then, with the ESP on `/dev/nvme0n1` partition 1:

```
sudo efibootmgr --create --disk /dev/nvme0n1 --part 1 --label "Amni-Core" --loader '\EFI\amni\amnicore.efi'
```

Adjust `--disk` and `--part` to your ESP. `efibootmgr` without arguments lists the entries and the boot order.

### From Windows

In an administrator Command Prompt:

```
mountvol S: /S
xcopy /E /I <unzipped>\EFI\amni S:\EFI\amni
bcdedit /copy {bootmgr} /d "Amni-Core"
bcdedit /set {<id printed above>} path \EFI\amni\amnicore.efi
bcdedit /set {fwbootmgr} displayorder {<id>} /addlast
mountvol S: /D
```

### From the UEFI shell

```
fs0:
bcfg boot add 0 fs0:\EFI\amni\amnicore.efi "Amni-Core"
```

Use `map` to find which `fsN:` is the ESP.

## After the first boot

- `kbd` shows the keyboard layout, `kbd azerty`, `kbd qwertz`, `kbd dvorak`, `kbd colemak` or `kbd us` switches and saves it. Settings has the same choice.
- `pointer` shows the pointer speed, `pointer 1` to `pointer 20` changes it (10 is the default).
- `res` lists display modes, the first one is the monitor's native mode.
- `skin amni-os`, `skin next` and `skin default` switch between the Amni-OS skin and the default skin. Settings has the same choice.
- `hid` lists the pointing devices Amni-Core found. Include its output when you report a mouse problem.

## Sample programs

Open the terminal and type one of these:

```
start winctl_gui.exe     64-bit Windows program in its own window
start win32ctl.exe       the same program built for 32-bit Windows
start wintext_gui.exe    text entry
start winclick_gui.exe   click counter
start winpaint_gui.exe   drawing
run hellowin.exe         Windows console program
run winthr.exe           Windows threads, events and locks
run hello.elf            Linux program
run hellomac             Mac program
```

Copy your own programs into `EFI/amni/programs`. Up to twelve Windows programs run side by side, each in its own memory with its own threads. `ps` lists what is running.

## Updates

Amni-Core looks for a new version shortly after the desktop opens and asks before it installs. Choose **Install and restart** and it downloads, checks and saves the new kernel, then restarts into it. **Later** leaves everything as it is. The previous kernel stays at `EFI/amni/previous.efi`. If a new version fails to start twice, the previous one comes back by itself.

Type `update` in the terminal to look right away. Versions before 3.585 have no updater: copy this release over the old files once.
