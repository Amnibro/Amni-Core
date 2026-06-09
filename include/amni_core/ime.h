#ifndef AMNI_CORE_IME_H
#define AMNI_CORE_IME_H
#include <stdint.h>
#define AMNI_IME_COMPOSE_MAX 64u
#define AMNI_IME_CANDIDATES_MAX 16u
#define AMNI_IME_CAND_MAX 32u
#define AMNI_IME_COMMIT_MAX 256u
typedef struct{
    char composition[AMNI_IME_COMPOSE_MAX];
    uint32_t compose_len;
    char candidates[AMNI_IME_CANDIDATES_MAX][AMNI_IME_CAND_MAX];
    uint32_t cand_count;
    uint32_t cand_index;
    char commit_buf[AMNI_IME_COMMIT_MAX];
    uint32_t commit_len;
    uint32_t enabled;
    uint64_t commits;
    uint64_t cancels;
    uint64_t rejected_bad_index;
    uint64_t rejected_overflow;
}amni_ime_ctx_t;
void amni_ime_init(amni_ime_ctx_t* ctx);
void amni_ime_enable(amni_ime_ctx_t* ctx, int on);
int amni_ime_input(amni_ime_ctx_t* ctx, char ch);
int amni_ime_set_candidates(amni_ime_ctx_t* ctx, const char* const* cands, uint32_t n);
int amni_ime_select(amni_ime_ctx_t* ctx, uint32_t idx);
int amni_ime_commit(amni_ime_ctx_t* ctx);
int amni_ime_cancel(amni_ime_ctx_t* ctx);
const char* amni_ime_drain_commit(amni_ime_ctx_t* ctx);
#endif
