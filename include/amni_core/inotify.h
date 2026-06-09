#ifndef AMNI_CORE_INOTIFY_H
#define AMNI_CORE_INOTIFY_H
#include <stdint.h>
#define AMNI_INOTIFY_WATCHES_MAX 64u
#define AMNI_INOTIFY_EVENTS_MAX 128u
#define AMNI_INOTIFY_PATH_MAX 256u
#define AMNI_INOTIFY_EVT_CREATE 0x01u
#define AMNI_INOTIFY_EVT_MODIFY 0x02u
#define AMNI_INOTIFY_EVT_DELETE 0x04u
#define AMNI_INOTIFY_EVT_RENAME 0x08u
#define AMNI_INOTIFY_EVT_ATTRIB 0x10u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char path[AMNI_INOTIFY_PATH_MAX];
    uint32_t mask;
    uint64_t matches;
}amni_inotify_watch_t;
typedef struct{
    uint32_t in_use;
    uint32_t watch_id;
    uint32_t event_type;
    uint64_t timestamp_ms;
    char path[AMNI_INOTIFY_PATH_MAX];
}amni_inotify_event_t;
typedef struct{
    amni_inotify_watch_t watches[AMNI_INOTIFY_WATCHES_MAX];
    amni_inotify_event_t events[AMNI_INOTIFY_EVENTS_MAX];
    uint32_t next_id;
    uint32_t head;
    uint32_t count;
    uint64_t now_ms;
    uint64_t total_events;
    uint64_t dropped_events;
    uint64_t rejected_path;
}amni_inotify_ctx_t;
void amni_inotify_init(amni_inotify_ctx_t* ctx);
uint32_t amni_inotify_add_watch(amni_inotify_ctx_t* ctx, const char* path, uint32_t mask);
int amni_inotify_rm_watch(amni_inotify_ctx_t* ctx, uint32_t id);
int amni_inotify_emit(amni_inotify_ctx_t* ctx, const char* path, uint32_t event_type);
uint32_t amni_inotify_pending(const amni_inotify_ctx_t* ctx);
const amni_inotify_event_t* amni_inotify_get(const amni_inotify_ctx_t* ctx, uint32_t index);
void amni_inotify_advance(amni_inotify_ctx_t* ctx, uint64_t delta_ms);
#endif
