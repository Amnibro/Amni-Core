#ifndef AMNI_CORE_SMBIOS_H
#define AMNI_CORE_SMBIOS_H
#include <stdint.h>
#define AMNI_SMBIOS_T_BIOS   0u
#define AMNI_SMBIOS_T_SYSTEM 1u
#define AMNI_SMBIOS_T_BOARD  2u
#define AMNI_SMBIOS_T_CHASSIS 3u
#define AMNI_SMBIOS_T_CPU    4u
#define AMNI_SMBIOS_T_MEM_ARRAY 16u
#define AMNI_SMBIOS_T_MEM_DEV 17u
#define AMNI_SMBIOS_T_END 127u
typedef struct __attribute__((packed)){
    char anchor[4];
    uint8_t checksum;
    uint8_t length;
    uint8_t major;
    uint8_t minor;
    uint16_t max_struct_size;
    uint8_t entry_revision;
    uint8_t reserved[5];
    char dmi_anchor[5];
    uint8_t dmi_checksum;
    uint16_t table_length;
    uint32_t table_address;
    uint16_t num_structs;
    uint8_t bcd_revision;
}amni_smbios_ep_t;
typedef struct __attribute__((packed)){
    uint8_t type;
    uint8_t length;
    uint16_t handle;
}amni_smbios_hdr_t;
typedef struct{
    const char* vendor;
    const char* version;
    const char* release_date;
    uint8_t major;
    uint8_t minor;
}amni_smbios_bios_t;
typedef struct{
    const char* manufacturer;
    const char* product;
    const char* version;
    const char* serial;
    uint8_t uuid[16];
}amni_smbios_system_t;
typedef struct{
    const char* socket;
    const char* manufacturer;
    const char* version;
    uint16_t current_mhz;
    uint16_t max_mhz;
    uint8_t core_count;
    uint8_t thread_count;
}amni_smbios_cpu_t;
typedef struct{
    const char* device_locator;
    const char* manufacturer;
    const char* part_number;
    uint64_t size_bytes;
    uint16_t speed_mts;
    uint8_t type;
}amni_smbios_mem_t;
typedef struct{
    const amni_smbios_ep_t* ep;
    const uint8_t* table;
    uint32_t table_len;
    uint16_t num_structs;
    amni_smbios_bios_t bios;
    amni_smbios_system_t system;
    uint32_t cpu_count;
    amni_smbios_cpu_t cpus[8];
    uint32_t mem_count;
    amni_smbios_mem_t mems[16];
    uint32_t parsed;
    uint32_t errors;
}amni_smbios_ctx_t;
int amni_smbios_ep_valid(const amni_smbios_ep_t* ep);
int amni_smbios_init(amni_smbios_ctx_t* ctx, const amni_smbios_ep_t* ep);
int amni_smbios_parse(amni_smbios_ctx_t* ctx);
const char* amni_smbios_string(const amni_smbios_hdr_t* h, uint32_t struct_len, uint32_t max_bytes, uint8_t index);
#endif
