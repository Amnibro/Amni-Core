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
 '-serial','tcp:127.0.0.1:55871,server,nowait','-qmp','tcp:127.0.0.1:55872,server,nowait','-no-reboot')
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
$sc=$null; foreach($t in 1..30){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55871); break }catch{ Start-Sleep -Milliseconds 500 } }
if(-not $sc){ Write-Host 'no boot'; Stop-Process -Id $p.Id -Force; exit 1 }
$ss=$sc.GetStream(); $ss.ReadTimeout=300; $sb=New-Object Text.StringBuilder; $tb=New-Object byte[] 8192
function Drain([int]$ms){ $e=(Get-Date).AddMilliseconds($ms); while((Get-Date) -lt $e){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$sb.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{} } }
$qc=$null; foreach($t in 1..30){ try{ $qc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55872); break }catch{ Start-Sleep -Milliseconds 500 } }
$qbuf=New-Object byte[] 8192; $qs=$null
function QmpSend([string]$json){ if(-not $qs){return ''} $b=[Text.Encoding]::ASCII.GetBytes($json+"`r`n"); $qs.Write($b,0,$b.Length); Start-Sleep -Milliseconds 300; try{ $n=$qs.Read($qbuf,0,$qbuf.Length); if($n -gt 0){ return [Text.Encoding]::ASCII.GetString($qbuf,0,$n) } }catch{}; return '' }
if($qc){ $qs=$qc.GetStream(); $qs.ReadTimeout=2000; [void](QmpSend '{"execute":"qmp_capabilities"}') } else { Write-Host "(QMP unavailable -- serial-only)" }
$bd=(Get-Date).AddSeconds(70); $faulted=$false
while((Get-Date) -lt $bd){ Drain 700; if($sb.ToString() -match 'X64 Exception'){ $faulted=$true; break } }
Drain 1500
$txt=$sb.ToString() -replace "`e\[[0-9;]*m",""
[IO.File]::WriteAllText("$root\build\dx_serial.txt",$txt)
$rip=([regex]::Match($txt,'RIP  - ([0-9A-Fa-f]{16})')).Groups[1].Value
$rsp=([regex]::Match($txt,'RSP - ([0-9A-Fa-f]{16})')).Groups[1].Value
$rax=([regex]::Match($txt,'RAX  - ([0-9A-Fa-f]{16})')).Groups[1].Value
Write-Host ("faulted={0} RIP={1} RSP={2} RAX={3}" -f $faulted,$rip,$rsp,$rax)
function Dump([string]$name,[string]$hex,[int64]$off,[int]$sz){ if(-not $hex){return}; $v=[Convert]::ToUInt64($hex,16); if($v -gt 0x800000000000){ Write-Host ("  {0}: skipped (addr 0x{1:X} out of range)" -f $name,$v); return }; $b=[int64]$v+$off; $f="$root/build/$name.bin"; if(Test-Path $f){Remove-Item $f -Force}; [void](QmpSend ('{"execute":"pmemsave","arguments":{"val":'+$b+',"size":'+$sz+',"filename":"'+($f -replace '\\','/')+'"}}')); Start-Sleep -Milliseconds 350; Write-Host ("  {0}: {1} bytes @0x{2:X}" -f $name,(&{if(Test-Path $f){(Get-Item $f).Length}else{0}}),$b) }
if($qs){ if($rip){ Dump 'fcode_p' $rip -16 128 }; if($rsp){ Dump 'fstack' $rsp -64 4096 }; if($rax){ Dump 'fsrc' $rax -32 96 } }
if($qc){ $qc.Close() }; $sc.Close(); Stop-Process -Id $p.Id -Force -EA SilentlyContinue
