#!/usr/bin/env python3
import urllib.request, pathlib
url="https://raw.githubusercontent.com/wine-mirror/wine/wine-9.17/dlls/ntdll/unix/signal_x86_64.c"
data=urllib.request.urlopen(url,timeout=60).read().decode("utf-8","replace")
i=data.find("__ASM_GLOBAL_FUNC( __wine_syscall_dispatcher")
print("dispatcher at", i)
print(data[i:i+2000])
print("==== unix_call ====")
i=data.find("__wine_unix_call_dispatcher")
print(data[i:i+1200] if i>=0 else "none")
# local wine
hits=list(pathlib.Path(".").rglob("*ntdll.dll*"))[:15]
print("local ntdll", hits)
hits2=list(pathlib.Path(".").rglob("**/x86_64-windows/ntdll.dll"))[:10]
print("pe ntdll", hits2)
