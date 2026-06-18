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
uint64_t win32_kernel_resolve(const char* func){
if(kk_streq(func,"GetDiskFreeSpaceW"))return (uint64_t)(uintptr_t)&kk_GetDiskFreeSpaceW;
if(kk_streq(func,"GetDiskFreeSpaceExW"))return (uint64_t)(uintptr_t)&kk_GetDiskFreeSpaceExW;
if(kk_streq(func,"GetVolumeInformationW"))return (uint64_t)(uintptr_t)&kk_GetVolumeInformationW;
if(kk_streq(func,"GetDriveTypeW"))return (uint64_t)(uintptr_t)&kk_GetDriveTypeW;
if(kk_streq(func,"GetLogicalDrives"))return (uint64_t)(uintptr_t)&kk_GetLogicalDrives;
if(kk_streq(func,"GetLogicalDriveStringsW"))return (uint64_t)(uintptr_t)&kk_GetLogicalDriveStringsW;
return 0;}
