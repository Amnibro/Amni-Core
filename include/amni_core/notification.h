#ifndef AMNI_CORE_NOTIFICATION_H
#define AMNI_CORE_NOTIFICATION_H
#include <stdint.h>
#define AMNI_NOTIF_MAX 64u
#define AMNI_NOTIF_TITLE_MAX 48u
#define AMNI_NOTIF_BODY_MAX 160u
#define AMNI_NOTIF_SOURCE_MAX 24u
#define AMNI_NOTIF_SOURCES_MAX 32u
#define AMNI_NOTIF_RATE_LIMIT 10u
#define AMNI_NOTIF_PRIO_LOW      0u
#define AMNI_NOTIF_PRIO_NORMAL   1u
#define AMNI_NOTIF_PRIO_HIGH     2u
#define AMNI_NOTIF_PRIO_CRITICAL 3u
#define AMNI_NOTIF_STATE_PENDING    0u
#define AMNI_NOTIF_STATE_SHOWN      1u
#define AMNI_NOTIF_STATE_DISMISSED  2u
#define AMNI_NOTIF_STATE_EXPIRED    3u
typedef struct{
    uint32_t id;
    uint32_t in_use;
    uint32_t priority;
    uint32_t state;
    uint64_t created_ms;
    uint64_t expires_ms;
    char title[AMNI_NOTIF_TITLE_MAX];
    char body[AMNI_NOTIF_BODY_MAX];
    char source[AMNI_NOTIF_SOURCE_MAX];
}amni_notif_t;
typedef struct{
    char name[AMNI_NOTIF_SOURCE_MAX];
    uint32_t in_use;
    uint64_t window_start_ms;
    uint32_t posts_in_window;
    uint64_t total_posts;
    uint64_t dropped_rate;
}amni_notif_source_t;
typedef struct{
    amni_notif_t items[AMNI_NOTIF_MAX];
    amni_notif_source_t sources[AMNI_NOTIF_SOURCES_MAX];
    uint32_t head;
    uint32_t count;
    uint32_t next_id;
    uint64_t now_ms;
    uint64_t total_posted;
    uint64_t total_shown;
    uint64_t total_dismissed;
    uint64_t total_expired;
    uint64_t dropped_empty;
    uint64_t dropped_overflow;
    uint64_t dropped_rate;
}amni_notif_ctx_t;
void amni_notif_init(amni_notif_ctx_t* ctx);
uint32_t amni_notif_post(amni_notif_ctx_t* ctx, const char* source, const char* title, const char* body, uint32_t priority, uint64_t ttl_ms);
int amni_notif_mark_shown(amni_notif_ctx_t* ctx, uint32_t id);
int amni_notif_dismiss(amni_notif_ctx_t* ctx, uint32_t id);
amni_notif_t* amni_notif_find(amni_notif_ctx_t* ctx, uint32_t id);
uint32_t amni_notif_next_pending(amni_notif_ctx_t* ctx);
void amni_notif_advance(amni_notif_ctx_t* ctx, uint64_t delta_ms);
uint32_t amni_notif_active_count(const amni_notif_ctx_t* ctx);
#endif
