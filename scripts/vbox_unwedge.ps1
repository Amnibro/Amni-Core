param()
$ErrorActionPreference='Continue'
Write-Host "=== VBox unwedge ==="
Get-Process | Where-Object { $_.ProcessName -like '*VBox*' -or $_.ProcessName -eq 'VirtualBox' } | ForEach-Object {
  Write-Host " kill $($_.Id) $($_.ProcessName)"
  Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue
}
Start-Sleep 2
$svc='VBoxSDS'
try {
  $s=Get-Service $svc -ErrorAction Stop
  if($s.Status -ne 'Running'){
    Write-Host " starting service $svc (needs Admin if Access Denied)..."
    Start-Service $svc -ErrorAction Stop
    Write-Host " $svc running"
  } else { Write-Host " $svc already running" }
} catch {
  Write-Host " service start failed: $_"
  Write-Host " fallback: start VBoxSDS.exe as user"
  Start-Process "C:\Program Files\Oracle\VirtualBox\VBoxSDS.exe" -WindowStyle Hidden -ErrorAction SilentlyContinue
  Start-Sleep 2
}
$vbm='C:\Program Files\Oracle\VirtualBox\VBoxManage.exe'
$psi=New-Object System.Diagnostics.ProcessStartInfo
$psi.FileName=$vbm
$psi.Arguments='list vms'
$psi.UseShellExecute=$false
$psi.RedirectStandardOutput=$true
$psi.RedirectStandardError=$true
$psi.CreateNoWindow=$true
$pr=New-Object System.Diagnostics.Process
$pr.StartInfo=$psi
[void]$pr.Start()
if(-not $pr.WaitForExit(30000)){
  Write-Host "STILL HUNG: VBoxManage list vms did not finish in 30s"
  Write-Host "Host COM is wedged. Fix: open VirtualBox GUI once, or reboot, or Admin: net start VBoxSDS"
  try{ Stop-Process -Id $pr.Id -Force }catch{}
  exit 2
}
Write-Host "OK exit=$($pr.ExitCode)"
Write-Host $pr.StandardOutput.ReadToEnd()
$err=$pr.StandardError.ReadToEnd(); if($err){ Write-Host "ERR $err" }
Write-Host "VBox COM healthy. Next: .\scripts\vbox_test.ps1 -Secs 200 -Mem 4096 -Out build\vbox_serial_r299.txt"
exit 0
