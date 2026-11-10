#ifndef AMNI_CORE_WIN32_THUNKS_H
#define AMNI_CORE_WIN32_THUNKS_H
#include <stdint.h>

#if defined(__x86_64__) || defined(_M_X64)
#define AMNI_MS_ABI __attribute__((ms_abi))
#define AMNI_SYSV_ABI __attribute__((sysv_abi))
#else
#define AMNI_MS_ABI
#define AMNI_SYSV_ABI
#endif

typedef uint64_t (AMNI_MS_ABI *amni_win32_write_fn)(int, const void*, uint64_t);
typedef void     (AMNI_MS_ABI *amni_win32_exit_fn)(int);
typedef int      (AMNI_MS_ABI *amni_win32_filewrite_fn)(const char*, const void*, uint64_t);
typedef int      (AMNI_MS_ABI *amni_win32_fileread_fn)(const char*, void*, uint32_t);

void AMNI_SYSV_ABI amni_win32_set_output(amni_win32_write_fn write_fn);
void AMNI_SYSV_ABI amni_win32_set_exit(amni_win32_exit_fn exit_fn);
void AMNI_SYSV_ABI amni_win32_set_filewrite(amni_win32_filewrite_fn filewrite_fn);
void AMNI_SYSV_ABI amni_win32_set_fileread(amni_win32_fileread_fn fileread_fn);
void AMNI_SYSV_ABI amni_win32_set_cmdline(const char* cmdline);
void AMNI_SYSV_ABI amni_win32_set_pool(void* (*a)(uint64_t), void (*f)(void*));
void AMNI_SYSV_ABI amni_win32_set_dll_loader(void* (*ld)(const char*), uint64_t (*sym)(void*, const char*));
void AMNI_SYSV_ABI amni_win32_set_resolver(uint64_t (*r)(const char*, const char*));
uint64_t AMNI_SYSV_ABI amni_win32_resolve(const char* dll, const char* func);
uint64_t AMNI_SYSV_ABI amni_win32_unimpl_addr(void);
uint16_t* AMNI_SYSV_ABI amni_win32_cmdlineW(void);
void AMNI_SYSV_ABI amni_win32_set_gui_yield(int enable, void (*yield_cb)(void*), void* ctx);
int  AMNI_SYSV_ABI amni_win32_inject_mouse(uint32_t msg, uint32_t wParam, int32_t x, int32_t y);
int  AMNI_SYSV_ABI amni_win32_inject_key(uint32_t msg, uint32_t vk, uint32_t scancode);
void AMNI_SYSV_ABI amni_win32_proc_reset(void);
void AMNI_SYSV_ABI amni_win32_set_guest32(int64_t (*call)(uint32_t fn, const uint32_t* args, int n));
#endif

