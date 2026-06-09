@echo off
setlocal
pushd "%~dp0"
set "VBOX="
set "VM=Amni-Core"
set "VDI_PATH=%CD%\build\amni_efi.vdi"
where VBoxManage.exe >nul 2>nul && set "VBOX=VBoxManage.exe"
if not defined VBOX if exist "C:\Program Files\Oracle\VirtualBox\VBoxManage.exe" set "VBOX=C:\Program Files\Oracle\VirtualBox\VBoxManage.exe"
if not defined VBOX (
    echo [ERROR] VirtualBox not found.
    echo Install: winget install Oracle.VirtualBox
    echo Then run: setup_vbox.bat
    pause & exit /b 1
)
"%VBOX%" showvminfo "%VM%" >nul 2>nul
if %ERRORLEVEL% neq 0 (
    echo [ERROR] VM not found. Run setup_vbox.bat first.
    pause & exit /b 1
)
echo === Amni-Core VirtualBox Launcher ===
echo.
echo [1/4] Rebuilding EFI binary...
make efi
if %ERRORLEVEL% neq 0 (
    echo [WARN] make efi failed -- using existing build\BOOTX64.EFI if available
)
if not exist "build\BOOTX64.EFI" (
    echo [ERROR] build\BOOTX64.EFI not found. Build first!
    pause & exit /b 1
)
echo [2/4] Updating disk image...
"%VBOX%" storageattach "%VM%" --storagectl "SATA" --port 0 --device 0 --type hdd --medium none 2>nul
"%VBOX%" closemedium disk "%VDI_PATH%" 2>nul
python scripts\make_efi_disk.py
if %ERRORLEVEL% neq 0 (echo [ERROR] Disk image failed. & pause & exit /b 1)
if exist "%VDI_PATH%" del "%VDI_PATH%"
"%VBOX%" convertfromraw build\amni_efi.img "%VDI_PATH%" --format VDI
echo [3/4] Attaching fresh disk...
"%VBOX%" storageattach "%VM%" --storagectl "SATA" --port 0 --device 0 --type hdd --medium "%VDI_PATH%"
echo [4/4] Launching VM...
echo.
"%VBOX%" setextradata "%VM%" VBoxInternal2/EfiGraphicsResolution 1440x900 >nul 2>nul
"%VBOX%" startvm "%VM%" --type gui
popd
endlocal
