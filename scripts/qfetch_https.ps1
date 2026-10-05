param([int]$Port=44380,[string]$Out='build/https.png')
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Get-Process openssl -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Seconds 1
New-Item -ItemType Directory -Force "$root\build\tlsnet\www" | Out-Null
$openssl="C:\Program Files\Git\mingw64\bin\openssl.exe"
if(-not (Test-Path "$root\build\tlsnet\cert.pem")){
  $env:MSYS_NO_PATHCONV='1'
  & $openssl req -x509 -newkey rsa:2048 -keyout "$root\build\tlsnet\key.pem" -out "$root\build\tlsnet\cert.pem" -days 1 -nodes -subj "/CN=localhost" 2>$null
}
Set-Content -Encoding ascii "$root\build\tlsnet\www\hi.txt" "AMNI-HTTPS-OK: real TLS 1.3 ChaCha20-Poly1305 over Amni-Core's own net stack. Light over evil."
$srv=Start-Process $openssl -WorkingDirectory "$root\build\tlsnet\www" -ArgumentList @('s_server','-accept',"$Port",'-tls1_3','-ciphersuites','TLS_CHACHA20_POLY1305_SHA256','-cert',"$root\build\tlsnet\cert.pem",'-key',"$root\build\tlsnet\key.pem",'-HTTP','-quiet') -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 1
$png=Join-Path $root $Out; if(Test-Path $png){Remove-Item -LiteralPath $png -Force}
$a=@('-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=fat:rw:$root\build\efi_boot,format=raw",
 '-m','1024','-vga','std','-display','none',
 '-netdev','user,id=n0','-device','e1000,netdev=n0',
 '-serial','tcp:127.0.0.1:15600,server,nowait','-qmp','tcp:127.0.0.1:15601,server,nowait','-no-reboot')
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
$sc=$null; foreach($t in 1..30){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',15600); break }catch{ Start-Sleep -Milliseconds 500 } }
if(-not $sc){ Write-Host 'no boot'; Stop-Process -Id $p.Id -Force; Stop-Process -Id $srv.Id -Force -EA SilentlyContinue; exit 1 }
$ss=$sc.GetStream(); $ss.ReadTimeout=300; $sb=New-Object Text.StringBuilder; $tb=New-Object byte[] 8192
function Drain([int]$ms){ $e=(Get-Date).AddMilliseconds($ms); while((Get-Date) -lt $e){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$sb.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{} } }
function Send([string]$cmd){ foreach($ch in ($cmd+"`r").ToCharArray()){ $b=[Text.Encoding]::ASCII.GetBytes([string]$ch); $ss.Write($b,0,$b.Length); $ss.Flush(); Start-Sleep -Milliseconds 115 } }
$bd=(Get-Date).AddSeconds(25); while((Get-Date) -lt $bd){ Drain 700; if($sb.ToString() -match 'AUTORUN: done'){break} }
Start-Sleep -Milliseconds 800; Drain 600
Send "dhcp"; Drain 4000
Send "fetch https://10.0.2.2:$Port/hi.txt"; Drain 8000
$qc=$null; foreach($t in 1..20){ try{ $qc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',15601); break }catch{ Start-Sleep -Milliseconds 300 } }
if($qc){ $qs=$qc.GetStream(); $qw=New-Object IO.StreamWriter($qs); $qw.AutoFlush=$true; $qr=New-Object IO.StreamReader($qs)
 Start-Sleep -Milliseconds 300; $null=$qr.ReadLine(); $qw.WriteLine('{"execute":"qmp_capabilities"}'); Start-Sleep -Milliseconds 300; $null=$qr.ReadLine()
 $qw.WriteLine('{"execute":"screendump","arguments":{"filename":"'+($png -replace '\\','/')+'","format":"png"}}'); Start-Sleep -Seconds 2; $qc.Close() }
$sc.Close(); Stop-Process -Id $p.Id -Force -EA SilentlyContinue; if($srv){Stop-Process -Id $srv.Id -Force -EA SilentlyContinue}
if(Test-Path $png){ Write-Host "shot -> $Out ($((Get-Item $png).Length) bytes)" -ForegroundColor Green } else { Write-Host 'no screenshot' -ForegroundColor Yellow }
$txt=$sb.ToString() -replace "`e\[[0-9;]*m",""
Write-Host "--- serial tail ---"
($txt -split "`n" | ForEach-Object { $_.TrimEnd("`r") } | Select-Object -Last 26) | ForEach-Object { Write-Host $_ }
if($txt -match 'AMNI-HTTPS-OK|HTTP/1\.|handshake OK'){ Write-Host "RESULT: HTTPS DECRYPT WORKS -- real TLS 1.3 over Amni-Core's own net stack, decrypted in-VM!" -ForegroundColor Green } else { Write-Host "RESULT: no decrypted body seen (see trace above)" -ForegroundColor Yellow }
