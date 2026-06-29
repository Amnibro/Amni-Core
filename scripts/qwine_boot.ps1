param([int]$Secs=45,[string]$Out="$PSScriptRoot\..\build\wine_boot_serial.txt",[string]$Accel="")
$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
function Qcount { (Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Measure-Object).Count }
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 300
if((Qcount) -ne 0){ Write-Host "PRE: qemu still alive, abort"; exit 1 }
Write-Host "PRE qemu count=0 ok"
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
$a=@('-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=fat:rw:$root\build\efi_boot,format=raw",
 '-m','1024','-vga','std','-display','none',
 '-serial','tcp:127.0.0.1:55598,server,nowait','-no-reboot')
if($Accel){ $a += @('-accel',$Accel) }
$p=$null
try {
  $p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
  $sc=$null; foreach($t in 1..30){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55598); break }catch{ Start-Sleep -Milliseconds 500 } }
  if(-not $sc){ Write-Host "no boot"; exit 1 }
  $ss=$sc.GetStream(); $ss.ReadTimeout=300; $buf=New-Object System.Text.StringBuilder
  $end=(Get-Date).AddSeconds($Secs); $t=New-Object byte[] 8192
  while((Get-Date) -lt $end){ try{ $n=$ss.Read($t,0,$t.Length); if($n -gt 0){[void]$buf.Append([Text.Encoding]::ASCII.GetString($t,0,$n))} }catch{} }
  $sc.Close()
  $txt=$buf.ToString() -replace "`e\[[0-9;]*m",""
  $txt | Out-File -FilePath $Out -Encoding utf8
  Write-Host "captured $($buf.Length) bytes -> $Out"
} finally {
  if($p){ Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue }
  Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
  Start-Sleep -Milliseconds 300
  Write-Host "POST qemu count=$(Qcount)"
}
