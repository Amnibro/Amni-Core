#ifndef AMNI_CORE_TLS_H
#define AMNI_CORE_TLS_H
#include <stdint.h>
#include "amni_core/crypto.h"
#define AMNI_TLS_VERSION_1_3 0x0304u
#define AMNI_TLS_LEGACY_VERSION 0x0303u
#define AMNI_TLS_CT_HANDSHAKE 22u
#define AMNI_TLS_CT_APPDATA 23u
#define AMNI_TLS_CT_ALERT 21u
#define AMNI_TLS_HS_CLIENT_HELLO 1u
#define AMNI_TLS_HS_SERVER_HELLO 2u
#define AMNI_TLS_HS_ENCRYPTED_EXT 8u
#define AMNI_TLS_HS_CERTIFICATE 11u
#define AMNI_TLS_HS_FINISHED 20u
#define AMNI_TLS_CS_AES_128_GCM_SHA256 0x1301u
#define AMNI_TLS_CS_AES_256_GCM_SHA384 0x1302u
#define AMNI_TLS_CS_CHACHA20_POLY1305_SHA256 0x1303u
#define AMNI_TLS_MAX_RECORD 16384u
#define AMNI_TLS_RANDOM_LEN 32u
typedef enum{
    AMNI_TLS_STATE_INIT=0,
    AMNI_TLS_STATE_SENT_HELLO,
    AMNI_TLS_STATE_RECV_HELLO,
    AMNI_TLS_STATE_HANDSHAKE_DONE,
    AMNI_TLS_STATE_APPDATA,
    AMNI_TLS_STATE_CLOSED
}amni_tls_state_t;
typedef struct{
    amni_tls_state_t state;
    uint8_t client_random[AMNI_TLS_RANDOM_LEN];
    uint8_t server_random[AMNI_TLS_RANDOM_LEN];
    uint8_t session_id[32];
    uint32_t session_id_len;
    uint16_t cipher_suite;
    uint64_t seq_out;
    uint64_t seq_in;
    uint8_t hs_key[32];
    uint8_t x25519_priv[32];
    uint8_t x25519_pub[32];
    uint8_t server_pub[32];
    uint8_t have_server_share;
    uint8_t c_hs_traffic[32];
    uint8_t s_hs_traffic[32];
    uint8_t hs_secret[32];
    uint8_t master_secret[32];
    uint8_t c_ap_traffic[32];
    uint8_t s_ap_traffic[32];
    uint8_t key_out[32];
    uint8_t iv_out[12];
    uint8_t key_in[32];
    uint8_t iv_in[12];
    amni_sha256_ctx_t transcript;
    uint8_t server_cert[4096];
    uint32_t server_cert_len;
    uint8_t server_chain[8192];
    uint32_t chain_off[4];
    uint32_t chain_len[4];
    uint32_t chain_count;
}amni_tls_ctx_t;
void amni_tls_init(amni_tls_ctx_t* ctx);
int amni_tls_set_client_random(amni_tls_ctx_t* ctx, const uint8_t rnd[32]);
int amni_tls_build_client_hello(amni_tls_ctx_t* ctx, const char* sni, uint8_t* out, uint32_t out_cap, uint32_t* out_len);
int amni_tls_parse_server_hello(amni_tls_ctx_t* ctx, const uint8_t* in, uint32_t in_len);
int amni_tls_wrap(amni_tls_ctx_t* ctx, uint8_t content_type, const uint8_t* plain, uint32_t plen, uint8_t* out, uint32_t out_cap, uint32_t* out_len);
int amni_tls_unwrap(amni_tls_ctx_t* ctx, const uint8_t* in, uint32_t in_len, uint8_t* out, uint32_t out_cap, uint32_t* out_len, uint8_t* out_ct);
void amni_hkdf_extract(const uint8_t* salt, uint32_t salt_len, const uint8_t* ikm, uint32_t ikm_len, uint8_t prk[32]);
void amni_hkdf_expand(const uint8_t prk[32], const uint8_t* info, uint32_t info_len, uint8_t* out, uint32_t out_len);
void amni_tls_expand_label(const uint8_t secret[32], const char* label, const uint8_t* ctx, uint32_t ctx_len, uint8_t* out, uint16_t out_len);
void amni_tls_derive_secret(const uint8_t secret[32], const char* label, const uint8_t* msgs, uint32_t msgs_len, uint8_t out[32]);
void amni_tls_key_schedule(const uint8_t ecdhe[32], const uint8_t* hello_hash, uint8_t early_secret[32], uint8_t handshake_secret[32], uint8_t c_hs_traffic[32], uint8_t s_hs_traffic[32]);
int amni_tls_set_x25519_priv(amni_tls_ctx_t* ctx, const uint8_t priv[32]);
int amni_tls_handshake_secrets(amni_tls_ctx_t* ctx, const uint8_t hello_hash[32]);
void amni_tls_traffic_key_iv(const uint8_t traffic_secret[32], uint8_t key[16], uint8_t iv[12]);
void amni_tls_transcript_init(amni_tls_ctx_t* ctx);
void amni_tls_transcript_update(amni_tls_ctx_t* ctx, const uint8_t* msg, uint32_t len);
void amni_tls_transcript_hash(amni_tls_ctx_t* ctx, uint8_t out[32]);
void amni_tls_finished_key(const uint8_t traffic_secret[32], uint8_t fk[32]);
void amni_tls_finished_verify_data(const uint8_t traffic_secret[32], const uint8_t transcript_hash[32], uint8_t out[32]);
void amni_tls_master_secret(const uint8_t handshake_secret[32], uint8_t master_secret[32]);
void amni_tls_app_traffic_secrets(const uint8_t master_secret[32], const uint8_t transcript_hash[32], uint8_t c_ap[32], uint8_t s_ap[32]);
int amni_tls_application_secrets(amni_tls_ctx_t* ctx, const uint8_t transcript_hash[32]);
void amni_tls_set_traffic_keys(amni_tls_ctx_t* ctx, const uint8_t send_secret[32], const uint8_t recv_secret[32]);
typedef int (*amni_tls_io_send)(void* io, const uint8_t* buf, uint32_t len);
typedef int (*amni_tls_io_recv)(void* io, uint8_t* buf, uint32_t len);
int amni_tls_client_handshake(amni_tls_ctx_t* ctx, const char* sni, void* io, amni_tls_io_send send, amni_tls_io_recv recv);
int amni_tls_selftest(void);
#endif
