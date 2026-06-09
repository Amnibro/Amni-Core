#ifndef AMNI_CORE_BLUETOOTH_H
#define AMNI_CORE_BLUETOOTH_H
#include <stdint.h>
#define AMNI_BT_DISCOVERED_MAX 16u
#define AMNI_BT_PAIRED_MAX 8u
#define AMNI_BT_HANDLES_MAX 32u
#define AMNI_BT_ADDR_BYTES 6u
#define AMNI_BT_NAME_MAX 24u
#define AMNI_BT_KEY_BYTES 16u
#define AMNI_BT_UUID_BYTES 16u
#define AMNI_BT_ATTR_VALUE_MAX 32u
#define AMNI_BT_PAIR_JUST_WORKS 0u
#define AMNI_BT_PAIR_PASSKEY 1u
#define AMNI_BT_PROP_READ  0x01u
#define AMNI_BT_PROP_WRITE 0x02u
#define AMNI_BT_PROP_NOTIFY 0x04u
typedef struct{
    uint8_t addr[AMNI_BT_ADDR_BYTES];
    char name[AMNI_BT_NAME_MAX];
    int32_t rssi_dbm;
    uint64_t last_seen_ms;
    uint32_t paired;
    uint32_t in_use;
}amni_bt_device_t;
typedef struct{
    uint8_t addr[AMNI_BT_ADDR_BYTES];
    uint8_t key[AMNI_BT_KEY_BYTES];
    uint32_t method;
    uint64_t paired_at_ms;
    uint32_t in_use;
}amni_bt_bond_t;
typedef struct{
    uint32_t handle;
    uint8_t uuid[AMNI_BT_UUID_BYTES];
    uint32_t properties;
    uint8_t value[AMNI_BT_ATTR_VALUE_MAX];
    uint32_t value_len;
    uint32_t in_use;
}amni_bt_attr_t;
typedef struct{
    amni_bt_device_t devices[AMNI_BT_DISCOVERED_MAX];
    amni_bt_bond_t bonds[AMNI_BT_PAIRED_MAX];
    amni_bt_attr_t attrs[AMNI_BT_HANDLES_MAX];
    uint32_t next_handle;
    uint32_t scanning;
    uint64_t now_ms;
    uint64_t rng_state;
    uint64_t scans;
    uint64_t discovered;
    uint64_t pairings_ok;
    uint64_t pairings_fail;
    uint64_t unpairings;
    uint64_t gatt_reads;
    uint64_t gatt_writes;
    uint64_t gatt_rejects;
    uint64_t dropped_devices;
}amni_bt_ctx_t;
void amni_bt_init(amni_bt_ctx_t* ctx, uint64_t rng_seed);
void amni_bt_scan_begin(amni_bt_ctx_t* ctx);
int amni_bt_scan_result(amni_bt_ctx_t* ctx, const uint8_t addr[6], const char* name, int32_t rssi);
void amni_bt_scan_end(amni_bt_ctx_t* ctx);
int amni_bt_pair(amni_bt_ctx_t* ctx, const uint8_t addr[6], uint32_t method, uint32_t passkey);
int amni_bt_unpair(amni_bt_ctx_t* ctx, const uint8_t addr[6]);
int amni_bt_is_paired(const amni_bt_ctx_t* ctx, const uint8_t addr[6]);
uint32_t amni_bt_attr_register(amni_bt_ctx_t* ctx, const uint8_t uuid[16], uint32_t properties, const uint8_t* initial, uint32_t len);
int amni_bt_attr_read(amni_bt_ctx_t* ctx, uint32_t handle, uint8_t* out, uint32_t cap, uint32_t* out_len);
int amni_bt_attr_write(amni_bt_ctx_t* ctx, uint32_t handle, const uint8_t* data, uint32_t len);
void amni_bt_advance(amni_bt_ctx_t* ctx, uint64_t delta_ms);
#endif
