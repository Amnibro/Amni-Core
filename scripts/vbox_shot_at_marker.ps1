<#
.SYNOPSIS
  Boot Amni-Core headless, watch the live serial stream for a marker string,
  and the INSTANT it appears, pause the VM and take a screenshot -- so the
  capture is timed against a real event instead of a guessed wall-clock delay.
.EXAMPLE
  powershell -File scripts\vbox_shot_at_marker.ps1 -Marker "WIN-GUI CreateWindow" -Out build\marker_shot.png -MaxSecs 240
#>
param([string]$Marker="WIN-GUI CreateWindow",[string]$Out="$PSScriptRoot\..\build\marker_shot.png",[string]$VM="Amni-Core",[int]$Mem=6144,[int]$MaxSecs=240,[string]$SerialOut="$PSScriptRoot\..\build\vbox_marker_serial.txt")
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$vbm="C:\Program Files\Oracle\VirtualBox\VBoxManage.exe"
$img="$root\build\amni_efi.img"
$vdi="$root\build\amni_efi.vdi"
if(-not (Test-Path $vbm)){ Write-Host "no VBoxManage"; exit 1 }
& $vbm controlvm $VM poweroff 2>$null | Out-Null; Start-Sleep -Seconds 2
Write-Host "[1/6] packaging disk image (make_efi_disk.py)..."
& python "$root\scripts\make_efi_disk.py" | Out-Null
Write-Host "[2/6] detaching old disk + removing old VDI..."
& $vbm storageattach $VM --storagectl "SATA" --port 0 --device 0 --type hdd --medium none 2>$null | Out-Null
& $vbm closemedium disk "$vdi" --delete 2>$null | Out-Null
if(Test-Path $vdi){ Remove-Item $vdi -Force -ErrorAction SilentlyContinue }
Write-Host "[3/6] convertfromraw -> VDI + attach..."
& $vbm convertfromraw "$img" "$vdi" --format VDI | Out-Null
& $vbm storageattach $VM --storagectl "SATA" --port 0 --device 0 --type hdd --medium "$vdi" 2>$null | Out-Null
Write-Host "[4/6] routing COM1 -> tcpserver 55650 ..."
if(Test-Path $SerialOut){ Remove-Item $SerialOut -Force }
& $vbm modifyvm $VM --uart1 0x3F8 4 --uartmode1 tcpserver 55650 2>$null | Out-Null
& $vbm modifyvm $VM --memory $Mem 2>$null | Out-Null
Write-Host "[5/6] booting headless, watching for marker: '$Marker' (max ${MaxSecs}s)..."
& $vbm startvm $VM --type headless 2>$null | Out-Null
$sc=$null; foreach($t in 1..40){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55650); break }catch{ Start-Sleep -Milliseconds 500 } }
$buf=New-Object System.Text.StringBuilder
$found=$false
if($sc){
  $ss=$sc.GetStream(); $ss.ReadTimeout=300; $end=(Get-Date).AddSeconds($MaxSecs); $tb=New-Object byte[] 8192
  while((Get-Date) -lt $end){
    try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$buf.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{}
    if($buf.ToString().Contains($Marker)){ $found=$true; break }
  }
  $sc.Close()
} else { Write-Host "WARN: no serial TCP connect" }
($buf.ToString() -replace "`e\[[0-9;=]*[A-Za-z]","") | Out-File -FilePath $SerialOut -Encoding utf8
if($found){
  Write-Host "[6/6] marker seen -- pausing + screenshotting immediately..."
  & $vbm controlvm $VM pause 2>$null | Out-Null
  & $vbm controlvm $VM screenshotpng "$Out" 2>$null | Out-Null
  & $vbm controlvm $VM poweroff 2>$null | Out-Null
} else {
  Write-Host "[6/6] marker NOT seen within ${MaxSecs}s -- screenshotting current state anyway..."
  & $vbm controlvm $VM screenshotpng "$Out" 2>$null | Out-Null
  & $vbm controlvm $VM poweroff 2>$null | Out-Null
}
Start-Sleep -Seconds 3
$run=(& $vbm list runningvms 2>$null | Select-String $VM)
Write-Host "POST running count: $(@($run).Count)"
Write-Host "marker found: $found"
$sz=0; if(Test-Path $Out){ $sz=(Get-Item $Out).Length }
Write-Host "screenshot: $sz bytes -> $Out"
