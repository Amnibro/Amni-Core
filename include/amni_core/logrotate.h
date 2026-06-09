#ifndef AMNI_CORE_LOGROTATE_H
#define AMNI_CORE_LOGROTATE_H
#include <stdint.h>
#define AMNI_LOGROTATE_MAX 8u
#define AMNI_LOGROTATE_PATH_MAX 96u
typedef struct{
    uint32_t in_use;
    uint32_t max_keep;
    uint32_t min_size;
    uint32_t generations;
    char path[AMNI_LOGROTATE_PATH_MAX];
}amni_logrotate_rule_t;
typedef struct{
    amni_logrotate_rule_t rules[AMNI_LOGROTATE_MAX];
    uint64_t rotations;
    uint64_t drops;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_below_min;
    uint64_t rejected_bad_max_keep;
}amni_logrotate_ctx_t;
void amni_logrotate_init(amni_logrotate_ctx_t* ctx);
int amni_logrotate_add(amni_logrotate_ctx_t* ctx, const char* path, uint32_t max_keep, uint32_t min_size);
int amni_logrotate_remove(amni_logrotate_ctx_t* ctx, const char* path);
int amni_logrotate_rotate(amni_logrotate_ctx_t* ctx, const char* path, uint32_t cur_size);
uint32_t amni_logrotate_generations(const amni_logrotate_ctx_t* ctx, const char* path);
uint32_t amni_logrotate_count(const amni_logrotate_ctx_t* ctx);
#endif
