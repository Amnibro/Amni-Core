#ifndef AMNI_CORE_EFI_FILE_H
#define AMNI_CORE_EFI_FILE_H
#include <stdint.h>
#include "amni_core/efi.h"

/* EFI Simple File System Protocol */
#define EFI_SFS_GUID (efi_guid_t){0x964e5b22,0x6459,0x11d2,{0x8e,0x39,0x00,0xa0,0xc9,0x69,0x72,0x3b}}
#define EFI_LOADED_IMAGE_GUID (efi_guid_t){0x5b1b31a1,0x9562,0x11d2,{0x8e,0x3f,0x00,0xa0,0xc9,0x69,0x72,0x3b}}
#define EFI_FILE_INFO_GUID (efi_guid_t){0x09576e92,0x6d3f,0x11d2,{0x8e,0x39,0x00,0xa0,0xc9,0x69,0x72,0x3b}}

#define EFI_FILE_MODE_READ    0x0000000000000001ULL
#define EFI_FILE_MODE_WRITE   0x0000000000000002ULL
#define EFI_FILE_MODE_CREATE  0x8000000000000000ULL
#define EFI_FILE_DIRECTORY    0x0000000000000010ULL

typedef struct efi_file_protocol {
    uint64_t revision;
    efi_status_t (*open)(struct efi_file_protocol* self, struct efi_file_protocol** new_handle,
                         efi_char16_t* filename, uint64_t open_mode, uint64_t attributes);
    efi_status_t (*close)(struct efi_file_protocol* self);
    efi_status_t (*delete_fn)(struct efi_file_protocol* self);
    efi_status_t (*read)(struct efi_file_protocol* self, uint64_t* buffer_size, void* buffer);
    efi_status_t (*write)(struct efi_file_protocol* self, uint64_t* buffer_size, void* buffer);
    void* get_position;
    efi_status_t (*set_position)(struct efi_file_protocol* self, uint64_t position);
    efi_status_t (*get_info)(struct efi_file_protocol* self, efi_guid_t* info_type,
                             uint64_t* buffer_size, void* buffer);
    void* set_info;
    void* flush;
} efi_file_protocol_t;

typedef struct efi_sfs_protocol {
    uint64_t revision;
    efi_status_t (*open_volume)(struct efi_sfs_protocol* self, efi_file_protocol_t** root);
} efi_sfs_protocol_t;

typedef struct {
    uint64_t revision;
    void* parent_handle;
    void* system_table;
    efi_handle_t device_handle;
    void* file_path;
    void* reserved;
    uint32_t load_options_size;
    void* load_options;
} efi_loaded_image_t;

/* File info structure returned by get_info */
typedef struct {
    uint64_t size;       /* size of this struct including filename */
    uint64_t file_size;
    uint64_t physical_size;
    efi_time_t create_time;
    efi_time_t last_access;
    efi_time_t modification;
    uint64_t attribute;
    efi_char16_t file_name[1]; /* variable length */
} efi_file_info_t;

/* Amni EFI file context */
#define AMNI_EFI_FILE_MAX_DIR  32
#define AMNI_EFI_FILE_NAME_MAX 64

typedef struct {
    efi_char16_t name[AMNI_EFI_FILE_NAME_MAX];
    uint64_t size;
    uint8_t is_dir;
} amni_efi_dir_entry_t;

typedef struct {
    efi_file_protocol_t* root;
    struct efi_boot_services* bs;
    uint8_t initialized;
} amni_efi_file_ctx_t;

int  amni_efi_file_init(amni_efi_file_ctx_t* ctx, struct efi_boot_services* bs, efi_handle_t image_handle);
int  amni_efi_file_read(amni_efi_file_ctx_t* ctx, const efi_char16_t* path,
                        uint8_t** out_data, uint64_t* out_size);
void amni_efi_file_free(amni_efi_file_ctx_t* ctx, uint8_t* data);
int  amni_efi_file_list(amni_efi_file_ctx_t* ctx, const efi_char16_t* dir_path,
                        amni_efi_dir_entry_t* entries, int max_entries);
int  amni_efi_file_write(amni_efi_file_ctx_t* ctx, const efi_char16_t* path,
                         const uint8_t* data, uint64_t size);
int  amni_efi_file_create(amni_efi_file_ctx_t* ctx, const efi_char16_t* path);
int  amni_efi_dir_create(amni_efi_file_ctx_t* ctx, const efi_char16_t* path);
int  amni_efi_file_delete(amni_efi_file_ctx_t* ctx, const efi_char16_t* path);

#endif
