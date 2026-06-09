param([ValidateSet('xhci','uhci','ehci')][string]$Ctrl='xhci',[ValidateSet('tablet','mouse')][string]$Dev='tablet')
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
$ctrlArg = switch($Ctrl){ 'xhci'{@('-device','qemu-xhci,id=mc')} 'ehci'{@('-device','usb-ehci,id=mc')} 'uhci'{@('-device','piix3-usb-uhci,id=mc')} }
$a=@('-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=fat:rw:$root\build\efi_boot,format=raw",
 '-m','1024','-vga','std','-display','none') + $ctrlArg + @(
 '-device',"usb-$Dev,bus=mc.0",'-device','usb-kbd,bus=mc.0',
 '-serial',"tcp:127.0.0.1:55597,server,nowait",'-no-reboot')
Write-Host "=== $Ctrl / $Dev ===" -ForegroundColor Cyan
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
$sc=$null; foreach($t in 1..30){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55597); break }catch{ Start-Sleep -Milliseconds 500 } }
if(-not $sc){ Write-Host "no boot" -ForegroundColor Red; Stop-Process -Id $p.Id -Force; exit 1 }
$ss=$sc.GetStream(); $ss.ReadTimeout=300; $buf=New-Object System.Text.StringBuilder
function Drain([int]$ms){ $e=(Get-Date).AddMilliseconds($ms); $t=New-Object byte[] 8192
  while((Get-Date) -lt $e){ try{ $n=$ss.Read($t,0,$t.Length); if($n-gt0){[void]$buf.Append([Text.Encoding]::ASCII.GetString($t,0,$n))} }catch{} } }
$bd=(Get-Date).AddSeconds(25); while((Get-Date) -lt $bd){ Drain 700; if($buf.ToString() -match 'AUTORUN'){break} }
Start-Sleep -Seconds 1; Drain 600; $pre=$buf.Length
foreach($ch in "usbinfo`r".ToCharArray()){ $b=[Text.Encoding]::ASCII.GetBytes([string]$ch); $ss.Write($b,0,$b.Length); $ss.Flush(); Start-Sleep -Milliseconds 45 }
Drain 2000
$sc.Close(); Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
$resp=$buf.ToString().Substring([Math]::Min($pre,$buf.Length)) -replace "`e\[[0-9;]*m",""
($resp -split "`n" | ForEach-Object { $_.TrimEnd("`r") } | Where-Object { $_.Trim() -ne '' } | Select-Object -Last 20) | ForEach-Object { Write-Host $_ }