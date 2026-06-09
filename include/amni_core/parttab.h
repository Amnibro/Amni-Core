#ifndef AMNI_CORE_PARTTAB_H
#define AMNI_CORE_PARTTAB_H
#include <stdint.h>
#define AMNI_PARTTAB_MBR_ENTRIES 4u
#define AMNI_PARTTAB_GPT_ENTRIES_MAX 32u
#define AMNI_PARTTAB_GPT_ENTRY_BYTES 128u
#define AMNI_PARTTAB_SIG_GPT "EFI PART"
#define AMNI_PARTTAB_SIG_MBR_LO 0x55u
#define AMNI_PARTTAB_SIG_MBR_HI 0xAAu
#define AMNI_PARTTAB_SCHEME_NONE 0u
#define AMNI_PARTTAB_SCHEME_MBR 1u
#define AMNI_PARTTAB_SCHEME_GPT 2u
#define AMNI_PARTTAB_SCHEME_HYBRID 3u
#define AMNI_PARTTAB_SECTOR_BYTES 512u
typedef struct{
    uint32_t in_use;
    uint32_t type_id;
    uint64_t start_lba;
    uint64_t end_lba;
    uint8_t guid[16];
    uint32_t bootable;
}amni_part_entry_t;
typedef struct{
    uint32_t scheme;
    uint64_t disk_lba_count;
    amni_part_entry_t parts[AMNI_PARTTAB_GPT_ENTRIES_MAX];
    uint32_t part_count;
    uint64_t parsed_count;
    uint64_t rejected_overlap;
    uint64_t rejected_oob;
    uint64_t rejected_signature;
}amni_parttab_ctx_t;
void amni_parttab_init(amni_parttab_ctx_t* ctx, uint64_t disk_lba_count);
int amni_parttab_parse_mbr(amni_parttab_ctx_t* ctx, const uint8_t sector0[512]);
int amni_parttab_parse_gpt(amni_parttab_ctx_t* ctx, const uint8_t header_lba1[512], const uint8_t* entries, uint32_t entries_len);
int amni_parttab_is_hybrid(const amni_parttab_ctx_t* ctx);
uint32_t amni_parttab_count(const amni_parttab_ctx_t* ctx);
const amni_part_entry_t* amni_parttab_get(const amni_parttab_ctx_t* ctx, uint32_t index);
#endif
