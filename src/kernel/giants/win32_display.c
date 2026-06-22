#include <stdint.h>
#include <stddef.h>
typedef int BOOL;typedef uint32_t DWORD;typedef int32_t LONG;typedef uint16_t WCHAR;typedef int32_t NTSTATUS;
static int dp_streq(const char*a,const char*b){if(!a||!b)return 0;while(*a&&*b){if(*a!=*b)return 0;a++;b++;}return *a==*b;}
extern int g_unimpl_trace;
static inline void dp_o(unsigned short p,unsigned char v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline unsigned char dp_inb(unsigned short p){unsigned char v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static void dp_pc(char c){int g=0;while(!(dp_inb(0x3FD)&0x20)&&g++<100000){}dp_o(0x3F8,(unsigned char)c);}
static void dp_hex(uint32_t v){dp_pc('0');dp_pc('x');for(int i=28;i>=0;i-=4){int d=(int)((v>>i)&0xf);dp_pc((char)(d<10?'0'+d:'a'+d-10));}}
typedef struct{DWORD cb;char DeviceName[32];char DeviceString[128];DWORD StateFlags;char DeviceID[128];char DeviceKey[128];}DISPLAY_DEVICEA;
typedef struct{DWORD cb;WCHAR DeviceName[32];WCHAR DeviceString[128];DWORD StateFlags;WCHAR DeviceID[128];WCHAR DeviceKey[128];}DISPLAY_DEVICEW;
static void dp_cpa(char*d,const char*s,int n){int i;for(i=0;s[i]&&i<n-1;i++)d[i]=s[i];d[i]=0;}
static void dp_cpw(WCHAR*d,const char*s,int n){int i;for(i=0;s[i]&&i<n-1;i++)d[i]=(WCHAR)s[i];d[i]=0;}
static BOOL dp_EnumDisplayDevicesA(const char*dev,DWORD idx,void*p,DWORD fl){(void)dev;(void)fl;if(idx!=0||!p)return 0;DISPLAY_DEVICEA*d=(DISPLAY_DEVICEA*)p;dp_cpa(d->DeviceName,"\\\\.\\DISPLAY1",32);dp_cpa(d->DeviceString,"Amni Display Adapter",128);d->StateFlags=0x5u;dp_cpa(d->DeviceID,"PCI\\VEN_1414&DEV_008C",128);dp_cpa(d->DeviceKey,"",128);return 1;}
static BOOL dp_EnumDisplayDevicesW(const WCHAR*dev,DWORD idx,void*p,DWORD fl){(void)dev;(void)fl;if(idx!=0||!p)return 0;DISPLAY_DEVICEW*d=(DISPLAY_DEVICEW*)p;dp_cpw(d->DeviceName,"\\\\.\\DISPLAY1",32);dp_cpw(d->DeviceString,"Amni Display Adapter",128);d->StateFlags=0x5u;dp_cpw(d->DeviceID,"PCI\\VEN_1414&DEV_008C",128);dp_cpw(d->DeviceKey,"",128);return 1;}
static const struct{unsigned w,h;}dp_modes[]={{1024,768},{800,600},{640,480},{1280,1024},{1280,720},{1920,1080}};
static BOOL dp_EnumDisplaySettings(const void*dev,DWORD mode,void*pdm){(void)dev;if(!pdm)return 0;unsigned n=(unsigned)(sizeof(dp_modes)/sizeof(dp_modes[0]));unsigned idx=(mode==0xFFFFFFFFu)?0u:mode;if(mode!=0xFFFFFFFFu&&mode>=n){if(g_unimpl_trace){dp_pc('E');dp_pc('D');dp_pc('S');dp_pc(' ');dp_hex(mode);dp_pc('=');dp_pc('0');dp_pc('\r');dp_pc('\n');}return 0;}uint8_t*m=(uint8_t*)pdm;*(uint16_t*)(m+36)=220;*(DWORD*)(m+40)=0x5C0000u;*(DWORD*)(m+104)=32u;*(DWORD*)(m+108)=dp_modes[idx].w;*(DWORD*)(m+112)=dp_modes[idx].h;*(DWORD*)(m+120)=60u;if(g_unimpl_trace){dp_pc('E');dp_pc('D');dp_pc('S');dp_pc(' ');dp_hex(mode);dp_pc('=');dp_pc('1');dp_pc('\r');dp_pc('\n');}return 1;}
static int dp_GetSystemMetrics(int i){switch(i){case 0:return 1024;case 1:return 768;case 4:return 32;default:return 0;}}
static BOOL dp_EnumDisplayMonitors(void*hdc,const void*clip,void*proc,uint64_t data){(void)hdc;(void)clip;if(proc){typedef int(*MEP)(void*,void*,void*,uint64_t);static int32_t rc[4]={0,0,1024,768};((MEP)proc)((void*)0x1,(void*)0,rc,data);}return 1;}
static void* dp_MonitorFromWindow(void*h,DWORD f){(void)h;(void)f;return (void*)0x1;}
static void* dp_MonitorFromPoint(uint64_t pt,DWORD f){(void)pt;(void)f;return (void*)0x1;}
static BOOL dp_GetMonitorInfoA(void*h,void*mi){(void)h;if(mi){uint8_t*m=(uint8_t*)mi;int32_t*r=(int32_t*)(m+4);r[0]=0;r[1]=0;r[2]=1024;r[3]=768;r[4]=0;r[5]=0;r[6]=1024;r[7]=768;*(DWORD*)(m+36)=1u;}return 1;}
static NTSTATUS dp_D3DKMTEnumAdapters2(void*p){if(!p)return (NTSTATUS)0xC000000D;DWORD*num=(DWORD*)p;void**parr=(void**)((uint8_t*)p+8);if(!*parr){*num=1u;return 0;}uint8_t*a=(uint8_t*)*parr;*(DWORD*)(a+0)=1u;*(DWORD*)(a+4)=1u;*(LONG*)(a+8)=0;*(DWORD*)(a+12)=1u;*(DWORD*)(a+16)=0u;*num=1u;return 0;}
static NTSTATUS dp_D3DKMTEnumAdapters(void*p){if(!p)return (NTSTATUS)0xC000000D;DWORD*num=(DWORD*)p;*num=1u;uint8_t*a=(uint8_t*)p+8;*(DWORD*)(a+0)=1u;*(DWORD*)(a+4)=1u;*(LONG*)(a+8)=0;return 0;}
static NTSTATUS dp_D3DKMTOpenAdapter(void*p){if(!p)return (NTSTATUS)0xC000000D;uint8_t*x=(uint8_t*)p;*(DWORD*)(x+8)=1u;*(DWORD*)(x+12)=1u;*(LONG*)(x+16)=0;return 0;}
static NTSTATUS dp_D3DKMTQueryAdapterInfo(void*p){if(!p)return 0;uint8_t*x=(uint8_t*)p;DWORD type=*(DWORD*)(x+4);void*pd=*(void**)(x+8);DWORD sz=*(DWORD*)(x+16);if(g_unimpl_trace){dp_pc('Q');dp_pc('A');dp_pc('I');dp_pc(' ');dp_hex(type);dp_pc('/');dp_hex(sz);dp_pc('\r');dp_pc('\n');}
if(!pd||!sz)return 0;
for(DWORD i=0;i<sz;i++)((uint8_t*)pd)[i]=0;
if(sz>=4){
if(type==0x01u){if(sz>=8){((WCHAR*)((uint8_t*)pd+4))[0]=0;}}
else if(type==0x0du)*(DWORD*)pd=2000u;
else if(type==0x0fu)*(DWORD*)pd=0x7u;
else if(type==0x1eu)*(DWORD*)pd=1u;
}
return 0;}
static NTSTATUS dp_D3DKMTok(void*p){(void)p;return 0;}
static void dp_kt(const char*s){dp_pc('K');dp_pc('M');dp_pc('T');dp_pc(':');for(int i=0;s[i];i++)dp_pc(s[i]);dp_pc('\r');dp_pc('\n');}
static NTSTATUS dp_D3DKMTCreateDevice(void*p){if(g_unimpl_trace)dp_kt("CreateDevice");if(p)*(DWORD*)((uint8_t*)p+8)=0xD0D00001u;return 0;}
static NTSTATUS dp_D3DKMTCreateContext(void*p){if(g_unimpl_trace)dp_kt("CreateContext");if(p)*(DWORD*)((uint8_t*)p+32)=0xC0C00001u;return 0;}
static NTSTATUS dp_D3DKMTCreateContextVirtual(void*p){if(g_unimpl_trace)dp_kt("CreateContextVirtual");if(p)*(DWORD*)((uint8_t*)p+32)=0xC0C00002u;return 0;}
static NTSTATUS dp_D3DKMTGetSharedResourceAdapterLuid(void*p){if(g_unimpl_trace)dp_kt("GetSharedResourceAdapterLuid");if(p){*(DWORD*)((uint8_t*)p+8)=1u;*(DWORD*)((uint8_t*)p+12)=0u;}return 0;}
#define DKMT_LIST(X) X(D3DKMTEscape) X(D3DKMTMakeResident) X(D3DKMTPresent) X(D3DKMTEvict) X(D3DKMTDestroyAllocation2) X(D3DKMTLock2) X(D3DKMTCreateAllocation) X(D3DKMTMapGpuVirtualAddress) X(D3DKMTDestroyContext) X(D3DKMTDestroyAllocation) X(D3DKMTFreeGpuVirtualAddress) X(D3DKMTCreateHwQueue) X(D3DKMTSharedPrimaryUnLockNotification) X(D3DKMTRegisterTrimNotification) X(D3DKMTWaitForSynchronizationObjectFromCpu) X(D3DKMTUnregisterTrimNotification) X(D3DKMTDestroyOverlay) X(D3DKMTGetSharedPrimaryHandle) X(D3DKMTSubmitPresentToHwQueue) X(D3DKMTUnlock2) X(D3DKMTUpdateAllocationProperty) X(D3DKMTWaitForSynchronizationObject) X(D3DKMTDestroySynchronizationObject) X(D3DKMTQueryStatistics) X(D3DKMTShareObjects) X(D3DKMTConfigureSharedResource) X(D3DKMTSetGammaRamp) X(D3DKMTCreateSynchronizationObject2) X(D3DKMTCheckOcclusion) X(D3DKMTGetDisplayModeList) X(D3DKMTReclaimAllocations) X(D3DKMTCreateSynchronizationObject) X(D3DKMTUpdateGpuVirtualAddress) X(D3DKMTDestroyDCFromMemory) X(D3DKMTOpenResource) X(D3DKMTQueryResourceInfoFromNtHandle) X(D3DKMTDestroyPagingQueue) X(D3DKMTCreateAllocation2) X(D3DKMTQueryAllocationResidency) X(D3DKMTUpdateOverlay) X(D3DKMTSharedPrimaryLockNotification) X(D3DKMTSetDisplayPrivateDriverFormat) X(D3DKMTSubmitCommand) X(D3DKMTRender) X(D3DKMTCheckExclusiveOwnership) X(D3DKMTQueryVidPnExclusiveOwnership) X(D3DKMTDestroyHwQueue) X(D3DKMTInvalidateCache) X(D3DKMTSignalSynchronizationObjectFromGpu) X(D3DKMTSetQueuedLimit) X(D3DKMTWaitForSynchronizationObjectFromGpu) X(D3DKMTSetDisplayMode) X(D3DKMTSubmitSignalSyncObjectsToHwQueue) X(D3DKMTSetVidPnSourceOwner1) X(D3DKMTSetProperties) X(D3DKMTSignalSynchronizationObject) X(D3DKMTReclaimAllocations2) X(D3DKMTSubmitCommandToHwQueue) X(D3DKMTReleaseProcessVidPnSourceOwners) X(D3DKMTCreatePagingQueue) X(D3DKMTSubmitWaitForSyncObjectsToHwQueue) X(D3DKMTCreateDCFromMemory) X(D3DKMTDestroyDevice) X(D3DKMTReserveGpuVirtualAddress) X(D3DKMTGetMultisampleMethodList) X(D3DKMTCheckMonitorPowerState) X(D3DKMTSignalSynchronizationObjectFromGpu2) X(D3DKMTSetAllocationPriority) X(D3DKMTQueryResourceInfo) X(D3DKMTSignalSynchronizationObject2) X(D3DKMTGetScanLine) X(D3DKMTMarkDeviceAsError) X(D3DKMTUnlock) X(D3DKMTLock) X(D3DKMTOpenResource2) X(D3DKMTGetContextSchedulingPriority) X(D3DKMTWaitForSynchronizationObject2) X(D3DKMTSignalSynchronizationObjectFromCpu) X(D3DKMTCreateOverlay) X(D3DKMTFlipOverlay) X(D3DKMTOpenSyncObjectFromNtHandle2) X(D3DKMTGetOverlayState) X(D3DKMTOfferAllocations) X(D3DKMTGetResourcePresentPrivateDriverData) X(D3DKMTGetDeviceState) X(D3DKMTOpenResourceFromNtHandle) X(D3DKMTSetContextSchedulingPriority) X(D3DKMTGetMultiPlaneOverlayCaps) X(D3DKMTWaitForVerticalBlankEvent) X(D3DKMTSetVidPnSourceOwner) X(D3DKMTGetDeviceState2) X(D3DKMTSetStereoEnabled) X(D3DKMTGetSharedPrimaryHandleFromNtHandle) X(D3DKMTOpenSyncObjectFromNtHandle) X(D3DKMTQueryProcessOfferInfo)
#define DKMT_DEF(n) static NTSTATUS dp_##n(void*p){if(g_unimpl_trace)dp_kt(#n+6);(void)p;return 0;}
DKMT_LIST(DKMT_DEF)
uint64_t win32_display_resolve(const char* func){
if(dp_streq(func,"D3DKMTCreateDevice"))return (uint64_t)(uintptr_t)&dp_D3DKMTCreateDevice;
if(dp_streq(func,"D3DKMTCreateContext"))return (uint64_t)(uintptr_t)&dp_D3DKMTCreateContext;
if(dp_streq(func,"D3DKMTCreateContextVirtual"))return (uint64_t)(uintptr_t)&dp_D3DKMTCreateContextVirtual;
if(dp_streq(func,"D3DKMTGetSharedResourceAdapterLuid"))return (uint64_t)(uintptr_t)&dp_D3DKMTGetSharedResourceAdapterLuid;
#define DKMT_RES(n) if(dp_streq(func,#n))return (uint64_t)(uintptr_t)&dp_##n;
DKMT_LIST(DKMT_RES)
if(dp_streq(func,"EnumDisplayDevicesA"))return (uint64_t)(uintptr_t)&dp_EnumDisplayDevicesA;
if(dp_streq(func,"EnumDisplayDevicesW"))return (uint64_t)(uintptr_t)&dp_EnumDisplayDevicesW;
if(dp_streq(func,"EnumDisplaySettingsA")||dp_streq(func,"EnumDisplaySettingsW")||dp_streq(func,"EnumDisplaySettingsExA")||dp_streq(func,"EnumDisplaySettingsExW"))return (uint64_t)(uintptr_t)&dp_EnumDisplaySettings;
if(dp_streq(func,"GetSystemMetrics"))return (uint64_t)(uintptr_t)&dp_GetSystemMetrics;
if(dp_streq(func,"EnumDisplayMonitors"))return (uint64_t)(uintptr_t)&dp_EnumDisplayMonitors;
if(dp_streq(func,"MonitorFromWindow"))return (uint64_t)(uintptr_t)&dp_MonitorFromWindow;
if(dp_streq(func,"MonitorFromPoint")||dp_streq(func,"MonitorFromRect"))return (uint64_t)(uintptr_t)&dp_MonitorFromPoint;
if(dp_streq(func,"GetMonitorInfoA")||dp_streq(func,"GetMonitorInfoW"))return (uint64_t)(uintptr_t)&dp_GetMonitorInfoA;
if(dp_streq(func,"D3DKMTEnumAdapters2"))return (uint64_t)(uintptr_t)&dp_D3DKMTEnumAdapters2;
if(dp_streq(func,"D3DKMTEnumAdapters"))return (uint64_t)(uintptr_t)&dp_D3DKMTEnumAdapters;
if(dp_streq(func,"D3DKMTOpenAdapterFromDeviceName")||dp_streq(func,"D3DKMTOpenAdapterFromHdc")||dp_streq(func,"D3DKMTOpenAdapterFromGdiDisplayName")||dp_streq(func,"D3DKMTOpenAdapterFromLuid"))return (uint64_t)(uintptr_t)&dp_D3DKMTOpenAdapter;
if(dp_streq(func,"D3DKMTQueryAdapterInfo"))return (uint64_t)(uintptr_t)&dp_D3DKMTQueryAdapterInfo;
if(dp_streq(func,"D3DKMTCloseAdapter")||dp_streq(func,"D3DKMTQueryVideoMemoryInfo"))return (uint64_t)(uintptr_t)&dp_D3DKMTok;
return 0;}
