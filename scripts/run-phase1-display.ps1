$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
Set-Location $root
$bin=Join-Path $root 'build\phase1_amd_bootstrap.exe'
if(-not (Test-Path $bin)){
  if(Get-Command clang -ErrorAction SilentlyContinue){
    clang -O2 -Wall -Wextra -Iinclude -o $bin `
      'src\kernel\phase1_amd_bootstrap.c' `
      'src\kernel\pipeline_phase1.c' `
      'src\kernel\backend.c' `
      'src\kernel\pci_sim.c' `
      'src\kernel\pci_real.c' `
      'src\kernel\mmio_sim.c' `
      'src\kernel\mmio_real.c' `
      'src\kernel\ring_buffer.c' `
      'src\kernel\framebuffer_ppm.c'
  }else{
    Write-Host '[ERROR] clang not found in PATH'
    exit 1
  }
}
& $bin
if($LASTEXITCODE -ne 0){exit $LASTEXITCODE}
$img=Join-Path $root 'build\phase1_display.ppm'
if(Test-Path $img){
  Write-Host "[OK] Opening $img"
  Start-Process $img
}else{
  Write-Host '[WARN] display artifact not found'
}
