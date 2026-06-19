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
uint64_t ntdll_resolve(const char* f){
if(!f)return 0;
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
