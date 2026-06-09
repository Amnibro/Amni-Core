#ifndef AMNI_CORE_APPLICATION_LAUNCHER_H
#define AMNI_CORE_APPLICATION_LAUNCHER_H
#include <stdint.h>
#define AMNI_APPLAUNCH_MAX 32u
#define AMNI_APPLAUNCH_NAME_MAX 32u
#define AMNI_APPLAUNCH_EXEC_MAX 96u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_APPLAUNCH_NAME_MAX];
    char exec[AMNI_APPLAUNCH_EXEC_MAX];
    uint32_t hidden;
    uint32_t terminal;
    uint64_t launches;
}amni_applaunch_app_t;
typedef struct{
    amni_applaunch_app_t apps[AMNI_APPLAUNCH_MAX];
    uint32_t next_id;
    uint64_t total_launches;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_hidden;
}amni_applaunch_ctx_t;
void amni_applaunch_init(amni_applaunch_ctx_t* ctx);
uint32_t amni_applaunch_register(amni_applaunch_ctx_t* ctx, const char* name, const char* exec, int terminal);
amni_applaunch_app_t* amni_applaunch_find(amni_applaunch_ctx_t* ctx, uint32_t id);
amni_applaunch_app_t* amni_applaunch_find_name(amni_applaunch_ctx_t* ctx, const char* name);
int amni_applaunch_set_hidden(amni_applaunch_ctx_t* ctx, uint32_t id, int hidden);
int amni_applaunch_launch(amni_applaunch_ctx_t* ctx, uint32_t id);
uint32_t amni_applaunch_count_visible(const amni_applaunch_ctx_t* ctx);
#endif
