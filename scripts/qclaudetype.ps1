param([string]$Out='build/ui_claudetype.png',[int]$SW=1920,[int]$SH=1440,[string]$Msg='hi from amni')
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Seconds 1
$png=Join-Path $root $Out; if(Test-Path $png){Remove-Item -LiteralPath $png -Force}
$a=@('-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=fat:rw:$root\build\efi_boot,format=raw",
 '-m','2048','-vga','std','-display','none',
 '-device','qemu-xhci,id=mc','-device','usb-mouse,bus=mc.0','-device','usb-kbd,bus=mc.0',
 '-netdev','user,id=n0','-device','e1000,netdev=n0',
 '-serial','tcp:127.0.0.1:15600,server,nowait','-qmp','tcp:127.0.0.1:15601,server,nowait','-no-reboot')
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
$sc=$null; foreach($t in 1..30){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',15600); break }catch{ Start-Sleep -Milliseconds 500 } }
if(-not $sc){ Write-Host 'no boot'; Stop-Process -Id $p.Id -Force; exit 1 }
$ss=$sc.GetStream(); $ss.ReadTimeout=300; $sb=New-Object Text.StringBuilder; $tb=New-Object byte[] 8192
function Drain([int]$ms){ $e=(Get-Date).AddMilliseconds($ms); while((Get-Date) -lt $e){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$sb.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{} } }
function Send([string]$cmd){ foreach($ch in ($cmd+"`r").ToCharArray()){ $b=[Text.Encoding]::ASCII.GetBytes([string]$ch); $ss.Write($b,0,$b.Length); $ss.Flush(); Start-Sleep -Milliseconds 110 } }
$bd=(Get-Date).AddSeconds(25); while((Get-Date) -lt $bd){ Drain 700; if($sb.ToString() -match 'AUTORUN: done'){break} }
Start-Sleep -Milliseconds 800; Drain 600
Send "dhcp"; Drain 4000
Send "dns server 10.0.2.3"; Drain 1500
$qc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',15601); $qs=$qc.GetStream(); $qw=New-Object IO.StreamWriter($qs); $qw.AutoFlush=$true; $qr=New-Object IO.StreamReader($qs)
Start-Sleep -Milliseconds 300; $null=$qr.ReadLine(); $qw.WriteLine('{"execute":"qmp_capabilities"}'); Start-Sleep -Milliseconds 300; $null=$qr.ReadLine()
function Ev($j){ $qw.WriteLine($j); Start-Sleep -Milliseconds 110 }
$curx=[int]($SW/2); $cury=[int]($SH/2)
function ClickAt($tx,$ty){ $dx=$tx-$script:curx; $dy=$ty-$script:cury
 while($dx -ne 0 -or $dy -ne 0){ $sx=[math]::Max([math]::Min($dx,120),-120); $sy=[math]::Max([math]::Min($dy,120),-120); Ev('{"execute":"input-send-event","arguments":{"events":[{"type":"rel","data":{"axis":"x","value":'+$sx+'}},{"type":"rel","data":{"axis":"y","value":'+$sy+'}}]}}'); $dx-=$sx; $dy-=$sy }
 $script:curx=$tx; $script:cury=$ty; Start-Sleep -Milliseconds 300
 Ev('{"execute":"input-send-event","arguments":{"events":[{"type":"btn","data":{"button":"left","down":true}}]}}'); Start-Sleep -Milliseconds 250
 Ev('{"execute":"input-send-event","arguments":{"events":[{"type":"btn","data":{"button":"left","down":false}}]}}'); Start-Sleep -Milliseconds 500 }
function Key([string]$qcode){ Ev('{"execute":"input-send-event","arguments":{"events":[{"type":"key","data":{"down":true,"key":{"type":"qcode","data":"'+$qcode+'"}}}]}}'); Ev('{"execute":"input-send-event","arguments":{"events":[{"type":"key","data":{"down":false,"key":{"type":"qcode","data":"'+$qcode+'"}}}]}}'); Start-Sleep -Milliseconds 90 }
ClickAt 44 1420
ClickAt 120 1374
Drain 9000
foreach($ch in $Msg.ToCharArray()){ if($ch -eq ' '){Key 'spc'}elseif($ch -eq '/'){Key 'slash'}elseif($ch -eq '-'){Key 'minus'}elseif($ch -match '[a-z0-9]'){Key "$ch"} }
Key 'ret'
Drain 12000
$qw.WriteLine('{"execute":"screendump","arguments":{"filename":"'+($png -replace '\\','/')+'","format":"png"}}'); Start-Sleep -Seconds 2; $qc.Close()
$sc.Close(); Stop-Process -Id $p.Id -Force -EA SilentlyContinue
if(Test-Path $png){ Write-Host "shot -> $Out ($((Get-Item $png).Length) bytes)" -ForegroundColor Green } else { Write-Host 'no screenshot' -ForegroundColor Yellow }
$txt=$sb.ToString() -replace "`e\[[0-9;]*m",""
$trusted=([regex]::Matches($txt,'api\.anthropic\.com.*-> TRUSTED')).Count
Write-Host ("RESULT: TRUSTED-handshakes={0} (expect 2: auto-greet + typed turn); window transcript in PNG" -f $trusted) -ForegroundColor (@('Yellow','Green')[[int]($trusted -ge 2)])
