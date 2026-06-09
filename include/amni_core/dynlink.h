#ifndef AMNI_CORE_DYNLINK_H
#define AMNI_CORE_DYNLINK_H
#include <stdint.h>

#define AMNI_DYNLINK_MAX_LIBS    64u
#define AMNI_DYNLINK_MAX_SYMBOLS 1024u
#define AMNI_DYNLINK_NAME_LEN    32u
#define AMNI_DYNLINK_INVALID_ID  0xFFFFFFFFu

/* Shared library entry */
typedef struct {
    uint32_t id;
    char name[AMNI_DYNLINK_NAME_LEN];
    uint32_t vram_base;       /* load address in VRAM */
    uint32_t size;
    uint32_t ref_count;
    uint8_t  loaded;
} amni_shared_lib_t;

/* Symbol table entry */
typedef struct {
    char name[AMNI_DYNLINK_NAME_LEN];
    uint32_t lib_id;          /* owning library */
    uint32_t offset;          /* offset from lib vram_base */
    uint8_t  exported;        /* 1 = public symbol */
} amni_symbol_t;

/* Dynamic linker context */
typedef struct {
    amni_shared_lib_t libs[AMNI_DYNLINK_MAX_LIBS];
    uint32_t lib_count;
    uint32_t next_lib_id;
    amni_symbol_t symbols[AMNI_DYNLINK_MAX_SYMBOLS];
    uint32_t symbol_count;
} amni_dynlink_ctx_t;

void amni_dynlink_init(amni_dynlink_ctx_t* ctx);

/* Library management */
uint32_t amni_dynlink_load(amni_dynlink_ctx_t* ctx, const char* name,
                           uint32_t vram_base, uint32_t size);
int amni_dynlink_unload(amni_dynlink_ctx_t* ctx, uint32_t lib_id);
amni_shared_lib_t* amni_dynlink_find(amni_dynlink_ctx_t* ctx, const char* name);
int amni_dynlink_addref(amni_dynlink_ctx_t* ctx, uint32_t lib_id);

/* Symbol management */
int amni_dynlink_register_symbol(amni_dynlink_ctx_t* ctx, uint32_t lib_id,
                                 const char* name, uint32_t offset, uint8_t exported);
uint32_t amni_dynlink_resolve(amni_dynlink_ctx_t* ctx, const char* name);
uint32_t amni_dynlink_symbol_count(const amni_dynlink_ctx_t* ctx, uint32_t lib_id);

#endif
