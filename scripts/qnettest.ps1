$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
$ser="$root\build\boot_nettest.txt"
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue|Stop-Process -Force
Start-Sleep -Milliseconds 400
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
$a=@('-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=fat:rw:$root\build\efi_boot,format=raw",
 '-m','4096','-vga','std','-display','none','-device','qemu-xhci,id=xhci','-device','usb-tablet,bus=xhci.0',
 '-netdev','user,id=n0','-device','e1000,netdev=n0',
 '-serial','tcp:127.0.0.1:55596,server,nowait','-no-reboot')
$p=$null
try {
  $p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
  $sc=$null; foreach($t in 1..40){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55596); break }catch{ Start-Sleep -Milliseconds 500 } }
  if(-not $sc){ Write-Host 'no boot'; exit 1 }
  $ss=$sc.GetStream(); $ss.ReadTimeout=300; $sb=New-Object Text.StringBuilder; $tb=New-Object byte[] 8192
  $e=(Get-Date).AddSeconds(30); while((Get-Date) -lt $e){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$sb.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{} }
  $sc.Close()
  ($sb.ToString() -replace "`e\[[0-9;]*m","") | Out-File -FilePath $ser -Encoding utf8
} finally {
  if($p){ Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue }
  Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue|Stop-Process -Force
  Start-Sleep -Milliseconds 400
  Write-Host "POST qemu=$((Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue|Measure-Object).Count)"
}
Write-Host "=== SNP / NET-TEST ==="
(Get-Content $ser -Raw | Select-String -Pattern 'SNP:[^\r\n]*|NET-TEST:[^\r\n]*|Example Domain' -AllMatches).Matches.Value | Select-Object -First 20
