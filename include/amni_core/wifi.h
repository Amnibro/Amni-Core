#ifndef AMNI_CORE_WIFI_H
#define AMNI_CORE_WIFI_H
#include <stdint.h>
#define AMNI_WIFI_SCAN_MAX 16u
#define AMNI_WIFI_SAVED_MAX 4u
#define AMNI_WIFI_SSID_MAX 32u
#define AMNI_WIFI_PSK_MAX 64u
#define AMNI_WIFI_BSSID_BYTES 6u
#define AMNI_WIFI_SEC_OPEN 0u
#define AMNI_WIFI_SEC_WPA2_PSK 1u
#define AMNI_WIFI_STATE_IDLE 0u
#define AMNI_WIFI_STATE_SCANNING 1u
#define AMNI_WIFI_STATE_ASSOCIATING 2u
#define AMNI_WIFI_STATE_ASSOCIATED 3u
#define AMNI_WIFI_STATE_FAILED 4u
#define AMNI_WIFI_BACKOFF_WINDOW_MS 60000u
#define AMNI_WIFI_BACKOFF_FAILS 5u
typedef struct{
    char ssid[AMNI_WIFI_SSID_MAX];
    uint32_t ssid_len;
    uint8_t bssid[AMNI_WIFI_BSSID_BYTES];
    int32_t rssi_dbm;
    uint32_t channel;
    uint32_t security;
    uint64_t last_seen_ms;
    uint32_t in_use;
}amni_wifi_scan_result_t;
typedef struct{
    char ssid[AMNI_WIFI_SSID_MAX];
    uint32_t ssid_len;
    char psk[AMNI_WIFI_PSK_MAX];
    uint32_t psk_len;
    uint32_t security;
    uint32_t in_use;
    uint32_t auto_connect;
}amni_wifi_saved_t;
typedef struct{
    char ssid[AMNI_WIFI_SSID_MAX];
    uint32_t fails;
    uint64_t window_start_ms;
    uint32_t in_use;
}amni_wifi_fail_t;
typedef struct{
    amni_wifi_scan_result_t scan[AMNI_WIFI_SCAN_MAX];
    amni_wifi_saved_t saved[AMNI_WIFI_SAVED_MAX];
    amni_wifi_fail_t fails[AMNI_WIFI_SAVED_MAX];
    uint32_t state;
    uint32_t scan_count;
    uint32_t active_saved;
    uint8_t active_bssid[AMNI_WIFI_BSSID_BYTES];
    uint64_t last_scan_ms;
    uint64_t now_ms;
    uint64_t scans;
    uint64_t associates;
    uint64_t disassociates;
    uint64_t rejected_ssid;
    uint64_t rejected_bssid;
    uint64_t rejected_old_probe;
    uint64_t backoff_blocks;
}amni_wifi_ctx_t;
void amni_wifi_init(amni_wifi_ctx_t* ctx);
void amni_wifi_scan_begin(amni_wifi_ctx_t* ctx);
int amni_wifi_scan_result(amni_wifi_ctx_t* ctx, const char* ssid, const uint8_t bssid[6], int32_t rssi, uint32_t channel, uint32_t security, uint64_t probe_ms);
void amni_wifi_scan_end(amni_wifi_ctx_t* ctx);
int amni_wifi_save_network(amni_wifi_ctx_t* ctx, const char* ssid, const char* psk, uint32_t security, uint32_t auto_connect);
int amni_wifi_associate(amni_wifi_ctx_t* ctx, const char* ssid);
int amni_wifi_auth_failed(amni_wifi_ctx_t* ctx, const char* ssid);
int amni_wifi_disassociate(amni_wifi_ctx_t* ctx);
uint32_t amni_wifi_state(const amni_wifi_ctx_t* ctx);
void amni_wifi_advance(amni_wifi_ctx_t* ctx, uint64_t delta_ms);
#endif
