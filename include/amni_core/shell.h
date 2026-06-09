#ifndef AMNI_CORE_SHELL_H
#define AMNI_CORE_SHELL_H
#include <stdint.h>
#define AMNI_SHELL_LINE_MAX 256u
#define AMNI_SHELL_OUT_MAX 1024u
#define AMNI_SHELL_ARGS_MAX 16u
#define AMNI_SHELL_HISTORY 16u
typedef struct amni_shell_ctx amni_shell_ctx_t;
typedef int(*amni_shell_cmd_fn_t)(amni_shell_ctx_t* sh, int argc, const char* const* argv);
typedef struct{
    const char* name;
    const char* help;
    amni_shell_cmd_fn_t fn;
}amni_shell_cmd_t;
struct amni_shell_ctx{
    const amni_shell_cmd_t* cmds;
    uint32_t cmd_count;
    char out[AMNI_SHELL_OUT_MAX];
    uint32_t out_len;
    char history[AMNI_SHELL_HISTORY][AMNI_SHELL_LINE_MAX];
    uint32_t hist_head;
    uint32_t hist_count;
    uint64_t lines_executed;
    void* app_ctx;
};
void amni_shell_init(amni_shell_ctx_t* sh, const amni_shell_cmd_t* cmds, uint32_t cmd_count, void* app_ctx);
int amni_shell_exec(amni_shell_ctx_t* sh, const char* line);
int amni_shell_print(amni_shell_ctx_t* sh, const char* text);
void amni_shell_clear_out(amni_shell_ctx_t* sh);
const char* amni_shell_history_at(const amni_shell_ctx_t* sh, uint32_t back);
int amni_shell_tokenize(const char* line, char* scratch, uint32_t scratch_cap, const char** argv, uint32_t argv_cap);
#endif
