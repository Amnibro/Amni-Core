param([int]$Port=8443,[string]$Out='build/jsaesgcm.png')
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Get-Process openssl -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Seconds 1
$openssl="C:\Program Files\Git\mingw64\bin\openssl.exe"
$env:MSYS_NO_PATHCONV='1'
if(-not (Test-Path "$root\build\tlsnet\cert.pem")){
  & $openssl req -x509 -newkey rsa:2048 -keyout "$root\build\tlsnet\key.pem" -out "$root\build\tlsnet\cert.pem" -days 1 -nodes -subj "/CN=localhost" 2>$null
}
# AES-128-GCM ONLY so our client (which offers both) MUST negotiate AES-GCM
$srv=Start-Process $openssl -WorkingDirectory "$root\build\tlsnet" -ArgumentList @('s_server','-accept',"$Port",'-tls1_3','-ciphersuites','TLS_AES_128_GCM_SHA256','-cert',"$root\build\tlsnet\cert.pem",'-key',"$root\build\tlsnet\key.pem",'-www','-quiet') -PassThru -WindowStyle Hidden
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
Send "dhcp"; Drain 4000
Send "dns server 10.0.2.3"; Drain 1500
for($i=0;$i -lt 3;$i++){ Send "linux qjs -m jshttps.js"; Drain 9000; if($sb.ToString() -match 'fetched [0-9]+ bytes'){ break } }
Send "linux qjs -m jsapi.js"; Drain 24000
$qc=$null; foreach($t in 1..20){ try{ $qc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55601); break }catch{ Start-Sleep -Milliseconds 300 } }
if($qc){ $qs=$qc.GetStream(); $qw=New-Object IO.StreamWriter($qs); $qw.AutoFlush=$true; $qr=New-Object IO.StreamReader($qs); Start-Sleep -Milliseconds 300; $null=$qr.ReadLine(); $qw.WriteLine('{"execute":"qmp_capabilities"}'); Start-Sleep -Milliseconds 300; $null=$qr.ReadLine(); $qw.WriteLine('{"execute":"screendump","arguments":{"filename":"'+($png -replace '\\','/')+'","format":"png"}}'); Start-Sleep -Seconds 2; $qc.Close() }
$sc.Close(); Stop-Process -Id $p.Id -Force -EA SilentlyContinue; if($srv){Stop-Process -Id $srv.Id -Force -EA SilentlyContinue}
$txt=$sb.ToString() -replace "`e\[[0-9;]*m",""
Write-Host "--- jshttps (AES-128-GCM-only server) + jsapi + [tls] lines ---"
($txt -split "`n" | Where-Object { $_ -match '\[tls\]|jshttps|jsapi|reached a REAL|status 200' }) | ForEach-Object { Write-Host $_.TrimEnd("`r") }
$aesgcm = ($txt -match 'jshttps: fetched [0-9]+ bytes')
$col='Yellow'; if($aesgcm){ $col='Green' }
Write-Host ("RESULT: AES-128-GCM-record-path-WORKS(jshttps vs AES-GCM-only server)={0}" -f $aesgcm) -ForegroundColor $col
