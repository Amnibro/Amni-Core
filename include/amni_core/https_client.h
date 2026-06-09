#ifndef AMNI_CORE_HTTPS_CLIENT_H
#define AMNI_CORE_HTTPS_CLIENT_H
#include <stdint.h>
#define AMNI_HTTPS_CONN_MAX 32u
#define AMNI_HTTPS_PIN_MAX 16u
#define AMNI_HTTPS_HOST_MAX 64u
#define AMNI_HTTPS_PATH_MAX 128u
#define AMNI_HTTPS_BODY_MAX 262144u
#define AMNI_HTTPS_FP_BYTES 32u
#define AMNI_HTTPS_METHOD_GET 0u
#define AMNI_HTTPS_METHOD_POST 1u
#define AMNI_HTTPS_STATE_IDLE 0u
#define AMNI_HTTPS_STATE_CONNECTING 1u
#define AMNI_HTTPS_STATE_SENT 2u
#define AMNI_HTTPS_STATE_DONE 3u
#define AMNI_HTTPS_STATE_FAILED 4u
#define AMNI_HTTPS_ERR_NONE 0u
#define AMNI_HTTPS_ERR_BAD_METHOD 1u
#define AMNI_HTTPS_ERR_BAD_HOST 2u
#define AMNI_HTTPS_ERR_NO_SLOT 3u
#define AMNI_HTTPS_ERR_CERT_EXPIRED 4u
#define AMNI_HTTPS_ERR_CERT_CN 5u
#define AMNI_HTTPS_ERR_CERT_UNVERIFIED 6u
#define AMNI_HTTPS_ERR_BODY_TOO_BIG 7u
#define AMNI_HTTPS_ERR_PIN_MISMATCH 8u
typedef struct{
    uint8_t fp[AMNI_HTTPS_FP_BYTES];
    char cn[AMNI_HTTPS_HOST_MAX];
    uint64_t not_before_ms;
    uint64_t not_after_ms;
    uint32_t chain_verified;
}amni_https_cert_t;
typedef struct{
    char host[AMNI_HTTPS_HOST_MAX];
    uint8_t fp[AMNI_HTTPS_FP_BYTES];
    uint32_t in_use;
}amni_https_pin_t;
typedef struct{
    uint32_t id;
    uint32_t in_use;
    uint32_t state;
    uint32_t method;
    char host[AMNI_HTTPS_HOST_MAX];
    char path[AMNI_HTTPS_PATH_MAX];
    uint32_t status;
    uint32_t err;
    uint32_t response_len;
    uint64_t opened_ms;
}amni_https_conn_t;
typedef struct{
    amni_https_conn_t conns[AMNI_HTTPS_CONN_MAX];
    amni_https_pin_t pins[AMNI_HTTPS_PIN_MAX];
    uint32_t next_id;
    uint64_t now_ms;
    uint64_t requests_ok;
    uint64_t requests_fail;
    uint64_t rejected_cert;
    uint64_t rejected_pin;
    uint64_t rejected_body;
}amni_https_ctx_t;
void amni_https_init(amni_https_ctx_t* ctx);
int amni_https_pin(amni_https_ctx_t* ctx, const char* host, const uint8_t fp[AMNI_HTTPS_FP_BYTES]);
uint32_t amni_https_request(amni_https_ctx_t* ctx, uint32_t method, const char* host, const char* path, const uint8_t* body, uint32_t body_len, const amni_https_cert_t* cert, uint32_t response_bytes);
amni_https_conn_t* amni_https_find(amni_https_ctx_t* ctx, uint32_t id);
int amni_https_close(amni_https_ctx_t* ctx, uint32_t id);
uint32_t amni_https_open_count(const amni_https_ctx_t* ctx);
void amni_https_advance(amni_https_ctx_t* ctx, uint64_t delta_ms);
#endif
