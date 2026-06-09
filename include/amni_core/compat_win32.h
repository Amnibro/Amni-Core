#ifndef AMNI_CORE_COMPAT_WIN32_H
#define AMNI_CORE_COMPAT_WIN32_H
#include <stdint.h>

/* Windows NT handle system */
#define AMNI_NT_MAX_HANDLES    256u
#define AMNI_NT_INVALID_HANDLE 0xFFFFFFFFu
#define AMNI_NT_MAX_REG_KEYS   256u
#define AMNI_NT_REG_KEY_LEN    64u
#define AMNI_NT_REG_VAL_LEN    128u

/* Handle types */
typedef enum {
    AMNI_HANDLE_FREE = 0,
    AMNI_HANDLE_FILE,
    AMNI_HANDLE_PROCESS,
    AMNI_HANDLE_THREAD,
    AMNI_HANDLE_EVENT,
    AMNI_HANDLE_MUTEX,
    AMNI_HANDLE_PIPE,
    AMNI_HANDLE_SOCKET,
    AMNI_HANDLE_REGISTRY
} amni_nt_handle_type_t;

/* Win32 HANDLE entry */
typedef struct {
    amni_nt_handle_type_t type;
    uint32_t internal_id;   /* maps to Amni fd/pid/sock/etc */
    uint32_t access_mask;
    uint8_t  in_use;
} amni_nt_handle_entry_t;

/* Simplified PEB (Process Environment Block) */
typedef struct {
    uint64_t image_base;
    uint32_t process_id;
    uint32_t session_id;
    uint32_t last_error;
    uint8_t  being_debugged;
} amni_nt_peb_t;

/* Registry key */
typedef struct {
    char path[AMNI_NT_REG_KEY_LEN];
    char value_name[AMNI_NT_REG_KEY_LEN];
    uint8_t data[AMNI_NT_REG_VAL_LEN];
    uint32_t data_len;
    uint32_t data_type;     /* REG_SZ=1, REG_DWORD=4, REG_BINARY=3 */
    uint8_t active;
} amni_nt_reg_key_t;

/* Win32 compatibility context (per-process) */
typedef struct amni_nt_ctx_t {
    amni_nt_handle_entry_t handles[AMNI_NT_MAX_HANDLES];
    uint32_t handle_count;
    amni_nt_peb_t peb;
    amni_nt_reg_key_t registry[AMNI_NT_MAX_REG_KEYS];
    uint32_t reg_count;
} amni_nt_ctx_t;

/* Initialization */
void amni_nt_init(amni_nt_ctx_t* ctx, uint32_t pid, uint64_t image_base);

/* Handle management */
uint32_t amni_nt_handle_alloc(amni_nt_ctx_t* ctx, amni_nt_handle_type_t type,
                              uint32_t internal_id, uint32_t access);
int amni_nt_handle_close(amni_nt_ctx_t* ctx, uint32_t handle);
amni_nt_handle_entry_t* amni_nt_handle_get(amni_nt_ctx_t* ctx, uint32_t handle);

/* kernel32 surface */
uint32_t amni_nt_CreateFileW(amni_nt_ctx_t* ctx, const char* path, uint32_t access,
                             uint32_t share, uint32_t creation);
int amni_nt_ReadFile(amni_nt_ctx_t* ctx, uint32_t handle, uint8_t* buf,
                     uint32_t len, uint32_t* bytes_read);
int amni_nt_WriteFile(amni_nt_ctx_t* ctx, uint32_t handle, const uint8_t* buf,
                      uint32_t len, uint32_t* bytes_written);
int amni_nt_CloseHandle(amni_nt_ctx_t* ctx, uint32_t handle);
uint32_t amni_nt_GetLastError(const amni_nt_ctx_t* ctx);
void amni_nt_SetLastError(amni_nt_ctx_t* ctx, uint32_t err);

/* VirtualAlloc / VirtualFree */
uint64_t amni_nt_VirtualAlloc(amni_nt_ctx_t* ctx, uint64_t addr,
                              uint32_t size, uint32_t alloc_type, uint32_t protect);
int amni_nt_VirtualFree(amni_nt_ctx_t* ctx, uint64_t addr, uint32_t size,
                        uint32_t free_type);

/* Registry */
int amni_nt_RegSetValue(amni_nt_ctx_t* ctx, const char* path, const char* name,
                        uint32_t type, const uint8_t* data, uint32_t len);
int amni_nt_RegGetValue(amni_nt_ctx_t* ctx, const char* path, const char* name,
                        uint8_t* data, uint32_t* len);

/* NT syscall dispatch */
uint64_t amni_nt_syscall_dispatch(amni_nt_ctx_t* ctx, uint32_t syscall_num,
                                  uint64_t a1, uint64_t a2, uint64_t a3,
                                  uint64_t a4, uint64_t a5, uint64_t a6);

#endif
