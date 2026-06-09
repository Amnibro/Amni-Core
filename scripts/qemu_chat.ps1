<#
.SYNOPSIS
  Launch Amni-Core in QEMU (visible window + keyboard) with COM1 wired to a TCP
  server on 127.0.0.1:55590.  This is the "Claude can type INTO Amni-Core" mode:
  while this runs, Claude (or you) can send shell commands over the serial line
  with scripts\qsend.ps1 and read the OS's replies -- a true two-way channel.
.NOTES
  the maintainer still drives the on-screen window with the keyboard normally.
  Build first if you changed source:  bash scripts/build_all.sh
#>
param([int]$Port=55590)
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu=@("C:\Program Files\qemu\qemu-system-x86_64.exe") | Where-Object {Test-Path $_} | Select-Object -First 1
if(-not $qemu){ Write-Host "QEMU not found." -ForegroundColor Red; exit 1 }
if(-not (Test-Path "$root\build\efi_boot\EFI\BOOT\BOOTX64.EFI")){ Write-Host "Run: bash scripts/build_all.sh" -ForegroundColor Red; exit 1 }
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd"   "$root\build\efi_vars.fd" -Force
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
$a=@(
 '-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=fat:rw:$root\build\efi_boot,format=raw",
 '-m','2048','-vga','std','-device','qemu-xhci,id=mc','-device','usb-mouse,bus=mc.0','-device','usb-kbd,bus=mc.0',
 '-serial',"tcp:127.0.0.1:$Port,server,nowait",
 '-name','Amni-Core (QEMU chat)')
Write-Host "Amni-Core launching. COM1 <-> TCP 127.0.0.1:$Port (two-way)." -ForegroundColor Green
Write-Host "Claude can now drive it:  scripts\qsend.ps1 'help'   (sends + reads reply)" -ForegroundColor Cyan
& $qemu @a