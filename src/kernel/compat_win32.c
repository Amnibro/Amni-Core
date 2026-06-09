#include <string.h>
#include "amni_core/compat_win32.h"

/* NT syscall numbers (simplified subset) */
#define NT_SYS_CREATE_FILE      0x0055u
#define NT_SYS_READ_FILE        0x0006u
#define NT_SYS_WRITE_FILE       0x0008u
#define NT_SYS_CLOSE            0x000Fu
#define NT_SYS_ALLOC_VM         0x0018u
#define NT_SYS_FREE_VM          0x001Eu
#define NT_SYS_QUERY_INFO       0x0019u

/* Win32 error codes */
#define ERROR_SUCCESS            0u
#define ERROR_INVALID_HANDLE     6u
#define ERROR_NOT_ENOUGH_MEMORY  8u
#define ERROR_INVALID_PARAMETER  87u
#define ERROR_NO_MORE_ITEMS      259u

void amni_nt_init(amni_nt_ctx_t* ctx, uint32_t pid, uint64_t image_base) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->peb.process_id = pid;
    ctx->peb.image_base = image_base;
    ctx->peb.last_error = ERROR_SUCCESS;
}

uint32_t amni_nt_handle_alloc(amni_nt_ctx_t* ctx, amni_nt_handle_type_t type,
                              uint32_t internal_id, uint32_t access) {
    if (!ctx) return AMNI_NT_INVALID_HANDLE;
    for (uint32_t i = 0; i < AMNI_NT_MAX_HANDLES; i++) {
        if (!ctx->handles[i].in_use) {
            ctx->handles[i].type = type;
            ctx->handles[i].internal_id = internal_id;
            ctx->handles[i].access_mask = access;
            ctx->handles[i].in_use = 1;
            ctx->handle_count++;
            return i;
        }
    }
    ctx->peb.last_error = ERROR_NOT_ENOUGH_MEMORY;
    return AMNI_NT_INVALID_HANDLE;
}

int amni_nt_handle_close(amni_nt_ctx_t* ctx, uint32_t handle) {
    if (!ctx || handle >= AMNI_NT_MAX_HANDLES || !ctx->handles[handle].in_use) {
        if (ctx) ctx->peb.last_error = ERROR_INVALID_HANDLE;
        return 0;
    }
    ctx->handles[handle].in_use = 0;
    ctx->handles[handle].type = AMNI_HANDLE_FREE;
    ctx->handle_count--;
    ctx->peb.last_error = ERROR_SUCCESS;
    return 1;
}

amni_nt_handle_entry_t* amni_nt_handle_get(amni_nt_ctx_t* ctx, uint32_t handle) {
    if (!ctx || handle >= AMNI_NT_MAX_HANDLES || !ctx->handles[handle].in_use)
        return 0;
    return &ctx->handles[handle];
}

uint32_t amni_nt_CreateFileW(amni_nt_ctx_t* ctx, const char* path, uint32_t access,
                             uint32_t share, uint32_t creation) {
    (void)share; (void)creation;
    if (!ctx || !path) {
        if (ctx) ctx->peb.last_error = ERROR_INVALID_PARAMETER;
        return AMNI_NT_INVALID_HANDLE;
    }
    /* In real implementation, this would call gpufs to open a file.
       For now, allocate a handle with a synthetic internal_id based on path hash */
    uint32_t hash = 0;
    for (const char* p = path; *p; p++) hash = hash * 31 + (uint32_t)*p;
    uint32_t h = amni_nt_handle_alloc(ctx, AMNI_HANDLE_FILE, hash & 0xFFFFu, access);
    if (h != AMNI_NT_INVALID_HANDLE) ctx->peb.last_error = ERROR_SUCCESS;
    return h;
}

int amni_nt_ReadFile(amni_nt_ctx_t* ctx, uint32_t handle, uint8_t* buf,
                     uint32_t len, uint32_t* bytes_read) {
    if (!ctx || !buf) return 0;
    amni_nt_handle_entry_t* h = amni_nt_handle_get(ctx, handle);
    if (!h || h->type != AMNI_HANDLE_FILE) {
        ctx->peb.last_error = ERROR_INVALID_HANDLE;
        return 0;
    }
    /* Stub: zero-fill buffer (real impl would read from gpufs) */
    memset(buf, 0, len);
    if (bytes_read) *bytes_read = len;
    ctx->peb.last_error = ERROR_SUCCESS;
    return 1;
}

int amni_nt_WriteFile(amni_nt_ctx_t* ctx, uint32_t handle, const uint8_t* buf,
                      uint32_t len, uint32_t* bytes_written) {
    if (!ctx || !buf) return 0;
    amni_nt_handle_entry_t* h = amni_nt_handle_get(ctx, handle);
    if (!h || h->type != AMNI_HANDLE_FILE) {
        ctx->peb.last_error = ERROR_INVALID_HANDLE;
        return 0;
    }
    /* Stub: accept all bytes (real impl would write to gpufs) */
    if (bytes_written) *bytes_written = len;
    ctx->peb.last_error = ERROR_SUCCESS;
    return 1;
}

int amni_nt_CloseHandle(amni_nt_ctx_t* ctx, uint32_t handle) {
    return amni_nt_handle_close(ctx, handle);
}

uint32_t amni_nt_GetLastError(const amni_nt_ctx_t* ctx) {
    return ctx ? ctx->peb.last_error : ERROR_INVALID_PARAMETER;
}

void amni_nt_SetLastError(amni_nt_ctx_t* ctx, uint32_t err) {
    if (ctx) ctx->peb.last_error = err;
}

uint64_t amni_nt_VirtualAlloc(amni_nt_ctx_t* ctx, uint64_t addr,
                              uint32_t size, uint32_t alloc_type, uint32_t protect) {
    (void)addr; (void)alloc_type; (void)protect;
    if (!ctx || !size) {
        if (ctx) ctx->peb.last_error = ERROR_INVALID_PARAMETER;
        return 0;
    }
    /* Stub: return a synthetic address (real impl → amni_vmem_map) */
    ctx->peb.last_error = ERROR_SUCCESS;
    return 0x10000000ull + (uint64_t)size;
}

int amni_nt_VirtualFree(amni_nt_ctx_t* ctx, uint64_t addr, uint32_t size,
                        uint32_t free_type) {
    (void)addr; (void)size; (void)free_type;
    if (!ctx) return 0;
    ctx->peb.last_error = ERROR_SUCCESS;
    return 1;
}

int amni_nt_RegSetValue(amni_nt_ctx_t* ctx, const char* path, const char* name,
                        uint32_t type, const uint8_t* data, uint32_t len) {
    if (!ctx || !path || !name || !data) return 0;
    if (len > AMNI_NT_REG_VAL_LEN) len = AMNI_NT_REG_VAL_LEN;

    /* Check if key already exists */
    for (uint32_t i = 0; i < ctx->reg_count; i++) {
        amni_nt_reg_key_t* k = &ctx->registry[i];
        if (k->active &&
            strncmp(k->path, path, AMNI_NT_REG_KEY_LEN) == 0 &&
            strncmp(k->value_name, name, AMNI_NT_REG_KEY_LEN) == 0) {
            memcpy(k->data, data, len);
            k->data_len = len;
            k->data_type = type;
            return 1;
        }
    }

    if (ctx->reg_count >= AMNI_NT_MAX_REG_KEYS) return 0;

    amni_nt_reg_key_t* k = &ctx->registry[ctx->reg_count++];
    strncpy(k->path, path, AMNI_NT_REG_KEY_LEN - 1);
    k->path[AMNI_NT_REG_KEY_LEN - 1] = '\0';
    strncpy(k->value_name, name, AMNI_NT_REG_KEY_LEN - 1);
    k->value_name[AMNI_NT_REG_KEY_LEN - 1] = '\0';
    memcpy(k->data, data, len);
    k->data_len = len;
    k->data_type = type;
    k->active = 1;
    return 1;
}

int amni_nt_RegGetValue(amni_nt_ctx_t* ctx, const char* path, const char* name,
                        uint8_t* data, uint32_t* len) {
    if (!ctx || !path || !name || !data || !len) return 0;
    for (uint32_t i = 0; i < ctx->reg_count; i++) {
        amni_nt_reg_key_t* k = &ctx->registry[i];
        if (k->active &&
            strncmp(k->path, path, AMNI_NT_REG_KEY_LEN) == 0 &&
            strncmp(k->value_name, name, AMNI_NT_REG_KEY_LEN) == 0) {
            uint32_t copy_len = k->data_len;
            if (copy_len > *len) copy_len = *len;
            memcpy(data, k->data, copy_len);
            *len = copy_len;
            return 1;
        }
    }
    ctx->peb.last_error = ERROR_NO_MORE_ITEMS;
    return 0;
}

uint64_t amni_nt_syscall_dispatch(amni_nt_ctx_t* ctx, uint32_t syscall_num,
                                  uint64_t a1, uint64_t a2, uint64_t a3,
                                  uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a5; (void)a6;
    if (!ctx) return (uint64_t)-1;
    switch (syscall_num) {
        case NT_SYS_CREATE_FILE:
            return amni_nt_CreateFileW(ctx, (const char*)(uintptr_t)a1,
                                       (uint32_t)a2, (uint32_t)a3, (uint32_t)a4);
        case NT_SYS_CLOSE:
            return amni_nt_CloseHandle(ctx, (uint32_t)a1) ? 0 : (uint64_t)-1;
        case NT_SYS_ALLOC_VM:
            return amni_nt_VirtualAlloc(ctx, a1, (uint32_t)a2, (uint32_t)a3, (uint32_t)a4);
        case NT_SYS_FREE_VM:
            return amni_nt_VirtualFree(ctx, a1, (uint32_t)a2, (uint32_t)a3) ? 0 : (uint64_t)-1;
        default:
            ctx->peb.last_error = ERROR_INVALID_PARAMETER;
            return (uint64_t)-1;
    }
}
