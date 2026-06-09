#ifndef AMNI_CORE_SSH_H
#define AMNI_CORE_SSH_H
#include <stdint.h>
#define AMNI_SSH_SESSIONS_MAX 16u
#define AMNI_SSH_USER_MAX 32u
#define AMNI_SSH_KEY_MAX 512u
#define AMNI_SSH_AUTH_ATTEMPTS_MAX 3u
#define AMNI_SSH_KEY_RSA 0u
#define AMNI_SSH_KEY_ED25519 1u
#define AMNI_SSH_KEY_ECDSA 2u
#define AMNI_SSH_STATE_KEX 0u
#define AMNI_SSH_STATE_AUTH 1u
#define AMNI_SSH_STATE_OPEN 2u
#define AMNI_SSH_STATE_CLOSED 3u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t state;
    char user[AMNI_SSH_USER_MAX];
    uint32_t client_ip;
    uint32_t attempts;
    uint64_t bytes_in;
    uint64_t bytes_out;
    uint64_t opened_at_ms;
}amni_ssh_session_t;
typedef struct{
    amni_ssh_session_t sessions[AMNI_SSH_SESSIONS_MAX];
    uint32_t next_id;
    uint64_t now_ms;
    uint32_t host_key_type;
    uint64_t kex_completed;
    uint64_t auth_success;
    uint64_t auth_failures;
    uint64_t rejected_key_type;
    uint64_t rejected_too_many;
    uint64_t rejected_bad_state;
}amni_ssh_ctx_t;
void amni_ssh_init(amni_ssh_ctx_t* ctx, uint32_t host_key_type);
uint32_t amni_ssh_session_open(amni_ssh_ctx_t* ctx, uint32_t client_ip);
int amni_ssh_kex_complete(amni_ssh_ctx_t* ctx, uint32_t id);
int amni_ssh_auth_pubkey(amni_ssh_ctx_t* ctx, uint32_t id, const char* user, uint32_t key_type, const uint8_t* key, uint32_t key_len);
int amni_ssh_session_close(amni_ssh_ctx_t* ctx, uint32_t id);
amni_ssh_session_t* amni_ssh_session_find(amni_ssh_ctx_t* ctx, uint32_t id);
uint32_t amni_ssh_session_count(const amni_ssh_ctx_t* ctx);
#endif
