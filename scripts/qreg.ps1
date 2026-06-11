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
 '-cpu','max','-m','2048','-vga','std','-display','none',
 '-netdev','user,id=n0','-device','e1000,netdev=n0',
 '-serial','tcp:127.0.0.1:55596,server,nowait','-no-reboot')
$p=Start-Process $qemu -ArgumentList $a -PassThru -WindowStyle Hidden
$sc=$null; foreach($t in 1..30){ try{ $sc=New-Object System.Net.Sockets.TcpClient('127.0.0.1',55596); break }catch{ Start-Sleep -Milliseconds 500 } }
if(-not $sc){ Write-Host 'no boot'; Stop-Process -Id $p.Id -Force; exit 1 }
$ss=$sc.GetStream(); $ss.ReadTimeout=300; $sb=New-Object Text.StringBuilder; $tb=New-Object byte[] 8192
function Drain([int]$ms){ $e=(Get-Date).AddMilliseconds($ms); while((Get-Date) -lt $e){ try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){[void]$sb.Append([Text.Encoding]::ASCII.GetString($tb,0,$n))} }catch{} } }
function Send([string]$cmd){ foreach($ch in ($cmd+"`r").ToCharArray()){ $b=[Text.Encoding]::ASCII.GetBytes([string]$ch); $ss.Write($b,0,$b.Length); $ss.Flush(); Start-Sleep -Milliseconds 170; $ec=""; try{ $n=$ss.Read($tb,0,$tb.Length); if($n -gt 0){ $ec=[Text.Encoding]::ASCII.GetString($tb,0,$n); [void]$sb.Append($ec) } }catch{}; if($ch -ne "`r" -and $ec.Length -eq 0){ $ss.Write($b,0,$b.Length); $ss.Flush(); Start-Sleep -Milliseconds 170; try{ $n2=$ss.Read($tb,0,$tb.Length); if($n2 -gt 0){[void]$sb.Append([Text.Encoding]::ASCII.GetString($tb,0,$n2))} }catch{} } } }
$bd=(Get-Date).AddSeconds(30); while((Get-Date) -lt $bd){ Drain 700; if($sb.ToString() -match 'AUTORUN: done'){break} }
Start-Sleep -Milliseconds 800; Drain 600
Send "linux /exectest"; Drain 6000
Send "linux /selfexe"; Drain 6000
Send "linux /bin/busybox echo busyboxreg17"; Drain 8000
Send "linux /bin/busybox sh -c `"echo shexec17`""; Drain 9000
Send "linux /bin/busybox sort /sorthay.txt"; Drain 9000
Send "linux /bin/busybox wc /rghay.txt"; Drain 9000
Send "linux dynhello"; Drain 7000
Send "linux /mmaploop"; Drain 14000
Send "linux /forktest"; Drain 8000
Send "linux /sockpairtest"; Drain 8000
Send "linux /shmtest"; Drain 8000
Send "linux /fbtest"; Drain 8000
Send "linux /inputtest"; Drain 8000
Send "linux /accesstest"; Drain 6000
Send "compose"; Drain 5000
Send "pgcow"; Drain 5000
Send "pgfork"; Drain 5000
Send "pgsched"; Drain 5000
Send "pgproc"; Drain 5000
Send "pgexec"; Drain 5000
Send "lxproc"; Drain 5000
Send "forkcow"; Drain 5000
Send "coro"; Drain 5000
Send "concurfork"; Drain 5000
Send "dualcow"; Drain 5000
Send "concurdual"; Drain 5000
Send "linux /forkcow"; Drain 8000
Send "linux /forkcow2"; Drain 8000
Send "linux cow:/coforked"; Drain 8000
Send "linux cow:/forkexec"; Drain 8000
Send "linux cow:/forkexec2"; Drain 8000
Send "linux cow:/forkexec3"; Drain 14000
Send "linux cow:/forkexec4"; Drain 18000
Send "linux cow:/forkexec8"; Drain 16000
Send "stackwin"; Drain 4000
Send "linux /usr/bin/rg --version"; Drain 12000
Send "linux /usr/bin/rg NEEDLE /rghay.txt"; Drain 12000
Send "linux /usr/bin/node /thello.js"; Drain 30000
Send "linux /usr/bin/node --version"; Drain 45000
$sc.Close(); Stop-Process -Id $p.Id -Force -EA SilentlyContinue
$txt=$sb.ToString() -replace "`e\[[0-9;]*m",""
[IO.File]::WriteAllText("$root\build\reg_serial.txt",$txt)
$exec=($txt -match 'exec-win-17')
$selfexe=($txt -match 'selfexe-ok-17')
$thello=(($txt -match 'amni-sync:17') -and ($txt -match 'amni-node-js:17'))
$nodever=($txt -match 'v22\.')
$busy=($txt -match 'busyboxreg17')
$shexec=($txt -match 'shexec17')
$dyn=($txt -match 'DYNAMIC ELF, interp=/lib/ld-musl')
$rgver=($txt -match 'ripgrep 14\.')
$rgsearch=($txt -match 'another NEEDLE here')
$mmaploop=($txt -match 'mmaploop-ok-17')
$bbsort=($txt -match 'apple[\s\S]*banana[\s\S]*cherry[\s\S]*pear')
$bbwc=($txt -match '\b5\b\s+\b14\b\s+\b80\b.*rghay')
$fork=(($txt -match 'forktest-child-17') -and ($txt -match 'forktest-parent-17'))
$sockpair=($txt -match 'sockpair-ok-17')
$shm=($txt -match 'shmtest-ok-17')
$fbtest=($txt -match 'fbtest-ok-17')
$inputt=($txt -match 'inputtest-ok-17')
$accesst=($txt -match 'accesstest-ok-17')
$compose=($txt -match 'compose-ok-17')
$pgcow=($txt -match 'pgcow-ok-17')
$pgfork=($txt -match 'pgfork-ok-17')
$pgsched=($txt -match 'pgsched-ok-17')
$pgproc=($txt -match 'pgproc-ok-17')
$pgexec=($txt -match 'pgexec-ok-17')
$lxproc=($txt -match 'lxproc-ok-17')
$forkcow=($txt -match 'forkcow-ok-17')
$forkcowrun=($txt -match 'forkcow-prog-17 isolated')
$forkcow2=($txt -match 'forkcow2-prog-17 isolated')
$coro=($txt -match 'coro-ok-17')
$concurfork=($txt -match 'concurfork-ok-17')
$coforked=($txt -match 'coforked-prog-17 isolated')
$forkexec=(($txt -match 'forkexec-prog-17 launched') -and ($txt -match 'exec-win-17'))
$forkexec2=(($txt -match 'forkexec2-prog-17 launched') -and ($txt -match 'exectest2-arg=argpass17'))
$forkexec3=(($txt -match 'forkexec3-prog-17 launched') -and ($txt -match 'dyn hello: 1\+16=17'))
$forkexec4=(($txt -match 'forkexec4-prog-17 launched') -and ($txt -match 'cowbb17'))
$forkexec8=(($txt -match 'forkexec8-prog-17 launched') -and ($txt -match 'AMNIV=cowenv17'))
$dualcow=($txt -match 'concurstack-ok-17')
$concurdual=($txt -match 'concurdual-ok-17')
$stackwin=($txt -match 'stackwin-ok-17')
Write-Host "=== REGRESSION VERDICT ==="
Write-Host ("exectest exec-win-17 : {0}" -f $exec)
Write-Host ("selfexe self-exe-read: {0}" -f $selfexe)
Write-Host ("node thello all-four : {0}" -f $thello)
Write-Host ("node --version v22   : {0}" -f $nodever)
Write-Host ("busybox echo         : {0}" -f $busy)
Write-Host ("busybox sh execve    : {0}" -f $shexec)
Write-Host ("dynhello ld-musl     : {0}" -f $dyn)
Write-Host ("ripgrep 14 --version : {0}" -f $rgver)
Write-Host ("ripgrep regex search : {0}" -f $rgsearch)
Write-Host ("mmaploop reclaim     : {0}" -f $mmaploop)
Write-Host ("busybox sort         : {0}" -f $bbsort)
Write-Host ("busybox wc           : {0}" -f $bbwc)
Write-Host ("forktest fork+wait4  : {0}" -f $fork)
Write-Host ("sockpair AF_UNIX     : {0}" -f $sockpair)
Write-Host ("shmtest shared-mem   : {0}" -f $shm)
Write-Host ("fbtest /dev/fb0      : {0}" -f $fbtest)
Write-Host ("inputtest evdev      : {0}" -f $inputt)
Write-Host ("accesstest access(2): {0}" -f $accesst)
Write-Host ("compose GUI window   : {0}" -f $compose)
Write-Host ("pgcow CR3-isolation  : {0}" -f $pgcow)
Write-Host ("pgfork exec-isolation: {0}" -f $pgfork)
Write-Host ("pgsched CR3-scheduler: {0}" -f $pgsched)
Write-Host ("pgproc fork-lifecycle: {0}" -f $pgproc)
Write-Host ("pgexec real-prog-fork: {0}" -f $pgexec)
Write-Host ("lxproc live-fork-tbl : {0}" -f $lxproc)
Write-Host ("forkcow cow-lifecycle: {0}" -f $forkcow)
Write-Host ("forkcowrun real-fork : {0}" -f $forkcowrun)
Write-Host ("forkcow2 multi-child : {0}" -f $forkcow2)
Write-Host ("coro full-ctx-switch : {0}" -f $coro)
Write-Host ("concurfork model    : {0}" -f $concurfork)
Write-Host ("coforked cow:-optin : {0}" -f $coforked)
Write-Host ("forkexec fork+execve : {0}" -f $forkexec)
Write-Host ("forkexec2 argv-pass  : {0}" -f $forkexec2)
Write-Host ("forkexec3 dynamic-exe: {0}" -f $forkexec3)
Write-Host ("forkexec4 busybox-exe: {0}" -f $forkexec4)
Write-Host ("forkexec8 envp-pass  : {0}" -f $forkexec8)
Write-Host ("dualcow prog+stack  : {0}" -f $dualcow)
Write-Host ("concurdual complete : {0}" -f $concurdual)
Write-Host ("stackwin 2mib-align : {0}" -f $stackwin)
$all=$exec -and $selfexe -and $thello -and $nodever -and $busy -and $shexec -and $dyn -and $rgver -and $rgsearch -and $mmaploop -and $bbsort -and $bbwc -and $fork -and $sockpair -and $shm -and $fbtest -and $inputt -and $accesst -and $compose -and $pgcow -and $pgfork -and $pgsched -and $pgproc -and $pgexec -and $lxproc -and $forkcow -and $forkcowrun -and $forkcow2 -and $coro -and $concurfork -and $coforked -and $forkexec -and $forkexec2 -and $forkexec3 -and $forkexec4 -and $forkexec8 -and $dualcow -and $concurdual -and $stackwin
Write-Host ("ALL-REG-PASS: {0}" -f $all)


