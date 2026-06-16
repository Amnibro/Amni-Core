#ifndef AMNI_CORE_WIN32_THUNKS_H
#define AMNI_CORE_WIN32_THUNKS_H
#include <stdint.h>
void amni_win32_set_output(uint64_t (*write_fn)(int, const void*, uint64_t));
void amni_win32_set_exit(void (*exit_fn)(int));
void amni_win32_set_filewrite(int (*filewrite_fn)(const char*, const void*, uint64_t));
void amni_win32_set_fileread(int (*fileread_fn)(const char*, void*, uint32_t));
void amni_win32_set_cmdline(const char* cmdline);
uint64_t amni_win32_resolve(const char* dll, const char* func);
uint64_t amni_win32_unimpl_addr(void);
#endif
