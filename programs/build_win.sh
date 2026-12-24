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
    elif [ "$mach" = "x86" ] && command -v i686-w64-mingw32-dlltool >/dev/null 2>&1; then
        i686-w64-mingw32-dlltool -k -d "$def" -D "$dll" -l "$lib"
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
printf 'LIBRARY kernel32.dll\nEXPORTS\nGetStdHandle\nWriteFile\nWriteConsoleA\nWriteConsoleW\nExitProcess\nGetLastError\nSetLastError\nGetProcessHeap\nHeapAlloc\nHeapFree\nlstrlenA\nlstrcpyA\nlstrcatA\nGetCommandLineA\nGetCommandLineW\nGetEnvironmentVariableA\nGetEnvironmentVariableW\nMultiByteToWideChar\nWideCharToMultiByte\nGetModuleHandleA\nSleep\nGetTickCount\nCreateFileA\nCreateFileW\nCloseHandle\nReadFile\nGetFileSize\nVirtualAlloc\nVirtualFree\nGetCurrentProcess\nGetCurrentThread\nGetCurrentProcessId\nGetCurrentThreadId\nGetTickCount64\nQueryPerformanceCounter\nQueryPerformanceFrequency\nGetSystemTimeAsFileTime\nGetModuleFileNameA\nGetSystemInfo\nGetNativeSystemInfo\nGlobalMemoryStatusEx\nGetVersionExA\nGetVersionExW\nGetSystemTime\nGetLocalTime\nCreateEventA\nCreateEventW\nSetEvent\nResetEvent\nPulseEvent\nCreateMutexA\nCreateMutexW\nReleaseMutex\nCreateSemaphoreA\nCreateSemaphoreW\nReleaseSemaphore\nWaitForSingleObject\nWaitForSingleObjectEx\nWaitForMultipleObjects\nWaitForMultipleObjectsEx\nSignalObjectAndWait\nCreateThread\nExitThread\nGetExitCodeThread\nResumeThread\nSuspendThread\nTerminateThread\nDuplicateHandle\nGetFileType\nGetFileSizeEx\nGetExitCodeProcess\nGetConsoleMode\nGetCPInfo\nFileTimeToSystemTime\nSystemTimeToFileTime\nInitializeSRWLock\nAcquireSRWLockExclusive\nReleaseSRWLockExclusive\nAcquireSRWLockShared\nReleaseSRWLockShared\nTryAcquireSRWLockExclusive\nTryAcquireSRWLockShared\nInitializeConditionVariable\nWakeConditionVariable\nWakeAllConditionVariable\nSleepConditionVariableCS\nSleepConditionVariableSRW\nlstrcmpiW\nlstrcmpW\nlstrlenW\nlstrcpyW\nlstrcatW\nCompareStringOrdinal\nCharUpperW\nCharLowerW\nCharNextW\nCharPrevW\nIsProcessorFeaturePresent\nEventRegister\nEventUnregister\nEventWrite\nEventWriteTransfer\nEventSetInformation\nEventEnabled\nCreateFileMappingA\nCreateFileMappingW\nOpenFileMappingA\nOpenFileMappingW\nMapViewOfFile\nMapViewOfFileEx\nUnmapViewOfFile\nFlushViewOfFile\nGetProcessTimes\nGetThreadTimes\nGetCurrentProcessorNumber\nGetLogicalProcessorInformation\nFindFirstFileA\nFindFirstFileW\nFindFirstFileExA\nFindFirstFileExW\nFindNextFileA\nFindNextFileW\nFindClose\nSetFilePointer\nSetFilePointerEx\nDeleteFileA\nDeleteFileW\nCopyFileA\nCopyFileW\nMoveFileA\nMoveFileW\nAddVectoredExceptionHandler\nRemoveVectoredExceptionHandler\nSetUnhandledExceptionFilter\nRaiseException\nFormatMessageA\nFormatMessageW\nVirtualQuery\nVirtualQueryEx\nVirtualProtect\nVirtualProtectEx\nGetStartupInfoA\nGetStartupInfoW\nExpandEnvironmentStringsA\nExpandEnvironmentStringsW\nInitializeCriticalSection\nInitializeCriticalSectionAndSpinCount\nDeleteCriticalSection\nEnterCriticalSection\nLeaveCriticalSection\nTryEnterCriticalSection\nInterlockedIncrement\nInterlockedDecrement\nInterlockedExchange\nInterlockedCompareExchange\nInterlockedExchangeAdd\nInterlockedIncrement64\nInterlockedDecrement64\nInterlockedExchange64\nInterlockedCompareExchange64\nFreeLibrary\nLoadLibraryA\nLoadLibraryW\nLoadLibraryExA\nGetProcAddress\nTlsAlloc\nTlsGetValue\nTlsSetValue\nTlsFree\nFlsAlloc\nFlsGetValue\nFlsSetValue\nFlsFree\nCompareFileTime\nFileTimeToLocalFileTime\nLocalFileTimeToFileTime\n' > "$OUTDIR/kernel32.def"
gen_lib "$OUTDIR/kernel32.def" "$OUTDIR/kernel32.lib" kernel32.dll x64
echo "Synthesizing msvcrt (C runtime) import library..."
printf 'LIBRARY msvcrt.dll\nEXPORTS\nprintf\nsprintf\nsnprintf\n_snprintf\nputs\nputchar\nmalloc\ncalloc\nrealloc\nfree\nmemcpy\nmemmove\nmemset\nstrlen\nstrcmp\nstrncmp\nstrcpy\nstrncpy\nstrcat\nstrchr\natoi\natol\nstrstr\nstrrchr\nmemchr\nmemcmp\nstrncat\ntolower\ntoupper\nvsnprintf\n_vsnprintf\n__acrt_iob_func\nfwrite\nfputs\nfputc\nfprintf\nfopen\nfclose\nfread\nqsort\nbsearch\n' > "$OUTDIR/msvcrt.def"
gen_lib "$OUTDIR/msvcrt.def" "$OUTDIR/msvcrt.lib" msvcrt.dll x64
echo "Synthesizing advapi32 import library..."
printf 'LIBRARY advapi32.dll\nEXPORTS\nRegOpenKeyExA\nRegOpenKeyExW\nRegOpenKeyA\nRegOpenKeyW\nRegCreateKeyExA\nRegCreateKeyExW\nRegCreateKeyA\nRegCreateKeyW\nRegQueryValueExA\nRegQueryValueExW\nRegSetValueExA\nRegSetValueExW\nRegCloseKey\nRegEnumKeyExA\nRegEnumKeyExW\nRegEnumValueA\nRegEnumValueW\nRegQueryInfoKeyA\nRegQueryInfoKeyW\nRegDeleteKeyA\nRegDeleteKeyW\nRegDeleteValueA\nRegDeleteValueW\nRegFlushKey\nEventRegister\nEventUnregister\nEventWrite\nEventWriteTransfer\nEventSetInformation\nEventEnabled\nCryptAcquireContextA\nCryptAcquireContextW\nCryptReleaseContext\nCryptGenRandom\nCryptCreateHash\nCryptHashData\nCryptGetHashParam\nCryptDestroyHash\nCryptDeriveKey\nCryptDestroyKey\n' > "$OUTDIR/advapi32.def"
gen_lib "$OUTDIR/advapi32.def" "$OUTDIR/advapi32.lib" advapi32.dll x64
echo "Synthesizing ole32 import library..."
printf 'LIBRARY ole32.dll\nEXPORTS\nCoCreateGuid\nCoInitialize\nCoInitializeEx\nCoUninitialize\nCoTaskMemAlloc\nCoTaskMemFree\nPropVariantClear\n' > "$OUTDIR/ole32.def"
gen_lib "$OUTDIR/ole32.def" "$OUTDIR/ole32.lib" ole32.dll x64
echo "Synthesizing oleaut32 import library..."
printf 'LIBRARY oleaut32.dll\nEXPORTS\nSysAllocString\nSysAllocStringLen\nSysFreeString\nSysStringLen\nSysStringByteLen\nVariantInit\nVariantClear\nVariantCopy\n' > "$OUTDIR/oleaut32.def"
gen_lib "$OUTDIR/oleaut32.def" "$OUTDIR/oleaut32.lib" oleaut32.dll x64
echo "Synthesizing shell32 import library..."
printf 'LIBRARY shell32.dll\nEXPORTS\nCommandLineToArgvW\nSHGetFolderPathA\nSHGetFolderPathW\nSHGetSpecialFolderPathA\nSHGetSpecialFolderPathW\nSHGetKnownFolderPath\nShellExecuteA\nShellExecuteW\nShellExecuteExA\nShellExecuteExW\n' > "$OUTDIR/shell32.def"
gen_lib "$OUTDIR/shell32.def" "$OUTDIR/shell32.lib" shell32.dll x64
echo "Synthesizing shlwapi import library..."
printf 'LIBRARY shlwapi.dll\nEXPORTS\nPathFileExistsA\nPathFileExistsW\nPathFindExtensionA\nPathFindExtensionW\nPathFindFileNameA\nPathFindFileNameW\nPathIsRelativeA\nPathIsRelativeW\nPathIsFileSpecA\nPathIsFileSpecW\nPathCombineA\nPathCombineW\nPathStripPathA\nPathStripPathW\n' > "$OUTDIR/shlwapi.def"
gen_lib "$OUTDIR/shlwapi.def" "$OUTDIR/shlwapi.lib" shlwapi.dll x64
echo "Synthesizing shcore import library..."
printf 'LIBRARY shcore.dll\nEXPORTS\nSHStrDupA\nSHStrDupW\n' > "$OUTDIR/shcore.def"
gen_lib "$OUTDIR/shcore.def" "$OUTDIR/shcore.lib" shcore.dll x64
echo "Synthesizing winrt (combase) import library..."
printf 'LIBRARY combase.dll\nEXPORTS\nWindowsCreateString\nWindowsCreateStringReference\nWindowsDeleteString\nWindowsGetStringRawBuffer\nWindowsDuplicateString\nWindowsGetStringLen\nWindowsIsStringEmpty\n' > "$OUTDIR/winrt.def"
gen_lib "$OUTDIR/winrt.def" "$OUTDIR/winrt.lib" combase.dll x64
echo "Synthesizing user32 + gdi32 import libraries..."
printf 'LIBRARY user32.dll\nEXPORTS\nRegisterClassA\nRegisterClassExA\nCreateWindowExA\nCreateWindowA\nShowWindow\nUpdateWindow\nDefWindowProcA\nGetClientRect\nDestroyWindow\nPostQuitMessage\nLoadCursorA\nLoadIconA\nGetSystemMetrics\nGetMessageA\nPeekMessageA\nTranslateMessage\nDispatchMessageA\nBeginPaint\nEndPaint\nGetDC\nReleaseDC\nInvalidateRect\nPostMessageA\nPostMessageW\nSendMessageA\nSendMessageW\nGetWindowLongA\nGetWindowLongW\nSetWindowLongA\nSetWindowLongW\nGetWindowLongPtrA\nGetWindowLongPtrW\nSetWindowLongPtrA\nSetWindowLongPtrW\nGetWindowRect\nSetWindowTextA\nSetWindowTextW\nGetWindowTextA\nGetWindowTextW\nGetWindowTextLengthA\nGetWindowTextLengthW\nIsWindow\nIsWindowVisible\nEnableWindow\nSetFocus\nGetFocus\nGetForegroundWindow\nSetForegroundWindow\nScreenToClient\nClientToScreen\nOpenClipboard\nCloseClipboard\nEmptyClipboard\nSetClipboardData\nGetClipboardData\nIsClipboardFormatAvailable\nEnumClipboardFormats\nRegisterClipboardFormatA\nRegisterClipboardFormatW\nDrawTextA\nDrawTextW\nSetWindowPos\nMoveWindow\nGetWindowPlacement\nSetWindowPlacement\nSetTimer\nKillTimer\nMessageBoxA\nMessageBoxW\nSetCapture\nReleaseCapture\n' > "$OUTDIR/user32.def"
gen_lib "$OUTDIR/user32.def" "$OUTDIR/user32.lib" user32.dll x64
printf 'LIBRARY gdi32.dll\nEXPORTS\nGetStockObject\nTextOutA\nTextOutW\nRectangle\nFillRect\nSetTextColor\nSetBkMode\nCreateSolidBrush\nDeleteObject\nMoveToEx\nLineTo\nEllipse\nSetPixel\nRoundRect\nCreatePen\nSelectObject\nSetDIBitsToDevice\nStretchDIBits\nGetTextExtentPoint32A\nGetTextExtentPoint32W\nGetTextMetricsA\nGetTextMetricsW\nCreateCompatibleDC\nDeleteDC\nCreateCompatibleBitmap\nCreateBitmap\nBitBlt\nGetPixel\n' > "$OUTDIR/gdi32.def"
gen_lib "$OUTDIR/gdi32.def" "$OUTDIR/gdi32.lib" gdi32.dll x64
echo "Synthesizing ws2_32 import library..."
printf 'LIBRARY ws2_32.dll\nEXPORTS\nWSAStartup\nWSACleanup\nWSAGetLastError\nWSASetLastError\nsocket\nclosesocket\nbind\nlisten\nconnect\naccept\nsend\nrecv\nsendto\nrecvfrom\nselect\nioctlsocket\nsetsockopt\ngetsockopt\ngetsockname\ngetpeername\nhtons\nntohs\nhonl\nntohl\ninet_addr\ninet_ntoa\ngethostbyname\ngetaddrinfo\nfreeaddrinfo\nshutdown\nWSACreateEvent\nWSACloseEvent\nWSASetEvent\nWSAResetEvent\nWSAWaitForMultipleEvents\nWSAEventSelect\n' | sed 's/honl/htonl/' > "$OUTDIR/ws2_32.def"
gen_lib "$OUTDIR/ws2_32.def" "$OUTDIR/ws2_32.lib" ws2_32.dll x64
echo "Synthesizing ntdll import library..."
printf 'LIBRARY ntdll.dll\nEXPORTS\nRtlInitUnicodeString\nRtlInitAnsiString\nRtlFreeUnicodeString\nRtlFreeAnsiString\nNtQuerySystemInformation\nNtQueryInformationProcess\nNtAllocateVirtualMemory\nNtFreeVirtualMemory\nRtlGetVersion\nRtlRandomEx\n' > "$OUTDIR/ntdll.def"
gen_lib "$OUTDIR/ntdll.def" "$OUTDIR/ntdll.lib" ntdll.dll x64
echo "Synthesizing wininet import library..."
printf 'LIBRARY wininet.dll\nEXPORTS\nInternetOpenA\nInternetOpenW\nInternetConnectA\nInternetConnectW\nHttpOpenRequestA\nHttpOpenRequestW\nHttpSendRequestA\nHttpSendRequestW\nInternetOpenUrlA\nInternetOpenUrlW\nHttpQueryInfoA\nHttpQueryInfoW\nInternetReadFile\nInternetCloseHandle\nInternetGetConnectedState\nInternetQueryOptionA\nInternetSetOptionA\n' > "$OUTDIR/wininet.def"
gen_lib "$OUTDIR/wininet.def" "$OUTDIR/wininet.lib" wininet.dll x64
echo "Synthesizing winhttp import library..."
printf 'LIBRARY winhttp.dll\nEXPORTS\nWinHttpOpen\nWinHttpConnect\nWinHttpOpenRequest\nWinHttpSendRequest\nWinHttpReceiveResponse\nWinHttpQueryDataAvailable\nWinHttpReadData\nWinHttpCloseHandle\nWinHttpQueryHeaders\nWinHttpCrackUrl\n' > "$OUTDIR/winhttp.def"
gen_lib "$OUTDIR/winhttp.def" "$OUTDIR/winhttp.lib" winhttp.dll x64
echo "Synthesizing version import library..."
printf 'LIBRARY version.dll\nEXPORTS\nGetFileVersionInfoSizeA\nGetFileVersionInfoSizeW\nGetFileVersionInfoA\nGetFileVersionInfoW\nVerQueryValueA\nVerQueryValueW\n' > "$OUTDIR/version.def"
gen_lib "$OUTDIR/version.def" "$OUTDIR/version.lib" version.dll x64
build_one(){
    echo "Building $2.exe from $1..."
    clang -target x86_64-unknown-windows -ffreestanding -fno-stack-protector -fno-vectorize -fno-slp-vectorize -O2 -c "$1" -o "$OUTDIR/$2.o"
    lld-link -subsystem:console -entry:mainCRTStartup "$OUTDIR/$2.o" "$OUTDIR/kernel32.lib" "$OUTDIR/msvcrt.lib" "$OUTDIR/advapi32.lib" "$OUTDIR/ole32.lib" "$OUTDIR/oleaut32.lib" "$OUTDIR/shell32.lib" "$OUTDIR/shlwapi.lib" "$OUTDIR/shcore.lib" "$OUTDIR/winrt.lib" "$OUTDIR/user32.lib" "$OUTDIR/gdi32.lib" "$OUTDIR/ws2_32.lib" "$OUTDIR/ntdll.lib" "$OUTDIR/wininet.lib" "$OUTDIR/winhttp.lib" "$OUTDIR/version.lib" -out:"$OUTDIR/$2.exe"
    echo "Built: $OUTDIR/$2.exe"
}
build_he(){
    local n="$2" src="$1" tgt=x86_64-unknown-windows sfx="" mach="" flags=""
    [ "${3:-}" != 32 ] || { src="$OUTDIR/$2.he"; sed 's/u64/u32/g; s/i64/i32/g; s/^pw() u32: 8/pw() u32: 4/' "$1" > "$src"; tgt=i386-unknown-windows; sfx=_32; mach="-machine:x86 $SAFESEH32"; flags=-mrtd; }
    echo "Building $n.exe from $1..."
    "${HC:-$HOME/ai/amni-lang/helium/build/hc}" build "$src" -o "$OUTDIR/$n.c"
    sed -nE 's/^extern [A-Za-z0-9]+\(([^)]*)\)( ([a-z0-9]+))? = "([A-Z][A-Za-z0-9]*|qsort|bsearch)"$/\3 \4(\1);/p' "$src" | sed -E 's/([(,]) ?[a-z0-9]+ ([iu][0-9]+)/\1\2/g; s/^ /void /; s/\(\)/(void)/;  s/^(.*) (qsort|bsearch)\(/\1 __attribute__((cdecl)) \2(/; s/\bu(8|16|32|64)\b/uint\1_t/g; s/\bi(8|16|32|64)\b/int\1_t/g' > "$OUTDIR/$n.h"
    clang -target $tgt $flags -ffreestanding -fno-stack-protector -fno-builtin -fno-vectorize -fno-slp-vectorize -I../include/helium_efi -include stdint.h -include "$OUTDIR/$n.h" -O2 -w -c "$OUTDIR/$n.c" -o "$OUTDIR/$n.o"
    lld-link $mach -subsystem:${4:-windows} -entry:mainCRTStartup "$OUTDIR/$n.o" "$OUTDIR/kernel32$sfx.lib" "$OUTDIR/user32$sfx.lib" "$OUTDIR/gdi32$sfx.lib" "$OUTDIR/msvcrt$sfx.lib" -out:"$OUTDIR/$n.exe"
    echo "Built: $OUTDIR/$n.exe"
}
echo "Synthesizing 32-bit (i386) import libraries..."
printf 'LIBRARY kernel32.dll\nEXPORTS\nGetStdHandle@4\nWriteFile@20\nExitProcess@4\nCreateFileMappingA@24\nMapViewOfFile@20\nUnmapViewOfFile@4\nCloseHandle@4\nlstrcpyA@8\nlstrcatA@8\nlstrlenA@4\nMulDiv@12\nCreateThread@24\nGetExitCodeThread@8\nSleep@4\nExitThread@4\nTerminateThread@8\nSuspendThread@4\nResumeThread@4\nGetTickCount@0\nGetCurrentThreadId@0\nGetLastError@0\nSetLastError@4\nWaitForSingleObject@8\nWaitForMultipleObjects@16\nCreateEventA@16\nSetEvent@4\nCreateSemaphoreA@16\nReleaseSemaphore@12\nCreateMutexA@12\nReleaseMutex@4\nInitializeCriticalSection@4\nEnterCriticalSection@4\nLeaveCriticalSection@4\nAcquireSRWLockExclusive@4\nReleaseSRWLockExclusive@4\nSleepConditionVariableSRW@16\nWakeConditionVariable@4\nWakeAllConditionVariable@4\nTlsAlloc@0\nTlsSetValue@8\nTlsGetValue@4\nInterlockedIncrement@4\nInterlockedCompareExchange@12\n' > "$OUTDIR/kernel32_32.def"
gen_lib "$OUTDIR/kernel32_32.def" "$OUTDIR/kernel32_32.lib" kernel32.dll x86
printf 'LIBRARY user32.dll\nEXPORTS\nRegisterClassA@4\nCreateWindowExA@48\nShowWindow@8\nDefWindowProcA@16\nUpdateWindow@4\nGetMessageA@16\nTranslateMessage@4\nDispatchMessageA@4\nPostQuitMessage@4\nDestroyWindow@4\nMessageBoxA@16\nSetTimer@16\nInvalidateRect@12\nGetDC@4\nReleaseDC@8\nSetCapture@4\nReleaseCapture@0\nSetWindowTextA@8\nGetWindowTextA@12\nSendMessageA@16\n' > "$OUTDIR/user32_32.def"
gen_lib "$OUTDIR/user32_32.def" "$OUTDIR/user32_32.lib" user32.dll x86
printf 'LIBRARY gdi32.dll\nEXPORTS\nBeginPaint@8\nEndPaint@8\nCreateSolidBrush@4\nFillRect@12\nSetTextColor@8\nTextOutA@20\nRectangle@20\nMoveToEx@16\nLineTo@12\nEllipse@20\nCreatePen@12\nSelectObject@8\nDeleteObject@4\n' > "$OUTDIR/gdi32_32.def"
gen_lib "$OUTDIR/gdi32_32.def" "$OUTDIR/gdi32_32.lib" gdi32.dll x86
printf 'LIBRARY msvcrt.dll\nEXPORTS\nqsort\nbsearch\n' > "$OUTDIR/msvcrt_32.def"
gen_lib "$OUTDIR/msvcrt_32.def" "$OUTDIR/msvcrt_32.lib" msvcrt.dll x86
SAFESEH32=$(command -v llvm-dlltool >/dev/null 2>&1 || ! command -v i686-w64-mingw32-dlltool >/dev/null 2>&1 || echo -safeseh:no)
build_one32(){
    echo "Building $2.exe (32-bit i386) from $1..."
    clang -target i386-unknown-windows -ffreestanding -fno-stack-protector -fno-vectorize -fno-slp-vectorize -O2 ${3:-} -c "$1" -o "$OUTDIR/$2.o"
    lld-link -machine:x86 -subsystem:console -entry:mainCRTStartup $SAFESEH32 "$OUTDIR/$2.o" "$OUTDIR/kernel32_32.lib" "$OUTDIR/user32_32.lib" "$OUTDIR/gdi32_32.lib" -out:"$OUTDIR/$2.exe"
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
build_one winmore.c winmore
build_one winmmap.c winmmap
build_one winsock.c winsock
build_one winweb.c winweb
build_one winadvance.c winadvance
build_one winstorage.c winstorage
build_one winmem.c winmem
build_one winclip.c winclip
build_one winatomic.c winatomic
build_one winpix.c winpix
build_he winctl_gui.he winctl_gui
build_he winctl_gui.he win32ctl 32
build_he wincb.he wincb 64 console
build_he wincb.he win32cb 32 console
build_he winthr.he winthr 64 console
build_he winthr.he win32thr 32 console
build_he winstuck_gui.he winstuck_gui
build_he winstuck_gui.he win32stk 32
build_he winbusy_gui.he winbusy_gui
build_he winbusy_gui.he win32bsy 32
build_he wincrash_gui.he wincrash_gui
build_he wincrash_gui.he win32crs 32
build_one32 win32hi.c win32hi
build_one32 win32gui.c win32gui
build_one32 win32more.c win32more
build_one32 win32std.c win32std
build_one32 winmsg_gui.c win32msg -mrtd

