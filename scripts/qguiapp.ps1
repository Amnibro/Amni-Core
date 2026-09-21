param([string]$Cmd='linux /sopwith',[int]$Secs=12,[string]$Out='build/guiapp.png',[string]$Keys='',[string]$Click='',[int]$Wheel=0,[string]$Move='')
# round 198: switched the boot drive from the directory-based fat:rw: driver to the pre-built amni_efi.img -- efi_boot's own contents
# grew past the fat:rw: driver's own ~516MB FAT16 ceiling since this script was last used (rounds 159-160), causing every boot to fail
# with "Directory does not fit in FAT16". Run scripts\make_efi_disk.py first if amni_efi.img needs to reflect freshly staged files.
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
$png=Join-Path $root $Out; Remove-Item $png -ErrorAction SilentlyContinue
$ser=Join-Path $root 'build/guiapp_serial.txt'
function Qcount { (Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Measure-Object).Count }
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 400
if((Qcount) -ne 0){ Write-Host 'PRE qemu alive, abort'; exit 1 }
Write-Host 'PRE qemu count=0 ok'
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
$a=@('-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=$root\build\amni_efi.img,format=raw",
 '-m','4096','-vga','std','-display','none','-netdev','user,id=n0','-device','e1000,netdev=n0','-device','qemu-xhci,id=xhci','-device','usb-tablet,bus=xhci.0',
 '-serial','tcp:127.0.0.1:15600,server,nowait','-monitor','tcp:127.0.0.1:55610,server,nowait','-qmp','tcp:127.0.0.1:15601,server,nowait','-no-reboot')
$p=$null
try {
  $p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
  $sc=$null; foreach($t in 1..40){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',15600); break }catch{ Start-Sleep -Milliseconds 500 } }
  if(-not $sc){ Write-Host 'no boot'; exit 1 }
  $ss=$sc.GetStream(); $ss.ReadTimeout=300; $sb=New-Object Text.StringBuilder; $tb=New-Object byte[] 8192
  function Drain([int]$ms){ $e=(Get-Date).AddMilliseconds($ms); while((Get-Date) -lt $e){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$sb.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{} } }
  function Send([string]$cmd){ foreach($ch in ($cmd+"`r").ToCharArray()){ $b=[Text.Encoding]::ASCII.GetBytes([string]$ch); $ss.Write($b,0,$b.Length); $ss.Flush(); Start-Sleep -Milliseconds 110 } }
  $bd=(Get-Date).AddSeconds(30); while((Get-Date) -lt $bd){ Drain 700; if($sb.ToString() -match 'AUTORUN: done'){break} }
  Start-Sleep -Milliseconds 600; Drain 400; $pre=$sb.Length
  Send $Cmd; Drain ($Secs*1000)
  try {
    $qc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',15601); $qs=$qc.GetStream(); $qw=New-Object IO.StreamWriter($qs); $qw.AutoFlush=$true; $qr=New-Object IO.StreamReader($qs)
    Start-Sleep -Milliseconds 300; $null=$qr.ReadLine(); $qw.WriteLine('{"execute":"qmp_capabilities"}'); Start-Sleep -Milliseconds 300; $null=$qr.ReadLine()
    if($Click){ $cx=[int]($Click.Split(',')[0]); $cy=[int]($Click.Split(',')[1]); $ax=[int]($cx/1920.0*32767); $ay=[int]($cy/1440.0*32767); $qw.WriteLine('{"execute":"input-send-event","arguments":{"events":[{"type":"abs","data":{"axis":"x","value":'+$ax+'}},{"type":"abs","data":{"axis":"y","value":'+$ay+'}}]}}'); Start-Sleep -Milliseconds 350; $qw.WriteLine('{"execute":"input-send-event","arguments":{"events":[{"type":"btn","data":{"button":"left","down":true}}]}}'); Start-Sleep -Milliseconds 250; $qw.WriteLine('{"execute":"input-send-event","arguments":{"events":[{"type":"btn","data":{"button":"left","down":false}}]}}'); Start-Sleep -Seconds 4; Drain 1500 }
    if($Wheel -ne 0){ $wd=if($Wheel -gt 0){'wheel-down'}else{'wheel-up'}; for($wi=0;$wi -lt [Math]::Abs($Wheel);$wi++){ $qw.WriteLine('{"execute":"input-send-event","arguments":{"events":[{"type":"btn","data":{"button":"'+$wd+'","down":true}}]}}'); Start-Sleep -Milliseconds 120; $qw.WriteLine('{"execute":"input-send-event","arguments":{"events":[{"type":"btn","data":{"button":"'+$wd+'","down":false}}]}}'); Start-Sleep -Milliseconds 260 }; Start-Sleep -Milliseconds 900; Drain 900 }
    if($Move){ $mx2=[int]($Move.Split(',')[0]); $my2=[int]($Move.Split(',')[1]); $amx=[int]($mx2/1920.0*32767); $amy=[int]($my2/1440.0*32767); $qw.WriteLine('{"execute":"input-send-event","arguments":{"events":[{"type":"abs","data":{"axis":"x","value":'+$amx+'}},{"type":"abs","data":{"axis":"y","value":'+$amy+'}}]}}'); Start-Sleep -Milliseconds 900; Drain 900 }
    if($Keys){ $mc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55610); $msx=$mc.GetStream(); $mw=New-Object IO.StreamWriter($msx); $mw.AutoFlush=$true; Start-Sleep -Milliseconds 300; foreach($k in $Keys.Split(',')){ $mw.WriteLine("sendkey $k"); Start-Sleep -Milliseconds 900; Drain 400 }; $mc.Close() }
    ($sb.ToString().Substring([Math]::Min($pre,$sb.Length)) -replace "`e\[[0-9;]*m","") | Out-File -FilePath $ser -Encoding utf8
    $qw.WriteLine('{"execute":"screendump","arguments":{"filename":"'+($png -replace '\\','/')+'","format":"png"}}'); Start-Sleep -Seconds 2; $qc.Close()
  } catch { Write-Host "QMP screenshot skipped: $_" }
  Drain 300; ($sb.ToString().Substring([Math]::Min($pre,$sb.Length)) -replace "`e\[[0-9;]*m","") | Out-File -FilePath $ser -Encoding utf8
  $sc.Close()
  Write-Host ("serial -> {0} ({1} chars after cmd)" -f $ser,($sb.Length-$pre))
  if(Test-Path $png){ Write-Host ("shot -> {0} ({1} bytes)" -f $Out,(Get-Item $png).Length) } else { Write-Host 'no screenshot' }
} finally {
  if($p){ Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue }
  Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
  Start-Sleep -Milliseconds 400; Write-Host "POST qemu count=$(Qcount)"
}
