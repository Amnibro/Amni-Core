#include <stdint.h>
#include <stddef.h>
typedef int32_t HRESULT;typedef int BOOL;typedef uint32_t DWORD;typedef void* HANDLE;typedef uint16_t WCHAR;
static int cm_streq(const char*a,const char*b){if(!a||!b)return 0;while(*a&&*b){if(*a!=*b)return 0;a++;b++;}return *a==*b;}
/* COM/shell fns that return interface pointers via OUTPUT args MUST null the output + return a failure
   HRESULT -- else the stub leaves the caller's pointer uninitialized and it calls a garbage vtable. */
#define E_FAILH ((HRESULT)0x80004005)
#define REGDB_NOTREG ((HRESULT)0x80040154)
static HRESULT cm_CoInitialize(void*p){(void)p;return 0;}
static HRESULT cm_CoInitializeEx(void*p,DWORD d){(void)p;(void)d;return 0;}
static void cm_CoUninitialize(void){}
static HRESULT cm_OleInitialize(void*p){(void)p;return 0;}
static void cm_OleUninitialize(void){}
static HRESULT cm_CoCreateInstance(const void*cls,void*o,DWORD ctx,const void*iid,void**ppv){(void)cls;(void)o;(void)ctx;(void)iid;if(ppv)*ppv=0;return REGDB_NOTREG;}
static HRESULT cm_CoGetClassObject(const void*cls,DWORD ctx,void*si,const void*iid,void**ppv){(void)cls;(void)ctx;(void)si;(void)iid;if(ppv)*ppv=0;return REGDB_NOTREG;}
static HRESULT cm_SHGetDesktopFolder(void**ppshf){if(ppshf)*ppshf=0;return E_FAILH;}
static HRESULT cm_SHGetSpecialFolderLocation(void*h,int csidl,void**ppidl){(void)h;(void)csidl;if(ppidl)*ppidl=0;return E_FAILH;}
static BOOL cm_SHGetPathFromIDListW(const void*pidl,WCHAR*path){(void)pidl;if(path)path[0]=0;return 0;}
static BOOL cm_SHGetSpecialFolderPathW(void*h,WCHAR*path,int csidl,BOOL cr){(void)h;(void)csidl;(void)cr;if(path)path[0]=0;return 0;}
static uint64_t cm_SHGetFileInfoW(const WCHAR*p,DWORD a,void*psfi,unsigned cb,unsigned fl){(void)p;(void)a;(void)psfi;(void)cb;(void)fl;return 0;}
static DWORD cm_CommDlgExtendedError(void){return 0;}
static int32_t cm_CompareFileTime(const uint64_t*a,const uint64_t*b){if(!a||!b)return 0;return *a<*b?-1:(*a>*b?1:0);}
static BOOL cm_CopyFileExW(const WCHAR*a,const WCHAR*b,void*pr,void*d,BOOL*c,DWORD f){(void)a;(void)b;(void)pr;(void)d;(void)c;(void)f;return 1;}
static uint8_t cm_heap[1<<20];static uint64_t cm_off=0;
static void* cm_CoTaskMemAlloc(uint64_t sz){sz=(sz+15)&~15ull;if(!sz||cm_off+sz>sizeof(cm_heap))return 0;void*p=&cm_heap[cm_off];cm_off+=sz;return p;}
static void cm_CoTaskMemFree(void*p){(void)p;}
static void* cm_SHBrowseForFolderW(void*bi){(void)bi;return 0;}
static int cm_SHFileOperationW(void*op){(void)op;return 0;}
static void cm_SHChangeNotify(long e,unsigned f,const void*a,const void*b){(void)e;(void)f;(void)a;(void)b;}
static BOOL cm_ShellExecuteExW(void*info){(void)info;return 0;}
static uint64_t cm_ShellExecuteW(void*h,const WCHAR*op,const WCHAR*f,const WCHAR*pr,const WCHAR*dir,int sh){(void)h;(void)op;(void)f;(void)pr;(void)dir;(void)sh;return 33;}
uint64_t win32_com_resolve(const char* func){
if(cm_streq(func,"CoInitialize"))return (uint64_t)(uintptr_t)&cm_CoInitialize;
if(cm_streq(func,"CoInitializeEx"))return (uint64_t)(uintptr_t)&cm_CoInitializeEx;
if(cm_streq(func,"CoUninitialize"))return (uint64_t)(uintptr_t)&cm_CoUninitialize;
if(cm_streq(func,"OleInitialize"))return (uint64_t)(uintptr_t)&cm_OleInitialize;
if(cm_streq(func,"OleUninitialize"))return (uint64_t)(uintptr_t)&cm_OleUninitialize;
if(cm_streq(func,"CoCreateInstance"))return (uint64_t)(uintptr_t)&cm_CoCreateInstance;
if(cm_streq(func,"CoGetClassObject"))return (uint64_t)(uintptr_t)&cm_CoGetClassObject;
if(cm_streq(func,"SHGetDesktopFolder"))return (uint64_t)(uintptr_t)&cm_SHGetDesktopFolder;
if(cm_streq(func,"SHGetSpecialFolderLocation"))return (uint64_t)(uintptr_t)&cm_SHGetSpecialFolderLocation;
if(cm_streq(func,"SHGetPathFromIDListW"))return (uint64_t)(uintptr_t)&cm_SHGetPathFromIDListW;
if(cm_streq(func,"SHGetSpecialFolderPathW"))return (uint64_t)(uintptr_t)&cm_SHGetSpecialFolderPathW;
if(cm_streq(func,"SHGetFileInfoW"))return (uint64_t)(uintptr_t)&cm_SHGetFileInfoW;
if(cm_streq(func,"CommDlgExtendedError"))return (uint64_t)(uintptr_t)&cm_CommDlgExtendedError;
if(cm_streq(func,"CompareFileTime"))return (uint64_t)(uintptr_t)&cm_CompareFileTime;
if(cm_streq(func,"CopyFileExW"))return (uint64_t)(uintptr_t)&cm_CopyFileExW;
if(cm_streq(func,"CoTaskMemAlloc"))return (uint64_t)(uintptr_t)&cm_CoTaskMemAlloc;
if(cm_streq(func,"CoTaskMemFree"))return (uint64_t)(uintptr_t)&cm_CoTaskMemFree;
if(cm_streq(func,"SHBrowseForFolderW"))return (uint64_t)(uintptr_t)&cm_SHBrowseForFolderW;
if(cm_streq(func,"SHFileOperationW"))return (uint64_t)(uintptr_t)&cm_SHFileOperationW;
if(cm_streq(func,"SHChangeNotify"))return (uint64_t)(uintptr_t)&cm_SHChangeNotify;
if(cm_streq(func,"ShellExecuteExW"))return (uint64_t)(uintptr_t)&cm_ShellExecuteExW;
if(cm_streq(func,"ShellExecuteW"))return (uint64_t)(uintptr_t)&cm_ShellExecuteW;
return 0;}
