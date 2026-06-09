@echo off
setlocal
pushd "%~dp0"
set "VBOX="
set "VM=Amni-Core"
where VBoxManage.exe >nul 2>nul && set "VBOX=VBoxManage.exe"
if not defined VBOX if exist "C:\Program Files\Oracle\VirtualBox\VBoxManage.exe" set "VBOX=C:\Program Files\Oracle\VirtualBox\VBoxManage.exe"
if not defined VBOX (
    echo [ERROR] VirtualBox not found.
    echo Install: winget install Oracle.VirtualBox
    pause & exit /b 1
)
echo === Amni-Core VirtualBox Setup ===
echo.
echo [1/5] Checking existing VM...
"%VBOX%" showvminfo "%VM%" >nul 2>nul
if %ERRORLEVEL%==0 (
    echo   VM exists. Recreate? [Y/N]
    choice /c YN /n
    if errorlevel 2 goto :skip_create
    "%VBOX%" controlvm "%VM%" poweroff >nul 2>nul
    timeout /t 2 /nobreak >nul
    "%VBOX%" unregistervm "%VM%" --delete >nul 2>nul
    rd /s /q "%USERPROFILE%\VirtualBox VMs\%VM%" 2>nul
    echo   Removed old VM and directory.
)
echo [2/5] Creating VM...
"%VBOX%" createvm --name "%VM%" --ostype Other_64 --register
if %ERRORLEVEL% neq 0 (echo [ERROR] Failed to create VM. & pause & exit /b 1)
echo [3/5] Configuring: 2GB RAM, EFI, USB tablet mouse...
:retry_modify
"%VBOX%" modifyvm "%VM%" --memory 2048 --vram 128 --cpus 2 --firmware efi64 --graphicscontroller vboxsvga --mouse usbtablet --keyboard ps2 --audio-enabled off --usb on --usbehci on --usbxhci off
if %ERRORLEVEL% neq 0 (
    echo   VM locked, retrying in 2 seconds...
    timeout /t 2 /nobreak >nul
    goto :retry_modify
)
"%VBOX%" setextradata "%VM%" VBoxInternal2/EfiGraphicsResolution 1440x900
"%VBOX%" setextradata "%VM%" GUI/ScaleFactor 1.0
echo [4/5] Creating FAT disk image...
if not exist "build\BOOTX64.EFI" (
    echo [ERROR] build\BOOTX64.EFI not found. Build first!
    pause & exit /b 1
)
python scripts\make_efi_disk.py
if %ERRORLEVEL% neq 0 (echo [ERROR] Disk image creation failed. & pause & exit /b 1)
if exist "build\amni_efi.vdi" del "build\amni_efi.vdi"
"%VBOX%" convertfromraw build\amni_efi.img build\amni_efi.vdi --format VDI
if %ERRORLEVEL% neq 0 (echo [ERROR] VDI conversion failed. & pause & exit /b 1)
echo [5/5] Attaching storage...

echo [6/5] (optional) attach optical drive for Guest Additions:
"%VBOX%" storagectl "%VM%" --name "IDE" --add ide --controller PIIX4 >nul 2>nul
"%VBOX%" storageattach "%VM%" --storagectl "IDE" --port 0 --device 0 --type dvddrive --medium "<path_to_VBoxGuestAdditions.iso>" 2>nul

echo    (replace <path_to_VBoxGuestAdditions.iso> with actual file if desired)
"%VBOX%" storagectl "%VM%" --name "SATA" --add sata --controller IntelAhci --portcount 1 2>nul
"%VBOX%" storageattach "%VM%" --storagectl "SATA" --port 0 --device 0 --type hdd --medium "build\amni_efi.vdi"
if %ERRORLEVEL% neq 0 (
    "%VBOX%" storageattach "%VM%" --storagectl "SATA" --port 0 --device 0 --type hdd --medium none 2>nul
    "%VBOX%" closemedium disk "build\amni_efi.vdi" 2>nul
    "%VBOX%" storageattach "%VM%" --storagectl "SATA" --port 0 --device 0 --type hdd --medium "build\amni_efi.vdi"
)
:skip_create
echo.
echo === Setup Complete ===
echo Run: run_vbox.bat
popd
endlocal
pause
