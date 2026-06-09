<#
.SYNOPSIS
  Headless QEMU boot smoke-test of build\efi_boot via OVMF, capturing COM1 serial.
.DESCRIPTION
  Boots the assembled EFI tree in QEMU with no GUI, logs the kernel's serial
  diagnostics to build\serial.log, kills QEMU after -Seconds, prints the log.
  A clean boot reaches the shell/desktop without a panic/reset loop.
#>
param(
  [int]$Seconds = 30,
  [string]$Root = "$PSScriptRoot\.."
)
$ErrorActionPreference = 'Stop'
$Root   = (Resolve-Path $Root).Path
$qemu   = "C:\Program Files\qemu\qemu-system-x86_64.exe"
$code   = "C:\Program Files\qemu\share\edk2-x86_64-code.fd"
$varsTpl= "C:\Program Files\qemu\share\edk2-i386-vars.fd"
$boot   = Join-Path $Root 'build\efi_boot'
$vars   = Join-Path $Root 'build\efi_vars.fd'
$serial = Join-Path $Root 'build\serial.log'
foreach($p in @($qemu,$code,$varsTpl)){ if(-not (Test-Path $p)){ Write-Host "MISSING: $p" -ForegroundColor Red; exit 1 } }
if(-not (Test-Path (Join-Path $boot 'EFI\BOOT\BOOTX64.EFI'))){ Write-Host "Run scripts/build_all.sh first." -ForegroundColor Red; exit 1 }
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 400
# copy firmware into the (space-free) build dir: Start-Process arg-splitting mangles 'C:\Program Files\'
$codeLocal = Join-Path $Root 'build\efi_code.fd'
Copy-Item $code $codeLocal -Force
Copy-Item $varsTpl $vars -Force
if(Test-Path $serial){ Remove-Item $serial -Force }
$qerr = Join-Path $Root 'build\qemu_err.log'
if(Test-Path $qerr){ Remove-Item $qerr -Force }

$qargs = @(
  '-drive',"if=pflash,format=raw,readonly=on,file=$codeLocal",
  '-drive',"if=pflash,format=raw,file=$vars",
  '-drive',"file=fat:rw:$boot,format=raw",
  '-m','512M',
  '-vga','std',
  '-display','none',
  '-serial',"file:$serial",
  '-no-reboot'
)
Write-Host "Booting QEMU headless for $Seconds s (serial -> $serial)..." -ForegroundColor Cyan
$p = Start-Process -FilePath $qemu -ArgumentList $qargs -PassThru -WindowStyle Hidden -RedirectStandardError $qerr
$deadline = (Get-Date).AddSeconds($Seconds)
while(-not $p.HasExited -and (Get-Date) -lt $deadline){ Start-Sleep -Milliseconds 500 }
if(-not $p.HasExited){ Write-Host "Time up, stopping QEMU (pid $($p.Id))."; Stop-Process -Id $p.Id -Force; Start-Sleep -Milliseconds 300 }
else {
  Write-Host "QEMU exited on its own (code $($p.ExitCode))."
  if((Test-Path $qerr) -and (Get-Item $qerr).Length -gt 0){ Write-Host "--- qemu stderr ---" -ForegroundColor Yellow; Get-Content $qerr | Select-Object -First 8 }
}
if(-not (Test-Path $serial)){ Write-Host "FAIL: no serial output captured" -ForegroundColor Red; exit 1 }
$log = Get-Content $serial
$bootComplete = [bool]($log | Select-String -SimpleMatch 'Boot complete')
$gop          = [bool]($log | Select-String -SimpleMatch 'GOP ok')
$frames       = $log | Select-String -Pattern '^F=(\d+)' -AllMatches
$lastFrame    = if($frames){ [int]($frames | Select-Object -Last 1).Matches.Groups[1].Value } else { 0 }
# autorun runs INSIDE the main loop across many frames; its completion proves
# the loop spins even when the debug F= heartbeat is gated off (gSerialDebug).
$autorunDone  = [bool]($log | Select-String -SimpleMatch 'AUTORUN: done')
# real panics only - exclude benign "reset"/"Resetting" keyboard lines
$panics = $log | Select-String -Pattern 'panic|PANIC|ASSERT|FATAL|EXCEPTION|#PF|#GP' | Where-Object { $_ -notmatch 'reset' }
Write-Host "=== boot smoke verdict ==="
Write-Host ("  splash+subsystems : {0}" -f ($(if($log | Select-String -SimpleMatch 'Boot Sequence'){'yes'}else{'no'})))
Write-Host ("  Boot complete     : {0}" -f ($(if($bootComplete){'yes'}else{'no'})))
Write-Host ("  GOP graphical     : {0}" -f ($(if($gop){'yes'}else{'no'})))
Write-Host ("  main loop alive   : F={0}{1}" -f $lastFrame,$(if($autorunDone){' (autorun completed)'}else{''}))
Write-Host ("  real panics       : {0}" -f $panics.Count)
$sfs = [bool]($log | Select-String -SimpleMatch 'EFI SFS: OK')
$progs = ($log | Select-String -Pattern 'execution is WORKING|\.exe running on Amni-Core|Mach-O running on Amni-Core').Count
Write-Host ("  filesystem mounted: {0}" -f ($(if($sfs){'yes'}else{'no'})))
Write-Host ("  autorun programs  : {0} ran" -f $progs)
if($bootComplete -and $gop -and ($lastFrame -gt 100 -or $autorunDone) -and $panics.Count -eq 0){
  Write-Host "PASS: booted to graphical shell and ran a stable main loop." -ForegroundColor Green; exit 0
} else {
  Write-Host "FAIL: boot did not reach a stable graphical shell. Full log: $serial" -ForegroundColor Red
  Write-Host "--- last 25 serial lines ---"; $log | Select-Object -Last 25; exit 1
}
