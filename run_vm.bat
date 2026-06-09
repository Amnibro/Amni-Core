@echo off
setlocal
pushd "%~dp0"
set "QEMU_EXE="
set "FW_CODE="
set "FW_VARS=build\edk2-x86_64-vars.fd"
set "QEMU_SHARE=C:\Program Files\qemu\share"
echo === Amni-Core GPU OS VM Launcher ===
echo.
echo [1/5] Locating QEMU...
where qemu-system-x86_64.exe >nul 2>nul && set "QEMU_EXE=qemu-system-x86_64.exe"
if not defined QEMU_EXE if exist "C:\Program Files\qemu\qemu-system-x86_64.exe" set "QEMU_EXE=C:\Program Files\qemu\qemu-system-x86_64.exe"
if not defined QEMU_EXE if exist "C:\Program Files\qemu\qemu-system-x86_64w.exe" set "QEMU_EXE=C:\Program Files\qemu\qemu-system-x86_64w.exe"
if not defined QEMU_EXE (
    echo [ERROR] QEMU x86_64 not found. Install: winget install SoftwareFreedomConservancy.QEMU
    pause & exit /b 1
)
echo   OK: %QEMU_EXE%
echo [2/5] Locating UEFI firmware...
if exist "%QEMU_SHARE%\edk2-x86_64-code.fd" set "FW_CODE=%QEMU_SHARE%\edk2-x86_64-code.fd"
if not defined FW_CODE if exist "OVMF.fd" (
    set "FW_CODE=OVMF.fd"
    set "FW_MODE=bios"
)
if not defined FW_CODE (
    echo [ERROR] No UEFI firmware found. Expected edk2-x86_64-code.fd in %QEMU_SHARE%
    pause & exit /b 1
)
echo   OK: %FW_CODE%
echo [3/5] Preparing UEFI vars store...
if not exist "%FW_VARS%" (
    echo   Creating blank NVRAM vars file 256KB...
    fsutil file createnew "%FW_VARS%" 262144 >nul
)
echo   OK: %FW_VARS%
echo [4/5] Checking EFI binary...
if not exist "build\BOOTX64.EFI" (
    echo [ERROR] build\BOOTX64.EFI not found. Build with: make efi
    pause & exit /b 1
)
mkdir build\efi_boot\EFI\BOOT 2>nul
copy build\BOOTX64.EFI build\efi_boot\EFI\BOOT\BOOTX64.EFI >nul
echo   OK: build\efi_boot\EFI\BOOT\BOOTX64.EFI
echo [4b/5] Building + staging guest programs...
clang -target x86_64-unknown-linux-elf -nostdlib -static-pie -fpie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -O2 -Iprograms -o build\hello.elf programs\crt0_amni.c programs\hello.c 2>nul
mkdir build\efi_boot\EFI\amni\programs 2>nul
if exist build\hello.elf copy build\hello.elf build\efi_boot\EFI\amni\programs\hello.elf >nul
if exist build\hello.elf (echo   OK: \EFI\amni\programs\hello.elf) else (echo   [WARN] hello.elf not built -- 'run hello.elf' unavailable)
if exist build\hellowin.exe copy build\hellowin.exe build\efi_boot\EFI\amni\programs\hellowin.exe >nul
if exist build\hellowin.exe (echo   OK: \EFI\amni\programs\hellowin.exe ^(wine hellowin.exe^))
clang -target x86_64-apple-macos11 -nostdlib -ffreestanding -fPIC -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -Wl,-e,_start -Wl,-no_fixup_chains -O2 -Iprograms -o build\hellomac programs\crt0_mac.c programs\hello_mac.c 2>nul
if exist build\hellomac copy build\hellomac build\efi_boot\EFI\amni\programs\hellomac >nul
if exist build\hellomac (echo   OK: \EFI\amni\programs\hellomac ^(mac hellomac^))
echo [5/5] Launching QEMU...
echo.
if defined FW_MODE (
    "%QEMU_EXE%" -bios "%FW_CODE%" -drive file=fat:rw:build/efi_boot,format=raw -m 2048M -device VGA,edid=on,xres=1440,yres=900,vgamem_mb=32 -serial stdio -usb -device usb-tablet -device usb-kbd -name "Amni-Core GPU OS"
) else (
    "%QEMU_EXE%" -drive if=pflash,format=raw,readonly=on,file="%FW_CODE%" -drive if=pflash,format=raw,file="%FW_VARS%" -drive file=fat:rw:build/efi_boot,format=raw -m 2048M -device VGA,edid=on,xres=1440,yres=900,vgamem_mb=32 -serial stdio -usb -device usb-tablet -device usb-kbd -name "Amni-Core GPU OS"
)
popd
endlocal
