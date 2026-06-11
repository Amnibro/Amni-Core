$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Seconds 1
$shot="$root\build\forkcow3win.ppm"
if(Test-Path $shot){Remove-Item $shot -Force}
$a=@('-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=fat:rw:$root\build\efi_boot,format=raw",
 '-cpu','max','-m','2048','-vga','std','-display','none',
 '-serial','tcp:127.0.0.1:55648,server,nowait',
 '-monitor','tcp:127.0.0.1:55649,server,nowait','-no-reboot')
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
$sc=$null; foreach($t in 1..30){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55648); break }catch{ Start-Sleep -Milliseconds 500 } }
if(-not $sc){ Write-Host 'no boot'; Stop-Process -Id $p.Id -Force; exit 1 }
$ss=$sc.GetStream(); $ss.ReadTimeout=300; $sb=New-Object Text.StringBuilder; $tb=New-Object byte[] 8192
function Drain([int]$ms){ $e=(Get-Date).AddMilliseconds($ms); while((Get-Date) -lt $e){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$sb.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{} } }
function Send([string]$cmd){ foreach($ch in ($cmd+"`r").ToCharArray()){ $b=[Text.Encoding]::ASCII.GetBytes([string]$ch); $ss.Write($b,0,$b.Length); $ss.Flush(); Start-Sleep -Milliseconds 110 } }
$bd=(Get-Date).AddSeconds(30); while((Get-Date) -lt $bd){ Drain 700; if($sb.ToString() -match 'AUTORUN: done'){break} }
Start-Sleep -Milliseconds 800; Drain 600
Send "linux cow2:/forkcow3win"; Drain 9000
$mc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55649); $msx=$mc.GetStream(); Start-Sleep -Milliseconds 400
$mb=[Text.Encoding]::ASCII.GetBytes("screendump $shot`n"); $msx.Write($mb,0,$mb.Length); $msx.Flush(); Start-Sleep -Seconds 2
$mc.Close(); $sc.Close(); Stop-Process -Id $p.Id -Force -EA SilentlyContinue
$txt=$sb.ToString() -replace "`e\[[0-9;]*m",""
$ok=($txt -match 'forkcow3win-17')
Write-Host ("RESULT: two-managed-windows={0} shot={1}" -f $ok,(Test-Path $shot)) -ForegroundColor (@('Yellow','Green')[[int]$ok])
