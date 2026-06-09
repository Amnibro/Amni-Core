param([ValidateSet('xhci','uhci','ehci')][string]$Ctrl='xhci',[ValidateSet('tablet','mouse')][string]$Dev='tablet')
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
$serial="$root\build\qxhci.log"; if(Test-Path $serial){Remove-Item $serial -Force}
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
$ctrlArg = switch($Ctrl){ 'xhci'{@('-device','qemu-xhci,id=mc')} 'ehci'{@('-device','usb-ehci,id=mc')} 'uhci'{@('-device','piix3-usb-uhci,id=mc')} }
$a=@('-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=fat:rw:$root\build\efi_boot,format=raw",
 '-m','1024','-vga','std','-display','none') + $ctrlArg + @(
 '-device',"usb-$Dev,bus=mc.0",'-device','usb-kbd,bus=mc.0',
 '-serial',"tcp:127.0.0.1:55595,server,nowait",'-qmp','tcp:127.0.0.1:55596,server,nowait','-no-reboot')
Write-Host "Booting $Ctrl/$Dev headless..."
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
$sc=$null
foreach($t in 1..30){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55595); break }catch{ Start-Sleep -Milliseconds 500 } }
if(-not $sc){ Write-Host "no serial; did it boot?" -ForegroundColor Red; Stop-Process -Id $p.Id -Force; exit 1 }
$ss=$sc.GetStream(); $ss.ReadTimeout=300; $buf=New-Object System.Text.StringBuilder
function Drain([int]$ms){ $e=(Get-Date).AddMilliseconds($ms); $t=New-Object byte[] 8192
  while((Get-Date) -lt $e){ try{ $n=$ss.Read($t,0,$t.Length); if($n-gt0){[void]$buf.Append([Text.Encoding]::ASCII.GetString($t,0,$n))} }catch{} } }
$bd=(Get-Date).AddSeconds(25); while((Get-Date) -lt $bd){ Drain 700; if($buf.ToString() -match 'AUTORUN'){break} }
Start-Sleep -Seconds 1; Drain 800
foreach($ch in "mousedebug`r".ToCharArray()){ $b=[Text.Encoding]::ASCII.GetBytes([string]$ch); $ss.Write($b,0,$b.Length); $ss.Flush(); Start-Sleep -Milliseconds 45 }
Drain 400
foreach($ch in "serialdebug`r".ToCharArray()){ $b=[Text.Encoding]::ASCII.GetBytes([string]$ch); $ss.Write($b,0,$b.Length); $ss.Flush(); Start-Sleep -Milliseconds 45 }
Drain 800
$qc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55596); $qs=$qc.GetStream(); $qw=New-Object IO.StreamWriter($qs); $qw.AutoFlush=$true; $qr=New-Object IO.StreamReader($qs)
Start-Sleep -Milliseconds 300; $null=$qr.ReadLine(); $qw.WriteLine('{"execute":"qmp_capabilities"}'); Start-Sleep -Milliseconds 300; $null=$qr.ReadLine()
function Ev($j){ $qw.WriteLine($j); Start-Sleep -Milliseconds 150 }
foreach($i in 1..6){
  if($Dev -eq 'tablet'){ Ev('{"execute":"input-send-event","arguments":{"events":[{"type":"abs","data":{"axis":"x","value":'+(6000*$i)+'}},{"type":"abs","data":{"axis":"y","value":'+(5000*$i)+'}}]}}') }
  else { Ev('{"execute":"input-send-event","arguments":{"events":[{"type":"rel","data":{"axis":"x","value":30}},{"type":"rel","data":{"axis":"y","value":20}}]}}') }
  Ev('{"execute":"input-send-event","arguments":{"events":[{"type":"btn","data":{"button":"left","down":true}}]}}'); Start-Sleep -Milliseconds 250
  Ev('{"execute":"input-send-event","arguments":{"events":[{"type":"btn","data":{"button":"left","down":false}}]}}'); Start-Sleep -Milliseconds 300
}
Drain 1500
$qc.Close(); $sc.Close(); Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
$out=$buf.ToString()
Write-Host "=== AOK/POK/MH lines ($Ctrl/$Dev) ===" -ForegroundColor Cyan
($out -split "`n" | Where-Object { $_ -match 'AOK|POK|UOK|MH |boot-mouse' } | Select-Object -Last 20) | ForEach-Object { Write-Host "  $($_.TrimEnd())" }
$amax=[regex]::Matches($out,'amax=([0-9A-F]+)') | ForEach-Object { $_.Groups[1].Value } | Select-Object -Last 1
$aok=([regex]::Matches($out,'AOK')).Count; $pok=([regex]::Matches($out,'POK')).Count
Write-Host ""
Write-Host ("boots under {0}: {1}" -f $Ctrl, $(if($out -match 'AUTORUN'){'YES'}else{'NO'})) -ForegroundColor $(if($out -match 'AUTORUN'){'Green'}else{'Red'})
Write-Host ("AOK events: $aok   POK events: $pok   amax(last)=$amax")
if($amax -and $amax -ne '00'){ Write-Host "BUTTONS ARRIVE (amax=$amax) under $Ctrl/$Dev via injection!" -ForegroundColor Green }
elseif($aok -gt 0 -or $pok -gt 0){ Write-Host "pointer streams position but amax=00 (no button bit) via injection" -ForegroundColor Yellow }
else{ Write-Host "no AOK/POK at all via injection (inconclusive for real mouse)" -ForegroundColor Yellow }