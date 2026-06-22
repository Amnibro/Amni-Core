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
 '-cpu','max','-m','4096','-vga','std','-display','none',
 '-serial','tcp:127.0.0.1:55881,server,nowait','-qmp','tcp:127.0.0.1:55882,server,nowait','-no-reboot')
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
$sc=$null; foreach($t in 1..30){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55881); break }catch{ Start-Sleep -Milliseconds 500 } }
if(-not $sc){ Write-Host 'no boot'; Stop-Process -Id $p.Id -Force; exit 1 }
$ss=$sc.GetStream(); $ss.ReadTimeout=300; $sb=New-Object Text.StringBuilder; $tb=New-Object byte[] 8192
function Drain([int]$ms){ $e=(Get-Date).AddMilliseconds($ms); while((Get-Date) -lt $e){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$sb.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{} } }
$qc=$null; foreach($t in 1..30){ try{ $qc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55882); break }catch{ Start-Sleep -Milliseconds 500 } }
$qbuf=New-Object byte[] 65536; $qs=$null
function QmpSend([string]$json){ if(-not $qs){return ''} $b=[Text.Encoding]::ASCII.GetBytes($json+"`r`n"); $qs.Write($b,0,$b.Length); Start-Sleep -Milliseconds 350; $out=''; try{ $n=$qs.Read($qbuf,0,$qbuf.Length); if($n -gt 0){ $out=[Text.Encoding]::ASCII.GetString($qbuf,0,$n) } }catch{}; return $out }
if($qc){ $qs=$qc.GetStream(); $qs.ReadTimeout=2000; [void](QmpSend '{"execute":"qmp_capabilities"}') } else { Write-Host "(no QMP)"; Stop-Process -Id $p.Id -Force; exit 1 }
function Regs(){ $r=QmpSend '{"execute":"human-monitor-command","arguments":{"command-line":"info registers"}}'; return $r }
function GReg([string]$txt,[string]$name){ $m=[regex]::Match($txt,$name+'=([0-9A-Fa-f]{16})'); if($m.Success){return $m.Groups[1].Value}; $m=[regex]::Match($txt,$name+'=([0-9A-Fa-f]{8,16})'); if($m.Success){return $m.Groups[1].Value}; return '' }
# let wine reach the post-wait4 spin
$bd=(Get-Date).AddSeconds(62); while((Get-Date) -lt $bd){ Drain 700 }
$txt=$sb.ToString() -replace "`e\[[0-9;]*m",""
[IO.File]::WriteAllText("$root\build\spin_serial.txt",$txt)
# sample registers 3x, ~1.5s apart, to see if RIP is spinning in a tight range
$samples=@()
foreach($i in 1..3){ $r=Regs; $rip=GReg $r 'RIP'; $rsp=GReg $r 'RSP'; $rfl=([regex]::Match($r,'RFL=([0-9A-Fa-f]+)')).Groups[1].Value; $samples+=[pscustomobject]@{rip=$rip;rsp=$rsp;rfl=$rfl;raw=$r}; Write-Host ("sample{0}: RIP={1} RSP={2} RFL={3}" -f $i,$rip,$rsp,$rfl); Start-Sleep -Milliseconds 1500; Drain 200 }
$last=$samples[-1]
[IO.File]::WriteAllText("$root\build\spin_regs.txt",($samples | ForEach-Object { $_.raw }) -join "`n----`n")
function Dump([string]$name,[string]$hex,[int64]$off,[int]$sz){ if(-not $hex){return}; $v=[Convert]::ToUInt64($hex,16); if($v -gt 0x800000000000 -or $v -lt 0x1000){ Write-Host ("  {0}: skip 0x{1:X}" -f $name,$v); return }; $b=[int64]$v+$off; if($b -lt 0){$b=0}; $f="$root/build/$name.bin"; if(Test-Path $f){Remove-Item $f -Force}; [void](QmpSend ('{"execute":"pmemsave","arguments":{"val":'+$b+',"size":'+$sz+',"filename":"'+($f -replace '\\','/')+'"}}')); Start-Sleep -Milliseconds 350; Write-Host ("  {0}: {1} bytes @0x{2:X}" -f $name,(&{if(Test-Path $f){(Get-Item $f).Length}else{0}}),$b) }
Dump 'spin_code' $last.rip -32 160
Dump 'spin_stack' $last.rsp -64 512
if($qc){ $qc.Close() }; $sc.Close(); Stop-Process -Id $p.Id -Force -EA SilentlyContinue
Start-Sleep -Milliseconds 300
Write-Host ("leftover qemu: "+((Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Measure-Object).Count))
