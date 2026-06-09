#ifndef AMNI_CORE_NTP_H
#define AMNI_CORE_NTP_H
#include <stdint.h>
#define AMNI_NTP_PACKET_BYTES 48u
#define AMNI_NTP_POOL_MAX 4u
#define AMNI_NTP_HOST_MAX 64u
#define AMNI_NTP_MAX_STRATUM 15u
#define AMNI_NTP_MAX_OFFSET_MS 1000000ll
#define AMNI_NTP_UNIX_EPOCH_DELTA 2208988800ull
#define AMNI_NTP_LEAP_UNSYNC 3u
typedef struct{
    char host[AMNI_NTP_HOST_MAX];
    uint32_t in_use;
    uint64_t last_queried_ms;
    int64_t last_offset_ms;
    uint32_t last_stratum;
}amni_ntp_server_t;
typedef struct{
    amni_ntp_server_t pool[AMNI_NTP_POOL_MAX];
    int64_t drift_ms;
    int64_t last_applied_offset_ms;
    uint64_t queries;
    uint64_t rejects_stratum;
    uint64_t rejects_leap;
    uint64_t rejects_jump;
    uint64_t rejects_malformed;
    uint64_t applied;
    uint64_t now_ms;
}amni_ntp_ctx_t;
void amni_ntp_init(amni_ntp_ctx_t* ctx);
int amni_ntp_add_server(amni_ntp_ctx_t* ctx, const char* host);
int amni_ntp_build_request(uint8_t out[AMNI_NTP_PACKET_BYTES], uint64_t tx_unix_ms);
int amni_ntp_parse_response(const uint8_t pkt[AMNI_NTP_PACKET_BYTES], uint64_t* out_t2_unix_ms, uint64_t* out_t3_unix_ms, uint32_t* out_stratum, uint32_t* out_leap);
int amni_ntp_compute_offset_ms(uint64_t t1, uint64_t t2, uint64_t t3, uint64_t t4, int64_t* out_offset_ms);
int amni_ntp_apply(amni_ntp_ctx_t* ctx, const char* host, uint64_t t1, uint64_t t2, uint64_t t3, uint64_t t4, uint32_t stratum, uint32_t leap);
void amni_ntp_advance(amni_ntp_ctx_t* ctx, uint64_t delta_ms);
#endif
