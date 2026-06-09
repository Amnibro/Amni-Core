param([string]$Cmd='wine winio2.exe',[string]$Expect='round trip')
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
$a=@('-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=fat:rw:$root\build\efi_boot,format=raw",
 '-m','1024','-vga','std','-display','none',
 '-serial','tcp:127.0.0.1:55597,server,nowait','-no-reboot')
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
$sc=$null; foreach($t in 1..30){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55597); break }catch{ Start-Sleep -Milliseconds 500 } }
if(-not $sc){ Write-Host "no boot"; Stop-Process -Id $p.Id -Force; exit 1 }
$ss=$sc.GetStream(); $ss.ReadTimeout=300; $buf=New-Object System.Text.StringBuilder
function Drain([int]$ms){ $e=(Get-Date).AddMilliseconds($ms); $t=New-Object byte[] 8192
  while((Get-Date) -lt $e){ try{ $n=$ss.Read($t,0,$t.Length); if($n-gt0){[void]$buf.Append([Text.Encoding]::ASCII.GetString($t,0,$n))} }catch{} } }
function Send([string]$cmd){ foreach($ch in ($cmd+"`r").ToCharArray()){ $b=[Text.Encoding]::ASCII.GetBytes([string]$ch); $ss.Write($b,0,$b.Length); $ss.Flush(); Start-Sleep -Milliseconds 115 } }
$bd=(Get-Date).AddSeconds(25); while((Get-Date) -lt $bd){ Drain 700; if($buf.ToString() -match 'AUTORUN'){break} }
Start-Sleep -Seconds 1; Drain 800; $pre=$buf.Length
Send $Cmd; Drain 3500
$sc.Close(); Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
$out=$buf.ToString() -replace "`e\[[0-9;]*m",""
$resp=$out.Substring([Math]::Min($pre,$out.Length))
Write-Host "===== $Cmd ====="
($resp -split "`n" | ForEach-Object { $_.TrimEnd("`r") } | Where-Object { $_.Trim() -ne '' }) | ForEach-Object { Write-Host $_ }
if($out -match [regex]::Escape($Expect)){ Write-Host "`nPASS: '$Expect' present" -ForegroundColor Green } else { Write-Host "`nFAIL: '$Expect' not found" -ForegroundColor Yellow }