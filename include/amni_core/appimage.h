#ifndef AMNI_CORE_APPIMAGE_H
#define AMNI_CORE_APPIMAGE_H
#include <stdint.h>
#define AMNI_APPIMAGE_MAX 8u
#define AMNI_APPIMAGE_PATH_MAX 96u
#define AMNI_APPIMAGE_NAME_MAX 48u
typedef struct{
    uint32_t in_use;
    uint32_t integrity_ok;
    uint32_t exec_count;
    uint64_t size_bytes;
    char path[AMNI_APPIMAGE_PATH_MAX];
    char name[AMNI_APPIMAGE_NAME_MAX];
}amni_appimage_entry_t;
typedef struct{
    amni_appimage_entry_t images[AMNI_APPIMAGE_MAX];
    uint64_t registers;
    uint64_t unregisters;
    uint64_t execs;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_integrity;
}amni_appimage_ctx_t;
void amni_appimage_init(amni_appimage_ctx_t* ctx);
int amni_appimage_register(amni_appimage_ctx_t* ctx, const char* path, const char* name, uint64_t size_bytes, uint32_t integrity_ok);
int amni_appimage_unregister(amni_appimage_ctx_t* ctx, const char* path);
int amni_appimage_exec(amni_appimage_ctx_t* ctx, const char* path);
uint32_t amni_appimage_count(const amni_appimage_ctx_t* ctx);
#endif
