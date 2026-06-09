#ifndef AMNI_CORE_OPCUA_H
#define AMNI_CORE_OPCUA_H
#include <stdint.h>
#define AMNI_OPCUA_MAX_SESSIONS 16u
#define AMNI_OPCUA_MAX_SUBS 32u
#define AMNI_OPCUA_MAX_ITEMS 32u
typedef struct { uint32_t items[AMNI_OPCUA_MAX_ITEMS]; uint32_t n_items; uint32_t active; } amni_opcua_sub_t;
typedef struct { char client[64]; uint32_t active; amni_opcua_sub_t subs[AMNI_OPCUA_MAX_SUBS]; uint32_t n_subs; } amni_opcua_session_t;
typedef struct { amni_opcua_session_t sessions[AMNI_OPCUA_MAX_SESSIONS]; uint32_t n_sessions; uint32_t publishes; uint32_t rejected_no_session; } amni_opcua_t;
void amni_opcua_init(amni_opcua_t*);
uint32_t amni_opcua_open(amni_opcua_t*, const char*);
uint32_t amni_opcua_close(amni_opcua_t*, uint32_t);
uint32_t amni_opcua_create_sub(amni_opcua_t*, uint32_t);
uint32_t amni_opcua_add_item(amni_opcua_t*, uint32_t, uint32_t, uint32_t);
uint32_t amni_opcua_publish(amni_opcua_t*, uint32_t, uint32_t);
#endif
