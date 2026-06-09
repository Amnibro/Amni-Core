param([int]$Port=8443,[string]$Out='build/jscert.png')
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Get-Process python -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Seconds 1
$openssl="C:\Program Files\Git\mingw64\bin\openssl.exe"
$env:MSYS_NO_PATHCONV='1'
if(-not (Test-Path "$root\build\tlsnet\expired_cert.pem")){
  & $openssl req -x509 -newkey rsa:2048 -keyout "$root\build\tlsnet\expired_key.pem" -out "$root\build\tlsnet\expired_cert.pem" -not_before 20200101000000Z -not_after 20200301000000Z -nodes -subj "/CN=localhost" 2>$null
}
$srv=Start-Process "python" -WorkingDirectory $root -ArgumentList @("scripts\tls_echo_server.py","$Port","build\tlsnet\expired_cert.pem","build\tlsnet\expired_key.pem") -PassThru -WindowStyle Hidden -RedirectStandardError "$root\build\tls_echo.log"
Start-Sleep -Seconds 2
foreach($f in @($Out,'build/jscert2.png')){ $pp=Join-Path $root $f; if(Test-Path $pp){Remove-Item -LiteralPath $pp -Force} }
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
function Shot([string]$rel){ $png=Join-Path $root $rel; $qc=$null; foreach($t in 1..20){ try{ $qc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55601); break }catch{ Start-Sleep -Milliseconds 300 } }; if($qc){ $qs=$qc.GetStream(); $qw=New-Object IO.StreamWriter($qs); $qw.AutoFlush=$true; $qr=New-Object IO.StreamReader($qs); Start-Sleep -Milliseconds 300; $null=$qr.ReadLine(); $qw.WriteLine('{"execute":"qmp_capabilities"}'); Start-Sleep -Milliseconds 300; $null=$qr.ReadLine(); $qw.WriteLine('{"execute":"screendump","arguments":{"filename":"'+($png -replace '\\','/')+'","format":"png"}}'); Start-Sleep -Seconds 2; $qc.Close() } }
$bd=(Get-Date).AddSeconds(25); while((Get-Date) -lt $bd){ Drain 700; if($sb.ToString() -match 'AUTORUN: done'){break} }
Start-Sleep -Milliseconds 800; Drain 600
Send "dhcp"; Drain 4000
Send "dns server 10.0.2.3"; Drain 1500
Send "date"; Drain 800
Send "linux qjs -m jsapi.js"; Drain 24000
Shot $Out
Send "linux qjs -m jshttps.js"; Drain 9000
Shot 'build/jscert2.png'
$sc.Close(); Stop-Process -Id $p.Id -Force -EA SilentlyContinue; if($srv){Stop-Process -Id $srv.Id -Force -EA SilentlyContinue}
$txt=$sb.ToString() -replace "`e\[[0-9;]*m",""
Set-Content -Encoding ascii "$root\build\qcert_serial.txt" $txt
Write-Host "--- [tls]/[https]/jshttps lines ---"
($txt -split "`n" | Where-Object { $_ -match '\[tls\]|\[https\]|jshttps' }) | ForEach-Object { Write-Host $_.TrimEnd("`r") }
Write-Host "--- serial tail ---"
($txt -split "`n" | ForEach-Object { $_.TrimEnd("`r") } | Select-Object -Last 46) | ForEach-Object { Write-Host $_ }
$accept = ($txt -match 'cert CN=example.com.*accepted')
$reject = ($txt -match 'EXPIRED/NYV -> REJECTED') -or ($txt -match 'REJECTED \(cert fail-closed\)')
$col='Yellow'; if($accept -and $reject){ $col='Green' }
Write-Host ("RESULT: valid-cert-ACCEPTED={0}  expired-cert-REJECTED(fail-closed)={1}" -f $accept,$reject) -ForegroundColor $col
