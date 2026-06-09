#ifndef AMNI_CORE_DBUS_BUS_H
#define AMNI_CORE_DBUS_BUS_H
#include <stdint.h>
#define AMNI_DBUS_OBJ_MAX 16u
#define AMNI_DBUS_MSG_MAX 32u
#define AMNI_DBUS_NAME_MAX 48u
#define AMNI_DBUS_PATH_MAX 64u
#define AMNI_DBUS_IFACE_MAX 48u
#define AMNI_DBUS_MEMBER_MAX 32u
#define AMNI_DBUS_BODY_MAX 64u
#define AMNI_DBUS_MSG_CALL   1u
#define AMNI_DBUS_MSG_RETURN 2u
#define AMNI_DBUS_MSG_ERROR  3u
#define AMNI_DBUS_MSG_SIGNAL 4u
typedef struct{
    uint32_t in_use;
    char unique_name[AMNI_DBUS_NAME_MAX];
    char well_known[AMNI_DBUS_NAME_MAX];
    char path[AMNI_DBUS_PATH_MAX];
}amni_dbus_obj_t;
typedef struct{
    uint32_t in_use;
    uint32_t type;
    uint32_t serial;
    uint32_t reply_serial;
    char dest[AMNI_DBUS_NAME_MAX];
    char iface[AMNI_DBUS_IFACE_MAX];
    char member[AMNI_DBUS_MEMBER_MAX];
    char body[AMNI_DBUS_BODY_MAX];
}amni_dbus_msg_t;
typedef struct{
    amni_dbus_obj_t objs[AMNI_DBUS_OBJ_MAX];
    amni_dbus_msg_t msgs[AMNI_DBUS_MSG_MAX];
    uint32_t next_serial;
    uint32_t next_unique;
    uint64_t registers;
    uint64_t sends;
    uint64_t replies;
    uint64_t signals;
    uint64_t rejected_dup_wellknown;
    uint64_t rejected_full_obj;
    uint64_t rejected_full_msg;
    uint64_t rejected_unknown_dest;
    uint64_t rejected_bad_reply;
}amni_dbus_ctx_t;
void amni_dbus_init(amni_dbus_ctx_t* ctx);
int amni_dbus_register(amni_dbus_ctx_t* ctx, const char* well_known, const char* path);
const amni_dbus_obj_t* amni_dbus_find_wellknown(const amni_dbus_ctx_t* ctx, const char* well_known);
uint32_t amni_dbus_call(amni_dbus_ctx_t* ctx, const char* dest, const char* iface, const char* member, const char* body);
int amni_dbus_reply(amni_dbus_ctx_t* ctx, uint32_t call_serial, const char* dest, const char* body);
int amni_dbus_signal(amni_dbus_ctx_t* ctx, const char* iface, const char* member, const char* body);
uint32_t amni_dbus_obj_count(const amni_dbus_ctx_t* ctx);
uint32_t amni_dbus_msg_count(const amni_dbus_ctx_t* ctx);
#endif
