param([int]$Secs=300,[int]$Mem=4096)
$ErrorActionPreference="Continue"
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Seconds 1
python "$root\scripts\make_efi_disk.py" | Out-Null
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
$Out="$root\build\qemu_serial_r319.txt"
if(Test-Path $Out){Remove-Item $Out -Force}
$img="$root\build\amni_efi.img"
$a=@("-drive","if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 "-drive","if=pflash,format=raw,file=$root\build\efi_vars.fd",
 "-drive","file=$img,format=raw,if=ide",
 "-m","$Mem","-vga","std","-display","none",
 "-serial","tcp:127.0.0.1:55680,server,nowait","-no-reboot")
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
Write-Host "qemu pid=$($p.Id)"
$sc=$null
foreach($t in 1..60){ try{ $sc=New-Object System.Net.Sockets.TcpClient("127.0.0.1",55680); Write-Host "serial TCP ok ($t)"; break }catch{ Start-Sleep -Milliseconds 400 } }
$buf=New-Object System.Text.StringBuilder
function Drain([int]$ms){ if(-not $sc){return}; $ss=$sc.GetStream(); $ss.ReadTimeout=200; $e=(Get-Date).AddMilliseconds($ms); $tb=New-Object byte[] 16384; while((Get-Date) -lt $e){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$buf.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{} } }
function Send([string]$cmd){ if(-not $sc){return}; $ss=$sc.GetStream(); foreach($ch in ($cmd+"`r").ToCharArray()){ $b=[Text.Encoding]::ASCII.GetBytes([string]$ch); $ss.Write($b,0,$b.Length); $ss.Flush(); Start-Sleep -Milliseconds 80 } }
if($sc){
  $end=(Get-Date).AddSeconds($Secs)
  $sent=0
  while((Get-Date) -lt $end){
    Drain 800
    $s=$buf.ToString()
    if(-not $sent -and ($s -match "AUTORUN|term>|ready|Amni")){
      Start-Sleep -Seconds 2; Drain 500
      Send "wine-test"
      $sent=1
      Write-Host "sent wine-test at $($buf.Length) bytes"
    }
    if($s -match "R319-FNR|set_event|R318-NLS-KEEP|R316-UD-SKIP"){ Write-Host "marker len=$($buf.Length)" }
    if($s -match "set_event"){ Write-Host "SET_EVENT!"; break }
  }
  Drain 500
  $sc.Close()
}
($buf.ToString() -replace "`e\[[0-9;=]*[A-Za-z]","") | Out-File -FilePath $Out -Encoding utf8
if(-not $p.HasExited){ Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue }
Write-Host "serial $($buf.Length) -> $Out"
