<#
.SYNOPSIS
  Rebuild Amni-Core, repackage the VirtualBox disk, and (re)launch the VM.
  One command to test interactively with a working mouse (EFI64 + USB Tablet).
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\vbox.ps1
#>
param([string]$VM = "Amni-Core")
# Continue, not Stop: VBoxManage writes benign messages (e.g. "not currently
# running") to stderr which PS 5.1 would otherwise treat as terminating errors.
$ErrorActionPreference = 'Continue'
$root = (Resolve-Path "$PSScriptRoot\..").Path
$vbm  = "C:\Program Files\Oracle\VirtualBox\VBoxManage.exe"
$img  = "$root\build\amni_efi.img"
$vdi  = "$root\build\amni_efi.vdi"
if(-not (Test-Path $vbm)){ Write-Host "VirtualBox not found at $vbm" -ForegroundColor Red; exit 1 }

Write-Host "[1/5] Building OS + guests (bash scripts/build_all.sh)..." -ForegroundColor Cyan
& bash scripts/build_all.sh *> $null
Write-Host "[2/5] Packaging FAT16 disk image..."
& python scripts/make_efi_disk.py | Out-Null
Write-Host "[3/5] Powering off VM (if running) + detaching old disk..."
& $vbm controlvm $VM poweroff 2>$null; Start-Sleep -Seconds 2
& $vbm storageattach $VM --storagectl "SATA" --port 0 --device 0 --type hdd --medium none 2>$null
& $vbm closemedium disk "$vdi" --delete 2>$null
if(Test-Path $vdi){ Remove-Item $vdi -Force -ErrorAction SilentlyContinue }
Write-Host "[4/5] Converting fresh image -> VDI + attaching..."
& $vbm convertfromraw "$img" "$vdi" --format VDI | Out-Null
& $vbm storageattach $VM --storagectl "SATA" --port 0 --device 0 --type hdd --medium "$vdi"
Write-Host "[5/5] Launching VM..." -ForegroundColor Green
& $vbm setextradata $VM VBoxInternal2/EfiGraphicsResolution 1280x720 2>$null
& $vbm startvm $VM --type gui
Write-Host "Launched. Mouse is a USB tablet (moves freely). F1 opens a terminal." -ForegroundColor Green
