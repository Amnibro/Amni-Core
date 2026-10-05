param([int]$Mem=4096,[int]$Secs=200,[string]$Out="")
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$vbm="C:\Program Files\Oracle\VirtualBox\VBoxManage.exe"
$VM="Amni-Core"
if(-not $Out){ $Out="$root\build\vbox_serial.txt" }
Write-Host "=== VBox recover + wine test ==="
Get-Process VBoxManage -EA SilentlyContinue | Stop-Process -Force -EA SilentlyContinue
Start-Sleep 1
Write-Host "[1] ensure VBoxSDS (may need Admin)..."
try { Start-Service VBoxSDS -EA Stop; Write-Host "  VBoxSDS running" } catch { Write-Host "  VBoxSDS not started (ok if GUI/VBoxSVC works): $_" }
Write-Host "[2] poweroff/discard..."
& $vbm controlvm $VM poweroff 2>$null
Start-Sleep 2
& $vbm discardstate $VM 2>$null
Write-Host "[3] rebuild disk from amni_efi.img (must contain current BOOTX64)..."
$img="$root\build\amni_efi.img"; $vdi="$root\build\amni_efi.vdi"
if(-not (Test-Path $img)){ Write-Host "missing $img - run make_efi_disk or in-place patch first"; exit 1 }
& $vbm storageattach $VM --storagectl SATA --port 0 --device 0 --type hdd --medium none 2>$null
& $vbm closemedium disk $vdi --delete 2>$null
if(Test-Path $vdi){ Remove-Item $vdi -Force -EA SilentlyContinue }
& $vbm convertfromraw $img $vdi --format VDI
& $vbm storageattach $VM --storagectl SATA --port 0 --device 0 --type hdd --medium $vdi
& $vbm modifyvm $VM --memory $Mem
& $vbm modifyvm $VM --uart1 0x3F8 4 --uartmode1 tcpserver 55660
Write-Host "[4] hand off to vbox_test.ps1 ..."
powershell -NoProfile -File "$root\scripts\vbox_test.ps1" -Secs $Secs -Mem $Mem -Out $Out
Write-Host "done serial=$Out shot=$root\build\vbox_shot.png"
