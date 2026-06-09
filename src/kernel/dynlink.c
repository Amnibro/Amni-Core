#include <string.h>
#include "amni_core/dynlink.h"

void amni_dynlink_init(amni_dynlink_ctx_t* ctx) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->next_lib_id = 1;
}

uint32_t amni_dynlink_load(amni_dynlink_ctx_t* ctx, const char* name,
                           uint32_t vram_base, uint32_t size) {
    if (!ctx || !name || !size) return AMNI_DYNLINK_INVALID_ID;
    if (ctx->lib_count >= AMNI_DYNLINK_MAX_LIBS) return AMNI_DYNLINK_INVALID_ID;

    /* Check for duplicate */
    for (uint32_t i = 0; i < ctx->lib_count; i++) {
        if (ctx->libs[i].loaded &&
            strncmp(ctx->libs[i].name, name, AMNI_DYNLINK_NAME_LEN) == 0) {
            /* Already loaded — bump ref count */
            ctx->libs[i].ref_count++;
            return ctx->libs[i].id;
        }
    }

    amni_shared_lib_t* lib = &ctx->libs[ctx->lib_count++];
    memset(lib, 0, sizeof(*lib));
    lib->id = ctx->next_lib_id++;
    strncpy(lib->name, name, AMNI_DYNLINK_NAME_LEN - 1);
    lib->name[AMNI_DYNLINK_NAME_LEN - 1] = '\0';
    lib->vram_base = vram_base;
    lib->size = size;
    lib->ref_count = 1;
    lib->loaded = 1;
    return lib->id;
}

static amni_shared_lib_t* lib_get(amni_dynlink_ctx_t* ctx, uint32_t lib_id) {
    for (uint32_t i = 0; i < ctx->lib_count; i++) {
        if (ctx->libs[i].id == lib_id && ctx->libs[i].loaded)
            return &ctx->libs[i];
    }
    return 0;
}

int amni_dynlink_unload(amni_dynlink_ctx_t* ctx, uint32_t lib_id) {
    if (!ctx) return 0;
    amni_shared_lib_t* lib = lib_get(ctx, lib_id);
    if (!lib) return 0;
    if (lib->ref_count > 1) {
        lib->ref_count--;
        return 1;
    }
    lib->ref_count = 0;
    lib->loaded = 0;

    /* Remove associated symbols */
    for (uint32_t i = 0; i < ctx->symbol_count; ) {
        if (ctx->symbols[i].lib_id == lib_id) {
            /* Shift remaining symbols */
            for (uint32_t j = i; j < ctx->symbol_count - 1; j++)
                ctx->symbols[j] = ctx->symbols[j + 1];
            ctx->symbol_count--;
        } else {
            i++;
        }
    }
    return 1;
}

amni_shared_lib_t* amni_dynlink_find(amni_dynlink_ctx_t* ctx, const char* name) {
    if (!ctx || !name) return 0;
    for (uint32_t i = 0; i < ctx->lib_count; i++) {
        if (ctx->libs[i].loaded &&
            strncmp(ctx->libs[i].name, name, AMNI_DYNLINK_NAME_LEN) == 0)
            return &ctx->libs[i];
    }
    return 0;
}

int amni_dynlink_addref(amni_dynlink_ctx_t* ctx, uint32_t lib_id) {
    amni_shared_lib_t* lib = lib_get(ctx, lib_id);
    if (!lib) return 0;
    lib->ref_count++;
    return 1;
}

int amni_dynlink_register_symbol(amni_dynlink_ctx_t* ctx, uint32_t lib_id,
                                 const char* name, uint32_t offset, uint8_t exported) {
    if (!ctx || !name) return 0;
    if (ctx->symbol_count >= AMNI_DYNLINK_MAX_SYMBOLS) return 0;

    /* Verify library exists */
    amni_shared_lib_t* lib = lib_get(ctx, lib_id);
    if (!lib) return 0;

    amni_symbol_t* sym = &ctx->symbols[ctx->symbol_count++];
    strncpy(sym->name, name, AMNI_DYNLINK_NAME_LEN - 1);
    sym->name[AMNI_DYNLINK_NAME_LEN - 1] = '\0';
    sym->lib_id = lib_id;
    sym->offset = offset;
    sym->exported = exported;
    return 1;
}

uint32_t amni_dynlink_resolve(amni_dynlink_ctx_t* ctx, const char* name) {
    if (!ctx || !name) return 0;
    for (uint32_t i = 0; i < ctx->symbol_count; i++) {
        if (ctx->symbols[i].exported &&
            strncmp(ctx->symbols[i].name, name, AMNI_DYNLINK_NAME_LEN) == 0) {
            /* Return absolute address: lib base + offset */
            amni_shared_lib_t* lib = lib_get(ctx, ctx->symbols[i].lib_id);
            if (!lib) continue;
            return lib->vram_base + ctx->symbols[i].offset;
        }
    }
    return 0;
}

uint32_t amni_dynlink_symbol_count(const amni_dynlink_ctx_t* ctx, uint32_t lib_id) {
    if (!ctx) return 0;
    uint32_t count = 0;
    for (uint32_t i = 0; i < ctx->symbol_count; i++) {
        if (ctx->symbols[i].lib_id == lib_id) count++;
    }
    return count;
}
