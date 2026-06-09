#ifndef AMNI_CORE_PLYMOUTH_H
#define AMNI_CORE_PLYMOUTH_H
#include <stdint.h>
#define AMNI_PLYMOUTH_MSG_MAX 96u
#define AMNI_PLYMOUTH_THEME_MAX 32u
#define AMNI_PLYMOUTH_STATE_OFF      0u
#define AMNI_PLYMOUTH_STATE_BOOTING  1u
#define AMNI_PLYMOUTH_STATE_SHUTDOWN 2u
#define AMNI_PLYMOUTH_STATE_DONE     3u
typedef struct{
    uint32_t state;
    uint32_t progress;
    char theme[AMNI_PLYMOUTH_THEME_MAX];
    char message[AMNI_PLYMOUTH_MSG_MAX];
    uint64_t progress_updates;
    uint64_t message_updates;
    uint64_t rejected_progress_oob;
    uint64_t rejected_empty_message;
    uint64_t rejected_bad_state;
    uint64_t quits;
}amni_plymouth_ctx_t;
void amni_plymouth_init(amni_plymouth_ctx_t* ctx);
int amni_plymouth_start(amni_plymouth_ctx_t* ctx, const char* theme, uint32_t state);
int amni_plymouth_set_progress(amni_plymouth_ctx_t* ctx, uint32_t pct);
int amni_plymouth_set_message(amni_plymouth_ctx_t* ctx, const char* msg);
int amni_plymouth_quit(amni_plymouth_ctx_t* ctx);
uint32_t amni_plymouth_state(const amni_plymouth_ctx_t* ctx);
uint32_t amni_plymouth_progress(const amni_plymouth_ctx_t* ctx);
#endif
