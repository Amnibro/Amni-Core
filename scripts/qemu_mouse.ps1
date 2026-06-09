<#
.SYNOPSIS
  Launch Amni-Core in QEMU for MOUSE debugging, with a selectable USB controller
  and pointer device, a visible window (use your REAL mouse), and the serial
  console logged to build\qmouse.log so Claude can read what the OS sees.
.HOW TO USE
  1. powershell -ExecutionPolicy Bypass -File scripts\qemu_mouse.ps1            (xHCI + tablet, default)
     or  ... scripts\qemu_mouse.ps1 -Ctrl xhci -Dev mouse                       (xHCI + relative mouse)
     or  ... scripts\qemu_mouse.ps1 -Ctrl uhci -Dev tablet                      (old USB1.1 + tablet)
  2. In the Amni-Core terminal, type:   mousedebug      (turns on per-event serial logging)
  3. MOVE the mouse a bit, then LEFT-CLICK and RIGHT-CLICK a few times.
  4. Close QEMU (or leave it), tell Claude "read the mouse log".
     Claude reads build\qmouse.log and looks for:
       AOK x=.. y=.. ab=NN   <- AbsolutePointer fired; ab != 00 means BUTTONS ARRIVE
       POK dx=.. L=.. R=..    <- SimplePointer (relative mouse) fired, with buttons
       MH ah=.. amax=NN ..    <- summary; amax = highest button bits ever seen
.PARAMETER Ctrl  xhci (USB3, default) | uhci (USB1.1) | ehci (USB2)
.PARAMETER Dev   tablet (absolute, default) | mouse (relative)
#>
param([ValidateSet('xhci','uhci','ehci')][string]$Ctrl='xhci',
      [ValidateSet('tablet','mouse')][string]$Dev='mouse')
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu=@("C:\Program Files\qemu\qemu-system-x86_64.exe") | Where-Object {Test-Path $_} | Select-Object -First 1
if(-not $qemu){ Write-Host "QEMU not found." -ForegroundColor Red; exit 1 }
if(-not (Test-Path "$root\build\efi_boot\EFI\BOOT\BOOTX64.EFI")){ Write-Host "Run: bash scripts/build_all.sh" -ForegroundColor Red; exit 1 }
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd"   "$root\build\efi_vars.fd" -Force
$log="$root\build\qmouse.log"; if(Test-Path $log){ Remove-Item $log -Force }
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
$ctrlArg = switch($Ctrl){ 'xhci'{@('-device','qemu-xhci,id=mc')} 'ehci'{@('-device','usb-ehci,id=mc')} 'uhci'{@('-device','piix3-usb-uhci,id=mc')} }
$bus = 'mc.0'
$a=@(
 '-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=fat:rw:$root\build\efi_boot,format=raw",
 '-m','2048','-vga','std') + $ctrlArg + @(
 '-device',"usb-$Dev,bus=$bus",
 '-device',"usb-kbd,bus=$bus",
 '-serial',"file:$log",
 '-name',"Amni-Core mouse-test ($Ctrl/$Dev)")
Write-Host "==================================================================" -ForegroundColor Green
Write-Host " Amni-Core mouse test:  controller=$Ctrl  device=$Dev" -ForegroundColor Green
Write-Host " In the terminal type 'mousedebug', then move + click your mouse." -ForegroundColor Cyan
Write-Host " Then tell Claude 'read the mouse log' (build\qmouse.log)." -ForegroundColor Cyan
Write-Host "==================================================================" -ForegroundColor Green
& $qemu @a