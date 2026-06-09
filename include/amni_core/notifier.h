#ifndef AMNI_CORE_NOTIFIER_H
#define AMNI_CORE_NOTIFIER_H
#include <stdint.h>
#define AMNI_NOTIFIER_MAX_TOPICS 32u
#define AMNI_NOTIFIER_MAX_SUBS_PER_TOPIC 16u
#define AMNI_NOTIFIER_NAME_MAX 32u
#define AMNI_NOTIFIER_STOP 1u
#define AMNI_NOTIFIER_CONTINUE 0u
typedef int(*amni_notifier_fn)(uint32_t topic_id, const void* data, uint32_t len, void* priv);
typedef struct{
    uint32_t in_use;
    uint32_t priority;
    amni_notifier_fn fn;
    void* priv;
    uint64_t invocations;
    uint64_t stops;
}amni_notifier_sub_t;
typedef struct{
    uint32_t id;
    uint32_t in_use;
    char name[AMNI_NOTIFIER_NAME_MAX];
    amni_notifier_sub_t subs[AMNI_NOTIFIER_MAX_SUBS_PER_TOPIC];
    uint32_t sub_count;
    uint64_t publishes;
    uint64_t deliveries;
    uint64_t stopped;
}amni_notifier_topic_t;
typedef struct{
    amni_notifier_topic_t topics[AMNI_NOTIFIER_MAX_TOPICS];
    uint32_t topic_count;
    uint32_t next_id;
    uint64_t total_publishes;
    uint64_t total_deliveries;
}amni_notifier_bus_t;
void amni_notifier_init(amni_notifier_bus_t* b);
uint32_t amni_notifier_topic_create(amni_notifier_bus_t* b, const char* name);
uint32_t amni_notifier_topic_find(amni_notifier_bus_t* b, const char* name);
int amni_notifier_subscribe(amni_notifier_bus_t* b, uint32_t topic_id, amni_notifier_fn fn, void* priv, uint32_t priority);
int amni_notifier_unsubscribe(amni_notifier_bus_t* b, uint32_t topic_id, amni_notifier_fn fn, void* priv);
uint32_t amni_notifier_publish(amni_notifier_bus_t* b, uint32_t topic_id, const void* data, uint32_t len);
uint32_t amni_notifier_publish_named(amni_notifier_bus_t* b, const char* name, const void* data, uint32_t len);
#endif
