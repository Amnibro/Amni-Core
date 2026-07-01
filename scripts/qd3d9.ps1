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
 '-serial','tcp:127.0.0.1:55870,server,nowait','-no-reboot')
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
$sc=$null; foreach($t in 1..30){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55870); break }catch{ Start-Sleep -Milliseconds 500 } }
if(-not $sc){ Write-Host 'no boot'; Stop-Process -Id $p.Id -Force; exit 1 }
$ss=$sc.GetStream(); $ss.ReadTimeout=300; $sb=New-Object Text.StringBuilder; $tb=New-Object byte[] 8192
function Drain([int]$ms){ $e=(Get-Date).AddMilliseconds($ms); while((Get-Date) -lt $e){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$sb.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{} } }
$bd=(Get-Date).AddSeconds(40); while((Get-Date) -lt $bd){ Drain 700; if($sb.ToString() -match 'D3D9-TEST: done'){break} }
Drain 1500
$sc.Close(); Stop-Process -Id $p.Id -Force -EA SilentlyContinue
$txt=$sb.ToString() -replace "`e\[[0-9;]*m",""
[IO.File]::WriteAllText("$root\build\d3d9_serial.txt",$txt)
Write-Host "--- D3D9-TEST serial ---"
($txt -split "`n" | ForEach-Object { $_.TrimEnd("`r") } | Where-Object { $_ -match 'D3D9-TEST|DKMT|QAI|UMD|ADAPTER|FMT|fault|FAULT' }) | ForEach-Object { Write-Host $_ }
Write-Host "--- result ---" -ForegroundColor Cyan
$fault=($txt -match 'FAULTED|#GP|#PF')
Write-Host ("faulted={0}" -f $fault) -ForegroundColor Cyan
