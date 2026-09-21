param([string]$Cmd='/usr/bin/claude --version')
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
 '-cpu','max','-m','3072','-vga','std','-display','none',
 '-netdev','user,id=n0','-device','e1000,netdev=n0',
 '-serial','tcp:127.0.0.1:15600,server,nowait','-no-reboot')
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
$sc=$null; foreach($t in 1..30){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',15600); break }catch{ Start-Sleep -Milliseconds 500 } }
if(-not $sc){ Write-Host 'no boot'; Stop-Process -Id $p.Id -Force; exit 1 }
$ss=$sc.GetStream(); $ss.ReadTimeout=300; $sb=New-Object Text.StringBuilder; $tb=New-Object byte[] 8192
function Drain([int]$ms){ $e=(Get-Date).AddMilliseconds($ms); while((Get-Date) -lt $e){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$sb.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{} } }
function Send([string]$cmd){ foreach($ch in ($cmd+"`r").ToCharArray()){ $b=[Text.Encoding]::ASCII.GetBytes([string]$ch); $ss.Write($b,0,$b.Length); $ss.Flush(); Start-Sleep -Milliseconds 110 } }
$bd=(Get-Date).AddSeconds(120); while((Get-Date) -lt $bd){ Drain 1000; if($sb.ToString() -match 'AUTORUN: done'){break} }
Start-Sleep -Milliseconds 1500; Drain 1500
# confirm the shell is interactive before the big command
$probeOk=$false
foreach($try in 1..4){ Send "echo claudeprobe$try"; Drain 3000; if($sb.ToString() -match "claudeprobe$try"){ $probeOk=$true; break } }
Write-Host ("shell-interactive={0}" -f $probeOk)
$preLen=$sb.Length
Send "linux $Cmd"
# wait for the cmd echo to confirm it landed; re-send once if not
$ce=(Get-Date).AddSeconds(8); while((Get-Date) -lt $ce){ Drain 800; if($sb.ToString().Substring($preLen) -match 'loading|linux /usr'){break} }
if($sb.ToString().Substring($preLen) -notmatch 'loading|linux /usr'){ Send "linux $Cmd" }
Drain 200000
$sc.Close(); Stop-Process -Id $p.Id -Force -EA SilentlyContinue
$txt=$sb.ToString() -replace "`e\[[0-9;]*m",""
[IO.File]::WriteAllText("$root\build\claude_serial.txt",$txt)
Write-Host "--- serial tail ---"
($txt -split "`n" | ForEach-Object { $_.TrimEnd("`r") } | Select-Object -Last 25) | ForEach-Object { Write-Host $_ }
$entered=($txt -match 'entering ld\.so')
$ver=[regex]::Match($txt,'([0-9]+\.[0-9]+\.[0-9]+) \(Claude Code\)|Claude Code v?[0-9]+\.[0-9]+')
Write-Host ("RESULT: claude-entered-ldso={0} version-print={1}" -f $entered,$ver.Value)
