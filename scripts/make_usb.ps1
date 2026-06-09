<#
.SYNOPSIS
  Write Amni-Core to a USB flash drive as a UEFI-bootable disk.
.DESCRIPTION
  Formats the target removable drive FAT32 and copies the EFI boot tree
  (build\efi_boot\) so the firmware auto-boots \EFI\BOOT\BOOTX64.EFI.
  SAFE BY DEFAULT: refuses fixed/system disks and disks over 128 GB,
  and only previews unless -Force is given.
.EXAMPLE
  # 1. build:              bash scripts/build_all.sh
  # 2. preview (no write): powershell -ExecutionPolicy Bypass -File scripts\make_usb.ps1 -DriveLetter E
  # 3. write it (ERASES):  powershell -ExecutionPolicy Bypass -File scripts\make_usb.ps1 -DriveLetter E -Force
#>
param(
  [Parameter(Mandatory=$true)][string]$DriveLetter,
  [switch]$Force,
  [string]$Source
)
$ErrorActionPreference = 'Stop'
$dl = $DriveLetter.TrimEnd(':').ToUpper()
function Die($m){ Write-Host "ABORT: $m" -ForegroundColor Red; exit 1 }
if(-not $Source){
  $base = Split-Path -Parent $MyInvocation.MyCommand.Path
  $Source = Join-Path $base '..\build\efi_boot'
}

$boot = Join-Path $Source 'EFI\BOOT\BOOTX64.EFI'
if(-not (Test-Path $boot)){ Die "$boot not found. Run 'bash scripts/build_all.sh' first." }

try { $part = Get-Partition -DriveLetter $dl } catch { Die "No volume at ${dl}: . Plug in the USB and pass its letter." }
$disk = Get-Disk -Number $part.DiskNumber
$gb = [math]::Round($disk.Size/1GB,1)

Write-Host "Target ${dl}: -> Disk $($disk.Number) '$($disk.FriendlyName)' $gb GB Bus=$($disk.BusType)" -ForegroundColor Cyan

if($disk.IsSystem -or $disk.IsBoot){ Die "Disk $($disk.Number) is the SYSTEM/BOOT disk. Refusing." }
if(@('USB','SD') -notcontains $disk.BusType){ Die "Disk $($disk.Number) bus is '$($disk.BusType)', not USB/SD. Refusing." }
if($disk.Size -gt 128GB){ Die "Disk is $gb GB (over 128 GB). Too large to be a normal flash drive. Refusing as a safety check." }

$files = Get-ChildItem $Source -Recurse -File
$bytes = ($files | Measure-Object Length -Sum).Sum
Write-Host "Source : $Source  ($bytes bytes, $($files.Count) files)"

if(-not $Force){
  Write-Host ""
  Write-Host "PREVIEW ONLY - nothing written. With -Force this would:" -ForegroundColor Yellow
  Write-Host "  1) FORMAT ${dl}: as FAT32 (label AMNI-CORE) - ERASES ALL DATA on disk $($disk.Number)"
  Write-Host "  2) copy the EFI boot tree to ${dl}:\"
  Write-Host "Re-run with -Force to do it." -ForegroundColor Yellow
  exit 0
}

Write-Host "FORMATTING ${dl}: FAT32 (erasing all data)..." -ForegroundColor Yellow
Format-Volume -DriveLetter $dl -FileSystem FAT32 -NewFileSystemLabel 'AMNI-CORE' -Force -Confirm:$false | Out-Null
Write-Host "Copying EFI tree..."
Copy-Item -Path (Join-Path $Source '*') -Destination "${dl}:\" -Recurse -Force
$copied = Get-ChildItem "${dl}:\EFI\BOOT\BOOTX64.EFI"
Write-Host "DONE. ${dl}:\EFI\BOOT\BOOTX64.EFI = $($copied.Length) bytes." -ForegroundColor Green
Write-Host "Reboot, open the firmware boot menu (F12/F10/ESC), pick the USB. Disable Secure Boot if it does not appear." -ForegroundColor Green
