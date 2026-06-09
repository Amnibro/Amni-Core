#include <stdint.h>

/* Mock up the minimal subset of our NT context to verify passing */
typedef struct {
    uint32_t image_base;
    uint32_t process_id;
    uint32_t session_id;
    uint32_t last_error;
    uint8_t  being_debugged;
} amni_nt_peb_t;

typedef struct {
    uint8_t padding[2048]; // handles
    uint32_t handle_count;
    amni_nt_peb_t peb;
} amni_nt_ctx_t;

/* Windows x64 calling convention:
   RCX = arg1 (ctx)
*/
int entry_point(amni_nt_ctx_t* ctx) {
    if (!ctx) return 404;
    
    // Set last error just to prove we mutated the context
    ctx->peb.last_error = 1337;
    
    // Return a magic number to show up in "Process exited with code: XXX"
    return 42;
}