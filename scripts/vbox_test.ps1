param([int]$Secs=180,[string]$Out="$PSScriptRoot\..\build\vbox_serial.txt",[string]$VM="Amni-Core",[int]$Mem=4096)
# round 200: moved off port 55600 (used consistently across this whole family of scripts) to 55650 --
# an unrelated, long-running external process on this host held a stale CloseWait socket on 55600,
# causing VBox's own DrvTCP to fail with VERR_ACCESS_DENIED on every boot attempt. Same fix applied
# consistently to qshot.ps1/qshot_net.ps1/qshot_serial.ps1/vbox_pause_at_marker.ps1/vbox_shot_at_marker.ps1.
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$vbm="C:\Program Files\Oracle\VirtualBox\VBoxManage.exe"
$img="$root\build\amni_efi.img"
$vdi="$root\build\amni_efi.vdi"
if(-not (Test-Path $vbm)){ Write-Host "no VBoxManage"; exit 1 }
& $vbm controlvm $VM poweroff 2>$null | Out-Null; Start-Sleep -Seconds 2
& $vbm discardstate $VM 2>$null | Out-Null
# round 256: an external kill of THIS script mid-boot can leave the VM in an "aborted-saved" state
# (VBoxManage showvminfo shows VMState="aborted-saved", not "poweroff" -- `list runningvms` does NOT
# catch this, since the VM isn't technically "running"). Restoring from that stale saved-state file
# then fails immediately every subsequent run ("Power up failed", VBox.log), producing a deterministic
# empty capture ("WARN: no serial TCP connect") that looks like a timing/port/RAM issue but isn't --
# discardstate here proactively clears it before every run, regardless of what state the VM was left in.
Write-Host "[1/6] packaging disk image (make_efi_disk.py)..."
& python "$root\scripts\make_efi_disk.py" | Out-Null
Write-Host "[2/6] detaching old disk + removing old VDI..."
& $vbm storageattach $VM --storagectl "SATA" --port 0 --device 0 --type hdd --medium none 2>$null | Out-Null
& $vbm closemedium disk "$vdi" --delete 2>$null | Out-Null
if(Test-Path $vdi){ Remove-Item $vdi -Force -ErrorAction SilentlyContinue }
Write-Host "[3/6] convertfromraw -> VDI + attach..."
& $vbm convertfromraw "$img" "$vdi" --format VDI | Out-Null
& $vbm storageattach $VM --storagectl "SATA" --port 0 --device 0 --type hdd --medium "$vdi" 2>$null | Out-Null
Write-Host "[4/6] routing COM1 -> tcpserver 55660 ..."
if(Test-Path $Out){ Remove-Item $Out -Force }
& $vbm modifyvm $VM --uart1 0x3F8 4 --uartmode1 tcpserver 55660 2>$null | Out-Null
& $vbm modifyvm $VM --memory $Mem 2>$null | Out-Null
Write-Host "[5/6] booting headless + capturing serial for $Secs s..."
$sv=& $vbm startvm $VM --type headless 2>&1; if($LASTEXITCODE -ne 0){ Write-Host "startvm: $sv" }
$sc=$null; foreach($t in 1..60){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55660); Write-Host "serial TCP ok ($t)"; break }catch{ Start-Sleep -Milliseconds 500 } }
$buf=New-Object System.Text.StringBuilder
if($sc){ $ss=$sc.GetStream(); $ss.ReadTimeout=300; $end=(Get-Date).AddSeconds($Secs); $tb=New-Object byte[] 8192
  while((Get-Date) -lt $end){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$buf.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{} }
  $sc.Close() } else { Write-Host "WARN: no serial TCP connect" }
($buf.ToString() -replace "`e\[[0-9;=]*[A-Za-z]","") | Out-File -FilePath $Out -Encoding utf8
& $vbm controlvm $VM screenshotpng "$root\build\vbox_shot.png" 2>$null | Out-Null
Write-Host "[6/6] powering off (no-leak)..."
& $vbm controlvm $VM poweroff 2>$null | Out-Null; Start-Sleep -Seconds 3
$run=(& $vbm list runningvms 2>$null | Select-String $VM)
Write-Host "POST running count: $(@($run).Count)"
$sz=0; if(Test-Path $Out){ $sz=(Get-Item $Out).Length }
Write-Host "serial captured: $sz bytes -> $Out"
