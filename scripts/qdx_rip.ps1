$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Seconds 1
$a=@('-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=fat:rw:$root\build\efi_boot,format=raw",
 '-cpu','max','-m','4096','-vga','std','-display','none',
 '-serial','tcp:127.0.0.1:55871,server,nowait','-qmp','tcp:127.0.0.1:55872,server,nowait','-no-reboot')
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
$sc=$null; foreach($t in 1..30){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55871); break }catch{ Start-Sleep -Milliseconds 500 } }
if(-not $sc){ Write-Host 'no boot'; Stop-Process -Id $p.Id -Force; exit 1 }
$ss=$sc.GetStream(); $ss.ReadTimeout=300; $sb=New-Object Text.StringBuilder; $tb=New-Object byte[] 8192
function Drain([int]$ms){ $e=(Get-Date).AddMilliseconds($ms); while((Get-Date) -lt $e){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$sb.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{} } }
# QMP connect
$qc=$null; foreach($t in 1..30){ try{ $qc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55872); break }catch{ Start-Sleep -Milliseconds 500 } }
$qs=$qc.GetStream(); $qs.ReadTimeout=1500; $qbuf=New-Object byte[] 16384
function QmpSend([string]$json){ $b=[Text.Encoding]::ASCII.GetBytes($json+"`r`n"); $qs.Write($b,0,$b.Length); Start-Sleep -Milliseconds 250; $sbq=''; try{ $n=$qs.Read($qbuf,0,$qbuf.Length); if($n -gt 0){$sbq=[Text.Encoding]::ASCII.GetString($qbuf,0,$n)} }catch{}; return $sbq }
[void](QmpSend '{"execute":"qmp_capabilities"}')
# wait for the stall marker, then a moment of silence
$bd=(Get-Date).AddSeconds(90); $seen=$false
while((Get-Date) -lt $bd){ Drain 700; if($sb.ToString() -match 'PRIV vt\[9\]'){ $seen=$true; break } }
Drain 4000
Write-Host ("stall-marker seen: {0}" -f $seen)
# RIP sample loop
Write-Host "=== RIP samples (spin location) ==="
for($i=0;$i -lt 8;$i++){
  $r=QmpSend '{"execute":"human-monitor-command","arguments":{"command-line":"info registers"}}'
  $rip = ([regex]::Match($r,'RIP=([0-9a-fA-F]{16})')).Groups[1].Value
  $rsp = ([regex]::Match($r,'RSP=([0-9a-fA-F]{16})')).Groups[1].Value
  Write-Host ("RIP={0}  RSP={1}" -f $rip,$rsp)
  Start-Sleep -Milliseconds 600
}
$qc.Close(); $sc.Close(); Stop-Process -Id $p.Id -Force -EA SilentlyContinue
$txt=$sb.ToString() -replace "`e\[[0-9;]*m",""
[IO.File]::WriteAllText("$root\build\dx_serial.txt",$txt)
$base=([regex]::Match($txt,'d3d11 load_base=0x([0-9A-Fa-f]+)')).Groups[1].Value
$wb=([regex]::Match($txt,'OpenAdapter10_2=0x([0-9A-Fa-f]+)')).Groups[1].Value
Write-Host ("d3d11 base={0}  warp OpenAdapter10_2={1}" -f $base,$wb)
