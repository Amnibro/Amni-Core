<#
.SYNOPSIS
  Boot Amni-Core headless, watch the live serial stream for a marker string,
  and the INSTANT it appears, PAUSE the VM (does not power off) -- so a
  dumpvmcore can be taken against the exact live state, not a guessed later one.
.EXAMPLE
  powershell -File scripts\vbox_pause_at_marker.ps1 -Marker "SPAWN-KILL" -MaxSecs 240
#>
param([string]$Marker="SPAWN-KILL",[string]$VM="Amni-Core",[int]$Mem=6144,[int]$MaxSecs=240,[string]$SerialOut="$PSScriptRoot\..\build\vbox_pause_serial.txt")
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$vbm="C:\Program Files\Oracle\VirtualBox\VBoxManage.exe"
if(-not (Test-Path $vbm)){ Write-Host "no VBoxManage"; exit 1 }
& $vbm controlvm $VM poweroff 2>$null | Out-Null; Start-Sleep -Seconds 2
& $vbm modifyvm $VM --uart1 0x3F8 4 --uartmode1 tcpserver 55600 2>$null | Out-Null
& $vbm modifyvm $VM --memory $Mem 2>$null | Out-Null
Write-Host "Booting headless, watching for marker: '$Marker' (max ${MaxSecs}s)..."
& $vbm startvm $VM --type headless 2>$null | Out-Null
$sc=$null; foreach($t in 1..40){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55600); break }catch{ Start-Sleep -Milliseconds 500 } }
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
  Write-Host "marker seen -- PAUSING (VM stays paused, not powered off)..."
  & $vbm controlvm $VM pause 2>$null | Out-Null
} else {
  Write-Host "marker NOT seen within ${MaxSecs}s -- powering off."
  & $vbm controlvm $VM poweroff 2>$null | Out-Null
}
Write-Host "marker found: $found"
