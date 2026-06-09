#ifndef AMNI_CORE_WM_RULES_H
#define AMNI_CORE_WM_RULES_H
#include <stdint.h>
#define AMNI_WMR_MAX 16u
#define AMNI_WMR_CLASS_MAX 48u
#define AMNI_WMR_TITLE_MAX 64u
#define AMNI_WMR_PLACE_NORMAL     0u
#define AMNI_WMR_PLACE_MAXIMIZED  1u
#define AMNI_WMR_PLACE_FULLSCREEN 2u
#define AMNI_WMR_PLACE_FLOATING   3u
typedef struct{
    uint32_t in_use;
    uint32_t seq;
    uint32_t placement;
    uint32_t workspace;
    char class_pattern[AMNI_WMR_CLASS_MAX];
    char title_pattern[AMNI_WMR_TITLE_MAX];
}amni_wmr_rule_t;
typedef struct{
    amni_wmr_rule_t rules[AMNI_WMR_MAX];
    uint32_t next_seq;
    uint64_t adds;
    uint64_t removes;
    uint64_t matches;
    uint64_t misses;
    uint64_t rejected_empty_class;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_wmr_ctx_t;
void amni_wmr_init(amni_wmr_ctx_t* ctx);
int amni_wmr_add(amni_wmr_ctx_t* ctx, const char* class_pattern, const char* title_pattern, uint32_t placement, uint32_t workspace);
int amni_wmr_remove(amni_wmr_ctx_t* ctx, const char* class_pattern, const char* title_pattern);
const amni_wmr_rule_t* amni_wmr_match(amni_wmr_ctx_t* ctx, const char* class_name, const char* title);
uint32_t amni_wmr_count(const amni_wmr_ctx_t* ctx);
#endif
