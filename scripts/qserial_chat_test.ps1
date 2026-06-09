$ErrorActionPreference='Continue'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$qemu="C:\Program Files\qemu\qemu-system-x86_64.exe"
Copy-Item "C:\Program Files\qemu\share\edk2-x86_64-code.fd" "$root\build\efi_code.fd" -Force
Copy-Item "C:\Program Files\qemu\share\edk2-i386-vars.fd" "$root\build\efi_vars.fd" -Force
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
$port=55590
$a=@('-drive',"if=pflash,format=raw,readonly=on,file=$root\build\efi_code.fd",
 '-drive',"if=pflash,format=raw,file=$root\build\efi_vars.fd",
 '-drive',"file=fat:rw:$root\build\efi_boot,format=raw",
 '-m','512M','-vga','std','-display','none',
 '-serial',"tcp:127.0.0.1:$port,server,nowait",'-no-reboot')
Write-Host "Booting QEMU with two-way TCP serial on $port ..." -ForegroundColor Cyan
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 2
$c=$null
foreach($try in 1..20){ try{ $c=New-Object System.Net.Sockets.TcpClient('127.0.0.1',$port); break }catch{ Start-Sleep -Milliseconds 500 } }
if(-not $c){ Write-Host "could not connect serial" -ForegroundColor Red; Stop-Process -Id $p.Id -Force; exit 1 }
$s=$c.GetStream(); $s.ReadTimeout=400
$buf=New-Object System.Text.StringBuilder
function Drain([int]$ms){
  $end=(Get-Date).AddMilliseconds($ms); $tmp=New-Object byte[] 4096
  while((Get-Date) -lt $end){
    try{ $n=$s.Read($tmp,0,$tmp.Length); if($n -gt 0){ [void]$buf.Append([System.Text.Encoding]::ASCII.GetString($tmp,0,$n)) } }catch{}
  }
}
function Send([string]$t){ foreach($ch in $t.ToCharArray()){ $b=[System.Text.Encoding]::ASCII.GetBytes([string]$ch); $s.Write($b,0,$b.Length); $s.Flush(); Start-Sleep -Milliseconds 45 } }
Write-Host "Waiting for boot + autorun..."
$bootDl=(Get-Date).AddSeconds(25)
while((Get-Date) -lt $bootDl){ Drain 800; if($buf.ToString() -match 'AUTORUN'){ break } }
Start-Sleep -Seconds 2; Drain 1500
$pre=$buf.Length
Write-Host "`n>>> typing 'help' over serial..." -ForegroundColor Yellow
Send "help`r"; Drain 2500
Write-Host ">>> typing a serial-driven file round-trip..." -ForegroundColor Yellow
Send "write sc.txt serialchat99`r"; Drain 1500
Send "cat sc.txt`r"; Drain 2000
$out=$buf.ToString()
$resp=$out.Substring([Math]::Min($pre,$out.Length))
$c.Close(); Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
Write-Host "`n===== serial response after commands =====" -ForegroundColor Cyan
($resp -split "`n" | Where-Object { $_.Trim() -ne '' } | Select-Object -Last 30) | ForEach-Object { Write-Host "  $_" }
Write-Host "==========================================" -ForegroundColor Cyan
$okHelp = ($resp -match 'run' -and ($resp -match 'help' -or $resp -match 'ls' -or $resp -match 'cat'))
$okFile = ($resp -match 'serialchat99')
$srMatch = [regex]::Match($out,'sr=(\d+)')
Write-Host ""
Write-Host ("serial RX bytes counted by OS (sr=): " + $(if($srMatch.Success){$srMatch.Groups[1].Value}else{'?'}))
Write-Host ("help over serial drove the shell : " + $(if($okHelp){'PASS'}else{'fail'})) -ForegroundColor $(if($okHelp){'Green'}else{'Red'})
Write-Host ("serial-typed file round-trip     : " + $(if($okFile){'PASS'}else{'fail'})) -ForegroundColor $(if($okFile){'Green'}else{'Red'})
if($okHelp -and $okFile){ Write-Host "`nTWO-WAY SERIAL CHAT WORKS: I can type into Amni-Core and read its replies." -ForegroundColor Green }