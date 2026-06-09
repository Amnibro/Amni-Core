param([string]$Out='build/shot.png',[int]$Wait=14,[string]$Cmds='',[int]$ClickX=-1,[int]$ClickY=-1,[int]$ClickX2=-1,[int]$ClickY2=-1,[int]$ScreenW=1920,[int]$ScreenH=1080)
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
$png=Join-Path $root $Out; if(Test-Path $png){Remove-Item $png -Force}
$a=@('-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=fat:rw:$root\build\efi_boot,format=raw",
 '-m','2048','-vga','std','-display','none',
 '-device','qemu-xhci,id=mc','-device','usb-mouse,bus=mc.0','-device','usb-kbd,bus=mc.0',
 '-serial',"tcp:127.0.0.1:55599,server,nowait",'-qmp','tcp:127.0.0.1:55600,server,nowait','-no-reboot')
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
$sc=$null; foreach($t in 1..30){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55599); break }catch{ Start-Sleep -Milliseconds 500 } }
if($sc){ $ss=$sc.GetStream(); $ss.ReadTimeout=300; $sb=New-Object Text.StringBuilder
  $bd=(Get-Date).AddSeconds($Wait); $tb=New-Object byte[] 8192
  while((Get-Date) -lt $bd){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n-gt0){[void]$sb.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{}; if($sb.ToString() -match 'AUTORUN: done'){break} }
  if($Cmds){ foreach($cmd in ($Cmds -split ';;')){ foreach($ch in ($cmd+"`r").ToCharArray()){ $b=[Text.Encoding]::ASCII.GetBytes([string]$ch); $ss.Write($b,0,$b.Length); $ss.Flush(); Start-Sleep -Milliseconds 110 }; Start-Sleep -Milliseconds 900 } }
}
Start-Sleep -Seconds 2
$qc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55600); $qs=$qc.GetStream(); $qw=New-Object IO.StreamWriter($qs); $qw.AutoFlush=$true; $qr=New-Object IO.StreamReader($qs)
Start-Sleep -Milliseconds 300; $null=$qr.ReadLine(); $qw.WriteLine('{"execute":"qmp_capabilities"}'); Start-Sleep -Milliseconds 300; $null=$qr.ReadLine()
function Ev($j){ $qw.WriteLine($j); Start-Sleep -Milliseconds 120 }
$curx=[int]($ScreenW/2); $cury=[int]($ScreenH/2)
function ClickAt($tx,$ty){
  $dx=$tx-$script:curx; $dy=$ty-$script:cury
  while($dx -ne 0 -or $dy -ne 0){ $sx=[math]::Max([math]::Min($dx,120),-120); $sy=[math]::Max([math]::Min($dy,120),-120); Ev('{"execute":"input-send-event","arguments":{"events":[{"type":"rel","data":{"axis":"x","value":'+$sx+'}},{"type":"rel","data":{"axis":"y","value":'+$sy+'}}]}}'); $dx-=$sx; $dy-=$sy }
  $script:curx=$tx; $script:cury=$ty
  Start-Sleep -Milliseconds 300
  Ev('{"execute":"input-send-event","arguments":{"events":[{"type":"btn","data":{"button":"left","down":true}}]}}'); Start-Sleep -Milliseconds 250
  Ev('{"execute":"input-send-event","arguments":{"events":[{"type":"btn","data":{"button":"left","down":false}}]}}'); Start-Sleep -Milliseconds 500
}
if($ClickX -ge 0){ ClickAt $ClickX $ClickY }
if($ClickX2 -ge 0){ ClickAt $ClickX2 $ClickY2 }
$qw.WriteLine('{"execute":"screendump","arguments":{"filename":"'+($png -replace '\\','/')+'","format":"png"}}')
Start-Sleep -Seconds 2
$qc.Close(); if($sc){$sc.Close()}; Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
if(Test-Path $png){ Write-Host "shot -> $Out ($((Get-Item $png).Length) bytes)" -ForegroundColor Green }else{ Write-Host "no screenshot produced" -ForegroundColor Red }