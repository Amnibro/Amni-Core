#ifndef AMNI_CORE_ACCOUNTSSERVICE_H
#define AMNI_CORE_ACCOUNTSSERVICE_H
#include <stdint.h>
#define AMNI_AS_MAX 16u
#define AMNI_AS_NAME_MAX 32u
#define AMNI_AS_LANG_MAX 8u
#define AMNI_AS_ICON_MAX 64u
typedef struct{
    uint32_t in_use;
    uint32_t uid;
    uint32_t session_count;
    char username[AMNI_AS_NAME_MAX];
    char language[AMNI_AS_LANG_MAX];
    char icon[AMNI_AS_ICON_MAX];
}amni_as_user_t;
typedef struct{
    amni_as_user_t users[AMNI_AS_MAX];
    uint64_t registers;
    uint64_t session_opens;
    uint64_t session_closes;
    uint64_t rejected_dup_uid;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_lang;
    uint64_t rejected_empty_name;
}amni_as_ctx_t;
void amni_as_init(amni_as_ctx_t* ctx);
int amni_as_register(amni_as_ctx_t* ctx, uint32_t uid, const char* username, const char* language);
int amni_as_set_icon(amni_as_ctx_t* ctx, uint32_t uid, const char* icon);
int amni_as_open_session(amni_as_ctx_t* ctx, uint32_t uid);
int amni_as_close_session(amni_as_ctx_t* ctx, uint32_t uid);
uint32_t amni_as_count(const amni_as_ctx_t* ctx);
#endif
