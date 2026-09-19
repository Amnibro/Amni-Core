#!/bin/bash
# Build Windows PE test programs for the `wine` command.
# Requires clang + lld-link + llvm-dlltool (no Windows SDK; import libs are synthesized).
# 8.3-clean output names so the no-LFN VBox FAT image resolves them.
set -e
OUTDIR="${OUTDIR:-../build}"
gen_lib() {
    local def="$1"
    local lib="$2"
    local dll="$3"
    local mach="$4"
    if command -v llvm-dlltool >/dev/null 2>&1; then
        if [ "$mach" = "x86" ]; then
            llvm-dlltool -m i386 -k -d "$def" -D "$dll" -l "$lib"
        else
            llvm-dlltool -m i386:x86-64 -d "$def" -D "$dll" -l "$lib"
        fi
    else
        local actual_def="$def"
        if [ "$mach" = "x86" ]; then
            actual_def="${def}.x86"
            sed 's/^\([A-Za-z0-9_]*@[0-9]\+\)/_\1/' "$def" > "$actual_def"
        fi
        lld-link /def:"$actual_def" /out:"$lib" /machine:"$mach"
    fi
}

echo "Synthesizing kernel32 import library..."
printf 'LIBRARY kernel32.dll\nEXPORTS\nGetStdHandle\nWriteFile\nWriteConsoleA\nWriteConsoleW\nExitProcess\nGetLastError\nSetLastError\nGetProcessHeap\nHeapAlloc\nHeapFree\nlstrlenA\nlstrcpyA\nlstrcatA\nGetCommandLineA\nGetCommandLineW\nGetEnvironmentVariableA\nGetEnvironmentVariableW\nMultiByteToWideChar\nWideCharToMultiByte\nGetModuleHandleA\nSleep\nGetTickCount\nCreateFileA\nCreateFileW\nCloseHandle\nReadFile\nGetFileSize\nVirtualAlloc\nVirtualFree\nGetCurrentProcess\nGetCurrentThread\nGetCurrentProcessId\nGetCurrentThreadId\nGetTickCount64\nQueryPerformanceCounter\nQueryPerformanceFrequency\nGetSystemTimeAsFileTime\nGetModuleFileNameA\nGetSystemInfo\nGetNativeSystemInfo\nGlobalMemoryStatusEx\nGetVersionExA\nGetVersionExW\nGetSystemTime\nGetLocalTime\nCreateEventA\nCreateEventW\nSetEvent\nResetEvent\nPulseEvent\nCreateMutexA\nCreateMutexW\nReleaseMutex\nCreateSemaphoreA\nCreateSemaphoreW\nReleaseSemaphore\nWaitForSingleObject\nWaitForSingleObjectEx\nWaitForMultipleObjects\nWaitForMultipleObjectsEx\nDuplicateHandle\nGetFileType\nGetFileSizeEx\nGetExitCodeProcess\nGetExitCodeThread\nGetConsoleMode\nGetCPInfo\nFileTimeToSystemTime\nSystemTimeToFileTime\n' > "$OUTDIR/kernel32.def"
gen_lib "$OUTDIR/kernel32.def" "$OUTDIR/kernel32.lib" kernel32.dll x64
echo "Synthesizing msvcrt (C runtime) import library..."
printf 'LIBRARY msvcrt.dll\nEXPORTS\nprintf\nsprintf\nsnprintf\n_snprintf\nputs\nputchar\nmalloc\ncalloc\nrealloc\nfree\nmemcpy\nmemmove\nmemset\nstrlen\nstrcmp\nstrncmp\nstrcpy\nstrncpy\nstrcat\nstrchr\natoi\natol\nstrstr\nstrrchr\nmemchr\nmemcmp\nstrncat\ntolower\ntoupper\nvsnprintf\n_vsnprintf\n__acrt_iob_func\nfwrite\nfputs\nfputc\nfprintf\nfopen\nfclose\nfread\n' > "$OUTDIR/msvcrt.def"
gen_lib "$OUTDIR/msvcrt.def" "$OUTDIR/msvcrt.lib" msvcrt.dll x64
echo "Synthesizing advapi32 import library..."
printf 'LIBRARY advapi32.dll\nEXPORTS\nRegOpenKeyExA\nRegOpenKeyExW\nRegOpenKeyA\nRegOpenKeyW\nRegCreateKeyExA\nRegCreateKeyExW\nRegCreateKeyA\nRegCreateKeyW\nRegQueryValueExA\nRegQueryValueExW\nRegSetValueExA\nRegSetValueExW\nRegCloseKey\nRegEnumKeyExA\nRegEnumKeyExW\nRegEnumValueA\nRegEnumValueW\nRegQueryInfoKeyA\nRegQueryInfoKeyW\nRegDeleteKeyA\nRegDeleteKeyW\nRegDeleteValueA\nRegDeleteValueW\nRegFlushKey\n' > "$OUTDIR/advapi32.def"
gen_lib "$OUTDIR/advapi32.def" "$OUTDIR/advapi32.lib" advapi32.dll x64
echo "Synthesizing user32 + gdi32 import libraries..."
printf 'LIBRARY user32.dll\nEXPORTS\nRegisterClassA\nRegisterClassExA\nCreateWindowExA\nCreateWindowA\nShowWindow\nUpdateWindow\nDefWindowProcA\nGetClientRect\nDestroyWindow\nPostQuitMessage\nLoadCursorA\nLoadIconA\nGetSystemMetrics\nGetMessageA\nPeekMessageA\nTranslateMessage\nDispatchMessageA\nBeginPaint\nEndPaint\nGetDC\nReleaseDC\nInvalidateRect\n' > "$OUTDIR/user32.def"
gen_lib "$OUTDIR/user32.def" "$OUTDIR/user32.lib" user32.dll x64
printf 'LIBRARY gdi32.dll\nEXPORTS\nGetStockObject\nTextOutA\nRectangle\nFillRect\nSetTextColor\nSetBkMode\nCreateSolidBrush\nDeleteObject\nMoveToEx\nLineTo\nEllipse\nSetPixel\nRoundRect\nCreatePen\nSelectObject\nSetDIBitsToDevice\nStretchDIBits\n' > "$OUTDIR/gdi32.def"
gen_lib "$OUTDIR/gdi32.def" "$OUTDIR/gdi32.lib" gdi32.dll x64
build_one(){
    echo "Building $2.exe from $1..."
    clang -target x86_64-unknown-windows -ffreestanding -fno-stack-protector -fno-vectorize -fno-slp-vectorize -O2 -c "$1" -o "$OUTDIR/$2.o"
    lld-link -subsystem:console -entry:mainCRTStartup "$OUTDIR/$2.o" "$OUTDIR/kernel32.lib" "$OUTDIR/msvcrt.lib" "$OUTDIR/advapi32.lib" "$OUTDIR/user32.lib" "$OUTDIR/gdi32.lib" -out:"$OUTDIR/$2.exe"
    echo "Built: $OUTDIR/$2.exe"
}
echo "Synthesizing 32-bit (i386) import libraries..."
printf 'LIBRARY kernel32.dll\nEXPORTS\nGetStdHandle@4\nWriteFile@20\nExitProcess@4\n' > "$OUTDIR/kernel32_32.def"
gen_lib "$OUTDIR/kernel32_32.def" "$OUTDIR/kernel32_32.lib" kernel32.dll x86
printf 'LIBRARY user32.dll\nEXPORTS\nRegisterClassA@4\nCreateWindowExA@48\nShowWindow@8\nDefWindowProcA@16\n' > "$OUTDIR/user32_32.def"
gen_lib "$OUTDIR/user32_32.def" "$OUTDIR/user32_32.lib" user32.dll x86
printf 'LIBRARY gdi32.dll\nEXPORTS\nBeginPaint@8\nEndPaint@8\nCreateSolidBrush@4\nFillRect@12\nSetTextColor@8\nTextOutA@20\nRectangle@20\n' > "$OUTDIR/gdi32_32.def"
gen_lib "$OUTDIR/gdi32_32.def" "$OUTDIR/gdi32_32.lib" gdi32.dll x86
build_one32(){
    echo "Building $2.exe (32-bit i386) from $1..."
    clang -target i386-unknown-windows -ffreestanding -fno-stack-protector -fno-vectorize -fno-slp-vectorize -O2 -c "$1" -o "$OUTDIR/$2.o"
    lld-link -machine:x86 -subsystem:console -entry:mainCRTStartup "$OUTDIR/$2.o" "$OUTDIR/kernel32_32.lib" "$OUTDIR/user32_32.lib" "$OUTDIR/gdi32_32.lib" -out:"$OUTDIR/$2.exe"
    echo "Built: $OUTDIR/$2.exe (PE32)"
}
build_one hello_win.c hellowin
build_one wincalc.c wincalc
build_one winfile.c winfile
build_one winio2.c winio2
build_one winmsvc.c winmsvc
build_one winenv.c winenv
build_one wincon2.c wincon2
build_one winhello_gui.c winhello_gui
build_one winmsg_gui.c winmsg_gui
build_one winpaint_gui.c winpaint_gui
build_one winclick_gui.c winclick_gui
build_one winkey_gui.c winkey_gui
build_one wintext_gui.c wintext_gui
build_one winreg.c winreg
build_one32 win32hi.c win32hi
build_one32 win32gui.c win32gui
