#include <stdint.h>
#include <stddef.h>
typedef uint16_t WCHAR;typedef int BOOL;typedef uint32_t DWORD;typedef uint64_t ULONGLONG;typedef unsigned int UINT;
static int kk_streq(const char*a,const char*b){if(!a||!b)return 0;while(*a&&*b){if(*a!=*b)return 0;a++;b++;}return *a==*b;}
static BOOL kk_GetDiskFreeSpaceW(const WCHAR*root,DWORD*spc,DWORD*bps,DWORD*fc,DWORD*tc){(void)root;if(spc)*spc=8;if(bps)*bps=512;if(fc)*fc=2000000u;if(tc)*tc=4000000u;return 1;}
static BOOL kk_GetDiskFreeSpaceExW(const WCHAR*dir,ULONGLONG*freeAvail,ULONGLONG*total,ULONGLONG*totalFree){(void)dir;ULONGLONG t=(ULONGLONG)20*1024*1024*1024,f=(ULONGLONG)10*1024*1024*1024;if(freeAvail)*freeAvail=f;if(total)*total=t;if(totalFree)*totalFree=f;return 1;}
static BOOL kk_GetVolumeInformationW(const WCHAR*root,WCHAR*vn,DWORD vnsz,DWORD*ser,DWORD*maxc,DWORD*flags,WCHAR*fsn,DWORD fssz){(void)root;if(vn&&vnsz){const char*n="Amni";DWORD i=0;for(;n[i]&&i+1<vnsz;i++)vn[i]=(WCHAR)n[i];vn[i]=0;}if(ser)*ser=0x414D4E49u;if(maxc)*maxc=255;if(flags)*flags=0;if(fsn&&fssz){const char*n="NTFS";DWORD i=0;for(;n[i]&&i+1<fssz;i++)fsn[i]=(WCHAR)n[i];fsn[i]=0;}return 1;}
static UINT kk_GetDriveTypeW(const WCHAR*root){(void)root;return 3u;}
static DWORD kk_GetLogicalDrives(void){return 0x4u;}
static DWORD kk_GetLogicalDriveStringsW(DWORD sz,WCHAR*buf){if(buf&&sz>=4){buf[0]='C';buf[1]=':';buf[2]='\\';buf[3]=0;buf[4]=0;return 4;}return 4;}
typedef void* HANDLE;
#define INVH ((uint64_t)-1)
/* handle-returning fns MUST return INVALID_HANDLE_VALUE(-1) on failure, not 0 (which apps deref as a valid handle) */
static uint64_t kk_FindFirstStreamW(const WCHAR*f,int lvl,void*d,DWORD fl){(void)f;(void)lvl;(void)d;(void)fl;return INVH;}
static BOOL kk_FindNextStreamW(HANDLE h,void*d){(void)h;(void)d;return 0;}
static uint64_t kk_CreateToolhelp32Snapshot(DWORD f,DWORD pid){(void)f;(void)pid;return INVH;}
static BOOL kk_Process32FirstW(HANDLE h,void*e){(void)h;(void)e;return 0;}
static BOOL kk_Process32NextW(HANDLE h,void*e){(void)h;(void)e;return 0;}
static uint64_t kk_FindFirstChangeNotificationW(const WCHAR*p,BOOL sub,DWORD filt){(void)p;(void)sub;(void)filt;return INVH;}
static BOOL kk_FindNextChangeNotification(HANDLE h){(void)h;return 0;}
static BOOL kk_FindCloseChangeNotification(HANDLE h){(void)h;return 1;}
static BOOL kk_CreateHardLinkW(const WCHAR*a,const WCHAR*b,void*sa){(void)a;(void)b;(void)sa;return 1;}
static BOOL kk_MoveFileWithProgressW(const WCHAR*a,const WCHAR*b,void*p,void*d,DWORD f){(void)a;(void)b;(void)p;(void)d;(void)f;return 1;}
static BOOL kk_SetFileTime(HANDLE h,const void*c,const void*a,const void*w){(void)h;(void)c;(void)a;(void)w;return 1;}
static BOOL kk_FileTimeToDosDateTime(const void*ft,uint16_t*d,uint16_t*t){(void)ft;if(d)*d=0x21;if(t)*t=0;return 1;}
static BOOL kk_FileTimeToLocalFileTime(const void*ft,void*lft){if(ft&&lft)*(uint64_t*)lft=*(const uint64_t*)ft;return 1;}
static DWORD kk_SetFilePointer(HANDLE h,long lo,long*hi,DWORD m){(void)h;(void)lo;(void)hi;(void)m;return 0;}
static DWORD kk_GetCompressedFileSizeW(const WCHAR*f,DWORD*hi){(void)f;if(hi)*hi=0;return 0;}
static uint16_t kk_GetSystemDefaultLangID(void){return 0x0409;}
static uint64_t kk_GlobalSize(void*h){(void)h;return 0;}
static uint64_t kk_GetLargePageMinimum(void){return 0;}
static BOOL kk_SetPriorityClass(HANDLE h,DWORD c){(void)h;(void)c;return 1;}
static BOOL kk_DeviceIoControl(HANDLE h,DWORD code,void*ib,DWORD ibs,void*ob,DWORD obs,DWORD*ret,void*ov){(void)h;(void)code;(void)ib;(void)ibs;(void)ob;(void)obs;(void)ov;if(ret)*ret=0;return 0;}
uint64_t win32_kernel_resolve(const char* func){
if(kk_streq(func,"FindFirstStreamW"))return (uint64_t)(uintptr_t)&kk_FindFirstStreamW;
if(kk_streq(func,"FindNextStreamW"))return (uint64_t)(uintptr_t)&kk_FindNextStreamW;
if(kk_streq(func,"CreateToolhelp32Snapshot"))return (uint64_t)(uintptr_t)&kk_CreateToolhelp32Snapshot;
if(kk_streq(func,"Process32FirstW"))return (uint64_t)(uintptr_t)&kk_Process32FirstW;
if(kk_streq(func,"Process32NextW"))return (uint64_t)(uintptr_t)&kk_Process32NextW;
if(kk_streq(func,"FindFirstChangeNotificationW"))return (uint64_t)(uintptr_t)&kk_FindFirstChangeNotificationW;
if(kk_streq(func,"FindNextChangeNotification"))return (uint64_t)(uintptr_t)&kk_FindNextChangeNotification;
if(kk_streq(func,"FindCloseChangeNotification"))return (uint64_t)(uintptr_t)&kk_FindCloseChangeNotification;
if(kk_streq(func,"CreateHardLinkW"))return (uint64_t)(uintptr_t)&kk_CreateHardLinkW;
if(kk_streq(func,"MoveFileWithProgressW"))return (uint64_t)(uintptr_t)&kk_MoveFileWithProgressW;
if(kk_streq(func,"SetFileTime"))return (uint64_t)(uintptr_t)&kk_SetFileTime;
if(kk_streq(func,"FileTimeToDosDateTime"))return (uint64_t)(uintptr_t)&kk_FileTimeToDosDateTime;
if(kk_streq(func,"FileTimeToLocalFileTime"))return (uint64_t)(uintptr_t)&kk_FileTimeToLocalFileTime;
if(kk_streq(func,"SetFilePointer"))return (uint64_t)(uintptr_t)&kk_SetFilePointer;
if(kk_streq(func,"GetCompressedFileSizeW"))return (uint64_t)(uintptr_t)&kk_GetCompressedFileSizeW;
if(kk_streq(func,"GetSystemDefaultLangID"))return (uint64_t)(uintptr_t)&kk_GetSystemDefaultLangID;
if(kk_streq(func,"GlobalSize"))return (uint64_t)(uintptr_t)&kk_GlobalSize;
if(kk_streq(func,"GetLargePageMinimum"))return (uint64_t)(uintptr_t)&kk_GetLargePageMinimum;
if(kk_streq(func,"SetPriorityClass"))return (uint64_t)(uintptr_t)&kk_SetPriorityClass;
if(kk_streq(func,"DeviceIoControl"))return (uint64_t)(uintptr_t)&kk_DeviceIoControl;
if(kk_streq(func,"GetDiskFreeSpaceW"))return (uint64_t)(uintptr_t)&kk_GetDiskFreeSpaceW;
if(kk_streq(func,"GetDiskFreeSpaceExW"))return (uint64_t)(uintptr_t)&kk_GetDiskFreeSpaceExW;
if(kk_streq(func,"GetVolumeInformationW"))return (uint64_t)(uintptr_t)&kk_GetVolumeInformationW;
if(kk_streq(func,"GetDriveTypeW"))return (uint64_t)(uintptr_t)&kk_GetDriveTypeW;
if(kk_streq(func,"GetLogicalDrives"))return (uint64_t)(uintptr_t)&kk_GetLogicalDrives;
if(kk_streq(func,"GetLogicalDriveStringsW"))return (uint64_t)(uintptr_t)&kk_GetLogicalDriveStringsW;
return 0;}
