#ifndef AMNI_CORE_NBD_SERVER_H
#define AMNI_CORE_NBD_SERVER_H
#include <stdint.h>
#define AMNI_NBD_EXPORT_MAX 8
#define AMNI_NBD_NAME_MAX 24
typedef struct{
    uint32_t in_use;
    char name[AMNI_NBD_NAME_MAX];
    uint64_t size_bytes;
    uint32_t read_only;
    uint32_t connected;
    uint64_t bytes_read;
    uint64_t bytes_written;
}amni_nbd_export_t;
typedef struct{
    amni_nbd_export_t exports[AMNI_NBD_EXPORT_MAX];
    uint64_t adds;
    uint64_t connects;
    uint64_t disconnects;
    uint64_t reads;
    uint64_t writes;
    uint64_t rejected_dup_name;
    uint64_t rejected_readonly_write;
    uint64_t rejected_unknown;
    uint64_t rejected_full;
}amni_nbd_ctx_t;
void amni_nbd_init(amni_nbd_ctx_t* ctx);
int amni_nbd_add(amni_nbd_ctx_t* ctx, const char* name, uint64_t size_bytes, uint32_t read_only);
int amni_nbd_connect(amni_nbd_ctx_t* ctx, const char* name);
int amni_nbd_disconnect(amni_nbd_ctx_t* ctx, const char* name);
int amni_nbd_read(amni_nbd_ctx_t* ctx, const char* name, uint64_t bytes);
int amni_nbd_write(amni_nbd_ctx_t* ctx, const char* name, uint64_t bytes);
uint32_t amni_nbd_count(const amni_nbd_ctx_t* ctx);
#endif
