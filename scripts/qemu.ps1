<#
.SYNOPSIS
  Launch Amni-Core in QEMU with a visible window + keyboard, and mirror the
  terminal to build\qserial.log -- that log is a live transcript Claude can read.
.HOW TO CHAT WITH CLAUDE FROM INSIDE AMNI-CORE
  1. Run this script.  A QEMU window opens and boots Amni-Core.
  2. A terminal is already open (autorun).  Drive everything with the KEYBOARD.
  3. To send Claude a message, type:   echo <your message to claude>
     e.g.   echo the calculator works but the clock is wrong
  4. Tell Claude "read the serial" -- Claude reads build\qserial.log and replies.
  Everything you see on screen also lands in that log, so Claude sees your whole
  session: commands, output, and your echo messages.
.NOTES
  Mouse now works: Amni-Core drives the USB boot-mouse directly (qemu-xhci +
  usb-mouse). Click inside the window to capture the cursor; Ctrl+Alt+G releases
  it. Keyboard also drives everything (F1-F8 open apps).
  Build first if you changed source:  bash scripts/build_all.sh
#>
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu=@("C:\Program Files\qemu\qemu-system-x86_64.exe") | Where-Object {Test-Path $_} | Select-Object -First 1
if(-not $qemu){ Write-Host "QEMU not found. winget install SoftwareFreedomConservancy.QEMU" -ForegroundColor Red; exit 1 }
if(-not (Test-Path "$root\build\efi_boot\EFI\BOOT\BOOTX64.EFI")){ Write-Host "Run: bash scripts/build_all.sh" -ForegroundColor Red; exit 1 }
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd"   "$root\build\efi_vars.fd" -Force
$serial="$root\build\qserial.log"; if(Test-Path $serial){ Remove-Item $serial -Force }
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
$a=@(
 '-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=fat:rw:$root\build\efi_boot,format=raw",
 '-m','2048','-vga','std','-device','qemu-xhci,id=mc','-device','usb-mouse,bus=mc.0','-device','usb-kbd,bus=mc.0',
 '-serial',"file:$serial",
 '-name','Amni-Core (QEMU)')
Write-Host "==================================================================" -ForegroundColor Green
Write-Host " Amni-Core booting in QEMU." -ForegroundColor Green
Write-Host " Drive it with the KEYBOARD (F1-F8 open apps, a terminal is open)." -ForegroundColor Green
Write-Host " To message Claude:  type  echo <your message>  then tell Claude" -ForegroundColor Cyan
Write-Host " 'read the serial'.  Claude reads build\qserial.log." -ForegroundColor Cyan
Write-Host "==================================================================" -ForegroundColor Green
& $qemu @a