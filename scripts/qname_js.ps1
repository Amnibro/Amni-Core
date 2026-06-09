param([int]$Port=8443,[string]$Out='build/jsname.png',[string]$Out2='build/jsfetchapi.png')
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Get-Process python -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Seconds 1
New-Item -ItemType Directory -Force "$root\build\tlsnet" | Out-Null
$openssl="C:\Program Files\Git\mingw64\bin\openssl.exe"
if(-not (Test-Path "$root\build\tlsnet\cert.pem")){
  $env:MSYS_NO_PATHCONV='1'
  & $openssl req -x509 -newkey rsa:2048 -keyout "$root\build\tlsnet\key.pem" -out "$root\build\tlsnet\cert.pem" -days 1 -nodes -subj "/CN=localhost" 2>$null
}
$srv=Start-Process "python" -WorkingDirectory $root -ArgumentList @("scripts\tls_echo_server.py","$Port","build\tlsnet\cert.pem","build\tlsnet\key.pem") -PassThru -WindowStyle Hidden -RedirectStandardError "$root\build\tls_echo.log"
Start-Sleep -Seconds 2
foreach($f in @($Out,$Out2)){ $pp=Join-Path $root $f; if(Test-Path $pp){Remove-Item -LiteralPath $pp -Force} }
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
Send "linux qjs -m jsname.js"; Drain 13000
Shot $Out
Send "linux qjs -m jsfetchapi.js"; Drain 16000
Shot $Out2
$sc.Close(); Stop-Process -Id $p.Id -Force -EA SilentlyContinue; if($srv){Stop-Process -Id $srv.Id -Force -EA SilentlyContinue}
foreach($f in @($Out,$Out2)){ $pp=Join-Path $root $f; if(Test-Path $pp){ Write-Host "shot -> $f ($((Get-Item $pp).Length) bytes)" -ForegroundColor Green } else { Write-Host "no screenshot $f" -ForegroundColor Yellow } }
$txt=$sb.ToString() -replace "`e\[[0-9;]*m",""
Write-Host "--- serial tail ---"
($txt -split "`n" | ForEach-Object { $_.TrimEnd("`r") } | Select-Object -Last 40) | ForEach-Object { Write-Host $_ }
if(Test-Path "$root\build\tls_echo.log"){ Write-Host "--- tls-echo server log ---"; Get-Content "$root\build\tls_echo.log" | Select-Object -Last 6 | ForEach-Object { Write-Host $_ } }
$dns = ($txt -match '\[dns\] example\.com ->')
$name = ($txt -match "GOT 'Example Domain'")
$api = ($txt -match 'a real fetch\(\) API.*ALL OK')
$col='Yellow'; if($dns -and $name){ $col='Green' }
Write-Host ("RESULT: DNS-by-name={0}  example.com-by-name={1}  fetch()-API-ALL-OK={2}" -f $dns,$name,$api) -ForegroundColor $col
