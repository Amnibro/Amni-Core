<#
.SYNOPSIS
  Boot Amni-Core in QEMU, type a shell command via the QEMU monitor (sendkey),
  and assert the program's output appears on COM1 serial. End-to-end "it boots
  AND runs programs" proof on the real boot path.
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\boot_exec_test.ps1 -Cmd "run hello.elf" -Expect "Hello from Amni-Core"
#>
param(
  [string]$Cmd = "run hello.elf",
  [string]$CmdSeq = "",
  [string]$Expect = "Hello from Amni-Core",
  [int]$BootWait = 18,
  [int]$AfterTypeWait = 6,
  [int]$MonPort = 55557,
  [string]$Root = "$PSScriptRoot\.."
)
$ErrorActionPreference = 'Stop'
$Root   = (Resolve-Path $Root).Path
$qemu   = "C:\Program Files\qemu\qemu-system-x86_64.exe"
$code   = "C:\Program Files\qemu\share\edk2-x86_64-code.fd"
$varsTpl= "C:\Program Files\qemu\share\edk2-i386-vars.fd"
$boot   = Join-Path $Root 'build\efi_boot'
$serial = Join-Path $Root 'build\serial.log'
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 400
$codeLocal = Join-Path $Root 'build\efi_code.fd'; Copy-Item $code $codeLocal -Force
$vars = Join-Path $Root 'build\efi_vars.fd'; Copy-Item $varsTpl $vars -Force
if(Test-Path $serial){ Remove-Item $serial -Force }

$qargs = @('-machine','q35',
  '-drive',"if=pflash,format=raw,readonly=on,file=$codeLocal",
  '-drive',"if=pflash,format=raw,file=$vars",
  '-drive',"file=fat:rw:$boot,format=raw",
  '-m','512M','-vga','std','-display','none',
  '-serial',"file:$serial",
  '-monitor',"tcp:127.0.0.1:$MonPort,server,nowait",
  '-no-reboot')
Write-Host "Booting (monitor tcp:$MonPort)..." -ForegroundColor Cyan
$p = Start-Process -FilePath $qemu -ArgumentList $qargs -PassThru -WindowStyle Hidden

# wait for boot-complete in serial
$bootedAt = $null; $deadline=(Get-Date).AddSeconds($BootWait)
while((Get-Date) -lt $deadline){
  if((Test-Path $serial) -and (Select-String -Path $serial -SimpleMatch 'Boot complete' -Quiet)){ $bootedAt=Get-Date; break }
  Start-Sleep -Milliseconds 500
}
if(-not $bootedAt){ Write-Host "FAIL: never saw 'Boot complete'." -ForegroundColor Red; Stop-Process -Id $p.Id -Force; exit 1 }
# autorun opens + focuses a Terminal window; wait for it to finish so typing lands there
Write-Host "Boot complete; waiting for autorun (opens the terminal)..."
$ad=(Get-Date).AddSeconds(10)
while((Get-Date) -lt $ad){ if(Select-String -Path $serial -SimpleMatch 'AUTORUN: done' -Quiet){ break }; Start-Sleep -Milliseconds 400 }
Start-Sleep -Seconds 2

# map command string -> qemu sendkey tokens
function To-Keys([string]$s){
  $out=@()
  foreach($ch in $s.ToCharArray()){
    switch -regex ([string]$ch){
      '[a-z0-9]' { $out += [string]$ch }
      '[A-Z]'    { $out += "shift-"+([string]$ch).ToLower() }
      ' '        { $out += 'spc' }
      '\.'       { $out += 'dot' }
      '-'        { $out += 'minus' }
      '_'        { $out += 'shift-minus' }
      '/'        { $out += 'slash' }
      default    { }
    }
  }
  $out
}
$client = New-Object System.Net.Sockets.TcpClient('127.0.0.1',$MonPort)
$stream = $client.GetStream(); $w = New-Object System.IO.StreamWriter($stream); $w.AutoFlush=$true
Start-Sleep -Milliseconds 300
# terminal is already open + focused (autorun); type straight into it
$cmdList = if($CmdSeq){ $CmdSeq -split ';;' } else { @($Cmd) }
foreach($cmd in $cmdList){
  $keys = @(To-Keys $cmd) + @('ret')
  Write-Host "Typing via monitor: '$cmd'  ($($keys.Count) keys)"
  foreach($k in $keys){ $w.WriteLine("sendkey $k"); Start-Sleep -Milliseconds 120 }
  Start-Sleep -Seconds 2
}
$w.Close(); $client.Close()

Write-Host "Waiting ${AfterTypeWait}s for execution..."
Start-Sleep -Seconds $AfterTypeWait
Stop-Process -Id $p.Id -Force; Start-Sleep -Milliseconds 300

$log = if(Test-Path $serial){ Get-Content $serial -Raw } else { '' }
$kbCounter = ($log | Select-String -Pattern 'kb=(\d+)' -AllMatches).Matches | ForEach-Object { [int]$_.Groups[1].Value } | Measure-Object -Maximum
Write-Host "=== verdict ===" -ForegroundColor Cyan
Write-Host ("  max kb= counter seen : {0}" -f $kbCounter.Maximum)
if($log -match [regex]::Escape($Expect)){
  Write-Host "PASS: program output '$Expect' appeared on serial." -ForegroundColor Green; exit 0
}else{
  Write-Host "FAIL: '$Expect' not found on serial." -ForegroundColor Red
  Write-Host "--- serial tail ---"; if(Test-Path $serial){ Get-Content $serial -Tail 20 }
  exit 1
}
