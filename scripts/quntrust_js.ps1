param([int]$Port=8443,[string]$Out='build/jsuntrust.png')
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Get-Process python -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Seconds 1
$srv=Start-Process "python" -WorkingDirectory $root -ArgumentList @("scripts/tls_echo_server.py","$Port","build/untrusted/untrusted.crt","build/untrusted/untrusted.key") -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 1
$png=Join-Path $root $Out; if(Test-Path $png){Remove-Item -LiteralPath $png -Force}
$a=@('-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=fat:rw:$root\build\efi_boot,format=raw",
 '-m','1024','-vga','std','-display','none',
 '-netdev','user,id=n0','-device','e1000,netdev=n0',
 '-serial','tcp:127.0.0.1:55596,server,nowait','-qmp','tcp:127.0.0.1:55601,server,nowait','-no-reboot')
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
$sc=$null; foreach($t in 1..30){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55596); break }catch{ Start-Sleep -Milliseconds 500 } }
if(-not $sc){ Write-Host 'no boot'; Stop-Process -Id $p.Id -Force; if($srv){Stop-Process -Id $srv.Id -Force -EA SilentlyContinue}; exit 1 }
$ss=$sc.GetStream(); $ss.ReadTimeout=300; $sb=New-Object Text.StringBuilder; $tb=New-Object byte[] 8192
function Drain([int]$ms){ $e=(Get-Date).AddMilliseconds($ms); while((Get-Date) -lt $e){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$sb.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{} } }
function Send([string]$cmd){ foreach($ch in ($cmd+"`r").ToCharArray()){ $b=[Text.Encoding]::ASCII.GetBytes([string]$ch); $ss.Write($b,0,$b.Length); $ss.Flush(); Start-Sleep -Milliseconds 115 } }
$bd=(Get-Date).AddSeconds(25); while((Get-Date) -lt $bd){ Drain 700; if($sb.ToString() -match 'AUTORUN: done'){break} }
Start-Sleep -Milliseconds 800; Drain 600
Send "linux qjs -m jsuntrust.js"; Drain 40000
$qc=$null; foreach($t in 1..20){ try{ $qc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55601); break }catch{ Start-Sleep -Milliseconds 300 } }
if($qc){ $qs=$qc.GetStream(); $qw=New-Object IO.StreamWriter($qs); $qw.AutoFlush=$true; $qr=New-Object IO.StreamReader($qs)
 Start-Sleep -Milliseconds 300; $null=$qr.ReadLine(); $qw.WriteLine('{"execute":"qmp_capabilities"}'); Start-Sleep -Milliseconds 300; $null=$qr.ReadLine()
 $qw.WriteLine('{"execute":"screendump","arguments":{"filename":"'+($png -replace '\\','/')+'","format":"png"}}'); Start-Sleep -Seconds 2; $qc.Close() }
$sc.Close(); Stop-Process -Id $p.Id -Force -EA SilentlyContinue; if($srv){Stop-Process -Id $srv.Id -Force -EA SilentlyContinue}
if(Test-Path $png){ Write-Host "shot -> $Out ($((Get-Item $png).Length) bytes)" -ForegroundColor Green } else { Write-Host 'no screenshot' -ForegroundColor Yellow }
$txt=$sb.ToString() -replace "`e\[[0-9;]*m",""
Write-Host "--- serial tail ---"
($txt -split "`n" | ForEach-Object { $_.TrimEnd("`r") } | Select-Object -Last 30) | ForEach-Object { Write-Host $_ }
$neg = ($txt -match 'negative-rejected=true'); $def = ($txt -match 'default-accept=true'); $big = ($txt -match 'large-complete=true')
$rej = ($txt -match 'REJECTED \(fail-closed\)')
$col='Yellow'; if($neg -and $def -and $big -and $rej){ $col='Green' }
Write-Host ("RESULT: cert-received+REJECTED(fail-closed)={0} negative-rejected={1} default-accept={2} large-100KB-complete={3}" -f $rej,$neg,$def,$big) -ForegroundColor $col
