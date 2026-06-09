#ifndef AMNI_CORE_FAT32_H
#define AMNI_CORE_FAT32_H
#include <stdint.h>
#include "amni_core/block.h"
#define AMNI_FAT32_SECTOR_SIZE 512u
#define AMNI_FAT32_ATTR_READONLY 0x01u
#define AMNI_FAT32_ATTR_HIDDEN   0x02u
#define AMNI_FAT32_ATTR_SYSTEM   0x04u
#define AMNI_FAT32_ATTR_VOLID    0x08u
#define AMNI_FAT32_ATTR_DIR      0x10u
#define AMNI_FAT32_ATTR_ARCHIVE  0x20u
#define AMNI_FAT32_ATTR_LFN      0x0Fu
#define AMNI_FAT32_EOC_MIN       0x0FFFFFF8u
#define AMNI_FAT32_NAME_MAX      255u
typedef struct __attribute__((packed)){
    uint8_t jmp[3];
    char oem[8];
    uint16_t bytes_per_sector;
    uint8_t sectors_per_cluster;
    uint16_t reserved_sectors;
    uint8_t num_fats;
    uint16_t root_entries;
    uint16_t total_sectors_16;
    uint8_t media_descriptor;
    uint16_t fat_size_16;
    uint16_t sectors_per_track;
    uint16_t num_heads;
    uint32_t hidden_sectors;
    uint32_t total_sectors_32;
    uint32_t fat_size_32;
    uint16_t ext_flags;
    uint16_t fs_version;
    uint32_t root_cluster;
    uint16_t fs_info_sector;
    uint16_t backup_boot_sector;
    uint8_t reserved[12];
    uint8_t drive_number;
    uint8_t reserved1;
    uint8_t boot_signature;
    uint32_t volume_id;
    char volume_label[11];
    char fs_type[8];
}amni_fat32_bpb_t;
typedef struct __attribute__((packed)){
    char name[11];
    uint8_t attr;
    uint8_t reserved;
    uint8_t create_time_tenths;
    uint16_t create_time;
    uint16_t create_date;
    uint16_t access_date;
    uint16_t first_cluster_hi;
    uint16_t write_time;
    uint16_t write_date;
    uint16_t first_cluster_lo;
    uint32_t size;
}amni_fat32_dirent_t;
typedef struct{
    amni_block_dev_t* dev;
    uint32_t bytes_per_sector;
    uint32_t sectors_per_cluster;
    uint32_t reserved_sectors;
    uint32_t num_fats;
    uint32_t fat_size;
    uint32_t root_cluster;
    uint32_t first_data_sector;
    uint32_t total_clusters;
    uint8_t mounted;
    uint64_t reads;
    uint64_t dir_walks;
    uint64_t loop_detected;
    uint64_t errors;
}amni_fat32_t;
typedef struct{
    char name[AMNI_FAT32_NAME_MAX+1u];
    uint32_t first_cluster;
    uint32_t size;
    uint8_t attr;
}amni_fat32_entry_t;
int amni_fat32_mount(amni_fat32_t* fs, amni_block_dev_t* dev);
int amni_fat32_read_cluster(amni_fat32_t* fs, uint32_t cluster, void* buf);
uint32_t amni_fat32_next_cluster(amni_fat32_t* fs, uint32_t cluster);
int amni_fat32_readdir(amni_fat32_t* fs, uint32_t dir_cluster, amni_fat32_entry_t* out, uint32_t max_entries, uint32_t* count_out);
int amni_fat32_read_file(amni_fat32_t* fs, uint32_t first_cluster, uint32_t size, void* buf, uint32_t buf_len, uint32_t* bytes_out);
int amni_fat32_lookup(amni_fat32_t* fs, uint32_t dir_cluster, const char* name, amni_fat32_entry_t* out);
#endif
