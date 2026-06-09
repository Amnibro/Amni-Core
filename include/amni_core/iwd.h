#ifndef AMNI_CORE_IWD_H
#define AMNI_CORE_IWD_H
#include <stdint.h>
#define AMNI_IWD_AP_MAX 8u
#define AMNI_IWD_SSID_MAX 33u
#define AMNI_IWD_PSK_MAX 64u
#define AMNI_IWD_SEC_OPEN 0u
#define AMNI_IWD_SEC_PSK  1u
#define AMNI_IWD_SEC_EAP  2u
typedef struct{
    uint32_t in_use;
    uint32_t security;
    int32_t signal_dbm;
    uint32_t known;
    char ssid[AMNI_IWD_SSID_MAX];
}amni_iwd_ap_t;
typedef struct{
    amni_iwd_ap_t aps[AMNI_IWD_AP_MAX];
    uint32_t scanned;
    uint32_t connected;
    char connected_ssid[AMNI_IWD_SSID_MAX];
    uint64_t scans;
    uint64_t connects;
    uint64_t disconnects;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_security;
    uint64_t rejected_not_scanned;
    uint64_t rejected_bad_psk;
}amni_iwd_ctx_t;
void amni_iwd_init(amni_iwd_ctx_t* ctx);
uint32_t amni_iwd_scan(amni_iwd_ctx_t* ctx);
int amni_iwd_add_ap(amni_iwd_ctx_t* ctx, const char* ssid, uint32_t security, int32_t dbm);
int amni_iwd_connect(amni_iwd_ctx_t* ctx, const char* ssid, const char* psk);
int amni_iwd_disconnect(amni_iwd_ctx_t* ctx);
uint32_t amni_iwd_ap_count(const amni_iwd_ctx_t* ctx);
#endif
