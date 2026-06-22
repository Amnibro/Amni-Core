#include <stdint.h>
typedef int32_t NTSTATUS;
#define NT_NOT_FOUND ((NTSTATUS)0xC0000034)
#define NT_INVALID ((NTSTATUS)0xC0000008)
#define NT_NOSUCH ((NTSTATUS)0xC0000225)
static int nt_streq(const char*a,const char*b){if(!a||!b)return 0;while(*a&&*b){if(*a!=*b)return 0;a++;b++;}return *a==*b;}
/* registry/object lookups that don't exist -> return a FAILURE status (not 0=SUCCESS), so a caller
   like d3d11 reading config keys learns "no config" and takes its clean default path instead of
   thinking a garbage value was read. */
static NTSTATUS nt_notfound(void){return NT_NOT_FOUND;}
static NTSTATUS nt_invalidhandle(void){return NT_INVALID;}
static NTSTATUS nt_ok(void){return 0;}
static int nt_false(void){return 0;}
static void nt_void(void){}
static int nt_sleepcv(void*a,void*b,uint32_t ms,uint32_t fl){(void)a;(void)b;(void)ms;(void)fl;return 1;}
uint64_t ntdll_resolve(const char* f){
if(!f)return 0;
/* dxgi/d3d11 bottom-layer services (wine-bottom, not DLL internals): feature-config -> "not
   configured" so the real DLL takes its compiled-in default; condvars -> never block; WER/WIL
   telemetry -> no-op; DWM composition probes -> not-composited. */
if(nt_streq(f,"RtlQueryFeatureConfiguration"))return (uint64_t)(uintptr_t)&nt_notfound;
if(nt_streq(f,"RtlRegisterFeatureConfigurationChangeNotification")||nt_streq(f,"RtlUnregisterFeatureConfigurationChangeNotification")||nt_streq(f,"RtlPublishWnfStateData")||nt_streq(f,"RtlSubscribeWnfStateChangeNotification"))return (uint64_t)(uintptr_t)&nt_ok;
if(nt_streq(f,"RtlDisownModuleHeapAllocation"))return (uint64_t)(uintptr_t)&nt_ok;
if(nt_streq(f,"RtlDllShutdownInProgress"))return (uint64_t)(uintptr_t)&nt_false;
if(nt_streq(f,"SleepConditionVariableCS")||nt_streq(f,"SleepConditionVariableSRW"))return (uint64_t)(uintptr_t)&nt_sleepcv;
if(nt_streq(f,"WakeAllConditionVariable")||nt_streq(f,"WakeConditionVariable")||nt_streq(f,"InitializeConditionVariable"))return (uint64_t)(uintptr_t)&nt_void;
if(nt_streq(f,"WilFailureNotifyWatchers")||nt_streq(f,"LogStagedFeatureUsage")||nt_streq(f,"LogHypervisorFeatureUsage"))return (uint64_t)(uintptr_t)&nt_void;
if(nt_streq(f,"WerRegisterMemoryBlock")||nt_streq(f,"WerUnregisterMemoryBlock")||nt_streq(f,"WerRegisterExcludedMemoryBlock")||nt_streq(f,"WerSetFlags"))return (uint64_t)(uintptr_t)&nt_ok;
if(nt_streq(f,"DwmpDxgiIsThreadDesktopComposited"))return (uint64_t)(uintptr_t)&nt_false;
if(nt_streq(f,"DwmpDxGetWindowSharedSurface")||nt_streq(f,"DwmpUpdateProxyWindowForCapture")||nt_streq(f,"DwmpDxUpdateWindowSharedSurface")||nt_streq(f,"DwmIsCompositionEnabled"))return (uint64_t)(uintptr_t)&nt_notfound;
if(f[0]!='Z'&&f[0]!='N'&&f[0]!='R')return 0;
if(nt_streq(f,"ZwOpenKey")||nt_streq(f,"NtOpenKey")||nt_streq(f,"ZwOpenKeyEx")||nt_streq(f,"NtOpenKeyEx"))return (uint64_t)(uintptr_t)&nt_notfound;
if(nt_streq(f,"ZwQueryValueKey")||nt_streq(f,"NtQueryValueKey"))return (uint64_t)(uintptr_t)&nt_notfound;
if(nt_streq(f,"ZwEnumerateKey")||nt_streq(f,"NtEnumerateKey"))return (uint64_t)(uintptr_t)&nt_notfound;
if(nt_streq(f,"ZwEnumerateValueKey")||nt_streq(f,"NtEnumerateValueKey"))return (uint64_t)(uintptr_t)&nt_notfound;
if(nt_streq(f,"ZwQueryKey")||nt_streq(f,"NtQueryKey"))return (uint64_t)(uintptr_t)&nt_notfound;
if(nt_streq(f,"ZwOpenFile")||nt_streq(f,"NtOpenFile"))return (uint64_t)(uintptr_t)&nt_notfound;
if(nt_streq(f,"ZwCreateFile")||nt_streq(f,"NtCreateFile"))return (uint64_t)(uintptr_t)&nt_notfound;
if(nt_streq(f,"ZwQueryDirectoryFile")||nt_streq(f,"NtQueryDirectoryFile"))return (uint64_t)(uintptr_t)&nt_notfound;
if(nt_streq(f,"ZwQueryInformationFile")||nt_streq(f,"NtQueryInformationFile"))return (uint64_t)(uintptr_t)&nt_notfound;
if(nt_streq(f,"ZwCreateSection")||nt_streq(f,"NtCreateSection"))return (uint64_t)(uintptr_t)&nt_notfound;
if(nt_streq(f,"ZwMapViewOfSection")||nt_streq(f,"NtMapViewOfSection"))return (uint64_t)(uintptr_t)&nt_notfound;
if(nt_streq(f,"ZwQuerySystemInformation")||nt_streq(f,"NtQuerySystemInformation"))return (uint64_t)(uintptr_t)&nt_notfound;
if(nt_streq(f,"ZwClose")||nt_streq(f,"NtClose"))return (uint64_t)(uintptr_t)&nt_ok;
if(nt_streq(f,"ZwUnmapViewOfSection")||nt_streq(f,"NtUnmapViewOfSection"))return (uint64_t)(uintptr_t)&nt_ok;
if(nt_streq(f,"RtlVerifyVersionInfo"))return (uint64_t)(uintptr_t)&nt_ok;
(void)nt_invalidhandle;(void)nt_notfound;
return 0;}
