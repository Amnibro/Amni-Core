param([int]$Secs=180,[int]$Mem=3072)
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Seconds 1
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
$Out="$root\build\qemu_serial_r258.txt"
if(Test-Path $Out){Remove-Item $Out -Force}
$img="$root\build\amni_efi.img"
$a=@('-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=$img,format=raw,if=virtio",
 '-m',"$Mem",'-vga','std','-display','none',
 '-serial','tcp:127.0.0.1:55670,server,nowait','-no-reboot')
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
Write-Host "qemu pid=$($p.Id)"
$sc=$null
foreach($t in 1..50){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55670); Write-Host "serial TCP ok ($t)"; break }catch{ Start-Sleep -Milliseconds 400 } }
$buf=New-Object System.Text.StringBuilder
if($sc){
  $ss=$sc.GetStream(); $ss.ReadTimeout=300; $end=(Get-Date).AddSeconds($Secs); $tb=New-Object byte[] 8192
  while((Get-Date) -lt $end){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$buf.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{} }
  $sc.Close()
} else { Write-Host "WARN: no serial" }
($buf.ToString() -replace "`e\[[0-9;=]*[A-Za-z]","") | Out-File -FilePath $Out -Encoding utf8
if($p -and -not $p.HasExited){ Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue }
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Write-Host "captured $($buf.Length) bytes -> $Out"
