$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Seconds 1
$pA=Join-Path $root 'build/cube_a.png'; $pB=Join-Path $root 'build/cube_b.png'
$a=@('-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=fat:rw:$root\build\efi_boot,format=raw",
 '-m','3072','-vga','std','-display','none',
 '-serial','tcp:127.0.0.1:55596,server,nowait','-qmp','tcp:127.0.0.1:55601,server,nowait','-no-reboot')
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
$sc=$null; foreach($t in 1..40){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55596); break }catch{ Start-Sleep -Milliseconds 500 } }
if(-not $sc){ Write-Host 'no boot'; Stop-Process -Id $p.Id -Force; exit 1 }
$ss=$sc.GetStream(); $ss.ReadTimeout=300; $sb=New-Object Text.StringBuilder; $tb=New-Object byte[] 8192
function Drain([int]$ms){ $e=(Get-Date).AddMilliseconds($ms); while((Get-Date) -lt $e){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$sb.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{} } }
function Send([string]$cmd){ foreach($ch in ($cmd+"`r").ToCharArray()){ $b=[Text.Encoding]::ASCII.GetBytes([string]$ch); $ss.Write($b,0,$b.Length); $ss.Flush(); Start-Sleep -Milliseconds 110 } }
$bd=(Get-Date).AddSeconds(25); while((Get-Date) -lt $bd){ Drain 700; if($sb.ToString() -match 'AUTORUN: done'){break} }
Start-Sleep -Milliseconds 600; Drain 400
Send "linux /osmcube"; Drain 48000
$qc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55601); $qs=$qc.GetStream(); $qw=New-Object IO.StreamWriter($qs); $qw.AutoFlush=$true; $qr=New-Object IO.StreamReader($qs)
Start-Sleep -Milliseconds 300; $null=$qr.ReadLine(); $qw.WriteLine('{"execute":"qmp_capabilities"}'); Start-Sleep -Milliseconds 300; $null=$qr.ReadLine()
function Shot([string]$f){ $qw.WriteLine('{"execute":"screendump","arguments":{"filename":"'+($f -replace '\\','/')+'","format":"png"}}'); Start-Sleep -Seconds 2; try{$null=$qr.ReadLine()}catch{} }
Shot $pA
Drain 12000
Shot $pB
$qc.Close(); $sc.Close(); Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
$txt=$sb.ToString() -replace "`e\[[0-9;]*m",""
($txt -split "`n" | ForEach-Object { $_.TrimEnd("`r") } | Where-Object { $_ -match 'CUBE-' } | Select-Object -Last 6) | ForEach-Object { Write-Host $_ }
foreach($pp in @($pA,$pB)){ if(Test-Path $pp){ Write-Host ("shot -> {0} ({1} bytes)" -f $pp,(Get-Item $pp).Length) -ForegroundColor Green } else { Write-Host "missing $pp" -ForegroundColor Yellow } }
