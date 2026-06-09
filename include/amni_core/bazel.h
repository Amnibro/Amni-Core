#ifndef AMNI_CORE_BAZEL_H
#define AMNI_CORE_BAZEL_H
#include <stdint.h>
#define AMNI_BAZEL_WS_MAX 8
#define AMNI_BAZEL_RULE_MAX 32
#define AMNI_BAZEL_ART_MAX 16
#define AMNI_BAZEL_NAME_MAX 48
typedef struct{
    uint32_t in_use;
    char name[AMNI_BAZEL_NAME_MAX];
}amni_bazel_ws_t;
typedef struct{
    uint32_t in_use;
    uint32_t ws_idx;
    char label[AMNI_BAZEL_NAME_MAX];
}amni_bazel_rule_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t rule_idx;
}amni_bazel_art_t;
typedef struct{
    amni_bazel_ws_t workspaces[AMNI_BAZEL_WS_MAX];
    amni_bazel_rule_t rules[AMNI_BAZEL_RULE_MAX];
    amni_bazel_art_t artifacts[AMNI_BAZEL_ART_MAX];
    uint32_t next_id;
    uint64_t ws_adds;
    uint64_t rule_adds;
    uint64_t builds;
    uint64_t tests;
    uint64_t cleans;
    uint64_t rejected_dup_ws;
    uint64_t rejected_no_ws;
    uint64_t rejected_dup_rule;
    uint64_t rejected_no_rule;
    uint64_t rejected_full;
}amni_bazel_ctx_t;
void amni_bazel_init(amni_bazel_ctx_t* ctx);
int amni_bazel_add_ws(amni_bazel_ctx_t* ctx, const char* name);
int amni_bazel_add_rule(amni_bazel_ctx_t* ctx, const char* ws, const char* label);
uint32_t amni_bazel_build(amni_bazel_ctx_t* ctx, const char* ws, const char* label);
int amni_bazel_test(amni_bazel_ctx_t* ctx, const char* ws, const char* label);
int amni_bazel_clean(amni_bazel_ctx_t* ctx);
#endif
