#ifndef AMNI_CORE_SSHD_SERVER_H
#define AMNI_CORE_SSHD_SERVER_H
#include <stdint.h>
#define AMNI_SSHDS_PORT_MAX 4
#define AMNI_SSHDS_HOSTKEY_MAX 4
#define AMNI_SSHDS_FPRINT_MAX 48
#define AMNI_SSHDS_KEY_RSA      0u
#define AMNI_SSHDS_KEY_ED25519  1u
#define AMNI_SSHDS_KEY_ECDSA    2u
typedef struct{
    uint32_t in_use;
    uint16_t port;
    uint32_t active_connections;
}amni_sshds_listener_t;
typedef struct{
    uint32_t in_use;
    uint32_t keytype;
    char fingerprint[AMNI_SSHDS_FPRINT_MAX];
}amni_sshds_hostkey_t;
typedef struct{
    amni_sshds_listener_t listeners[AMNI_SSHDS_PORT_MAX];
    amni_sshds_hostkey_t hostkeys[AMNI_SSHDS_HOSTKEY_MAX];
    uint64_t listens;
    uint64_t hostkey_adds;
    uint64_t connections;
    uint64_t rejected_bad_keytype;
    uint64_t rejected_dup_port;
    uint64_t rejected_no_hostkey;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_sshds_ctx_t;
void amni_sshds_init(amni_sshds_ctx_t* ctx);
int amni_sshds_add_hostkey(amni_sshds_ctx_t* ctx, uint32_t keytype, const char* fingerprint);
int amni_sshds_listen(amni_sshds_ctx_t* ctx, uint16_t port);
int amni_sshds_connect(amni_sshds_ctx_t* ctx, uint16_t port);
int amni_sshds_disconnect(amni_sshds_ctx_t* ctx, uint16_t port);
uint32_t amni_sshds_hostkey_count(const amni_sshds_ctx_t* ctx);
#endif
