#include <string.h>
#include "amni_core/efi_file.h"

int amni_efi_file_init(amni_efi_file_ctx_t* ctx, struct efi_boot_services* bs, efi_handle_t image_handle) {
    if (!ctx || !bs) return 0;
    memset(ctx, 0, sizeof(*ctx));
    ctx->bs = bs;

    efi_sfs_protocol_t* sfs = 0;
    efi_guid_t sfs_guid = EFI_SFS_GUID;
    efi_status_t s;

    /* Try to get loaded image protocol to find our device handle */
    efi_loaded_image_t* li = 0;
    efi_guid_t li_guid = EFI_LOADED_IMAGE_GUID;
    if (bs->handle_protocol(image_handle, &li_guid, (void**)&li) == EFI_SUCCESS && li) {
        s = bs->handle_protocol(li->device_handle, &sfs_guid, (void**)&sfs);
    }

    /* Fallback: If we couldn't get it from the boot device, just grab the first SFS we can find */       
    if (!sfs) {
        uint64_t count = 0;
        efi_handle_t* handles = 0;
        if (bs->locate_handle_buffer(2, &sfs_guid, 0, &count, &handles) == EFI_SUCCESS && count > 0) {
            for (uint64_t i = 0; i < count; i++) {
                if (bs->handle_protocol(handles[i], &sfs_guid, (void**)&sfs) == EFI_SUCCESS && sfs) {
                    if (sfs->open_volume(sfs, &ctx->root) == EFI_SUCCESS && ctx->root) {
                        ctx->initialized = 1;
                        bs->free_pool(handles);
                        return 1;
                    }
                }
            }
            bs->free_pool(handles);
        }
    }

    if (!sfs) return 0;

    /* Open the root volume */
    s = sfs->open_volume(sfs, &ctx->root);
    if (s != EFI_SUCCESS || !ctx->root) return 0;

    ctx->initialized = 1;
    return 1;}

int amni_efi_file_read(amni_efi_file_ctx_t* ctx, const efi_char16_t* path,
                       uint8_t** out_data, uint64_t* out_size) {
    if (!ctx || !ctx->initialized || !path || !out_data || !out_size) return 0;

    /* Retry the open too: under VBox the directory read during open() flaky-fails for files in
       large dirs (e.g. /lib with 100+ wine .so), so a single open() returns not-found. */
    efi_file_protocol_t* file = 0;
    efi_status_t s = (efi_status_t)0x8000000000000007ull;
    for (int oa = 0; oa < 64; oa++) {
        file = 0;
        s = ctx->root->open(ctx->root, &file, (efi_char16_t*)path, EFI_FILE_MODE_READ, 0);
        if (s == EFI_SUCCESS && file) break;
    }
    if (s != EFI_SUCCESS || !file) return 0;

    efi_guid_t fi_guid = EFI_FILE_INFO_GUID;
    uint8_t info_buf[256];
    uint64_t info_size = sizeof(info_buf);
    s = file->get_info(file, &fi_guid, &info_size, info_buf);
    if (s != EFI_SUCCESS) { file->close(file); return 0; }

    efi_file_info_t* fi = (efi_file_info_t*)info_buf;
    if (fi->attribute & EFI_FILE_DIRECTORY) { file->close(file); return 0; }
    uint64_t fsize = fi->file_size;
    if (fsize == 0) { file->close(file); return 0; }

    uint8_t* buf = 0;
    s = ctx->bs->allocate_pool(EfiLoaderData, fsize, (void**)&buf);
    if (s != EFI_SUCCESS || !buf) { file->close(file); return 0; }

    /* VirtualBox's EFI FAT driver intermittently returns EFI_SUCCESS from file->read with 0
       bytes mid-read; the old `break` then falsely "succeeded" at size 0 (wine64/ld-musl
       failed to load on VBox). Resume-retry instead — the file position is unchanged, so we
       just re-read the still-missing bytes (no whole-file re-open, so no slowdown). OVMF/QEMU
       never returns a short 0 so this is a no-op there. */
    uint64_t done = 0; int zr = 0;
    while (done < fsize) {
        uint64_t chunk = fsize - done;
        if (chunk > 0x1000000ull) chunk = 0x1000000ull;
        s = file->read(file, &chunk, buf + done);
        if (s != EFI_SUCCESS) { ctx->bs->free_pool(buf); file->close(file); return 0; }
        if (chunk == 0) {
            /* VBox EFI FAT returns SUCCESS+0 persistently at this position; a fresh open reads it.
               Re-open + seek to `done` (resume — no whole-file re-read, so large files stay fast). */
            if (++zr > 64) { ctx->bs->free_pool(buf); file->close(file); return 0; }
            file->close(file); file = 0;
            if (ctx->root->open(ctx->root, &file, (efi_char16_t*)path, EFI_FILE_MODE_READ, 0) != EFI_SUCCESS || !file) { ctx->bs->free_pool(buf); return 0; }
            file->set_position(file, done);
            continue;
        }
        zr = 0; done += chunk;
    }
    file->close(file);
    if (done != fsize) { ctx->bs->free_pool(buf); return 0; }
    *out_data = buf;
    *out_size = done;
    return 1;
}

void amni_efi_file_free(amni_efi_file_ctx_t* ctx, uint8_t* data) {
    if (ctx && ctx->bs && data) {
        ctx->bs->free_pool(data);
    }
}

int amni_efi_file_list(amni_efi_file_ctx_t* ctx, const efi_char16_t* dir_path,
                       amni_efi_dir_entry_t* entries, int max_entries) {
    if (!ctx || !ctx->initialized || !entries || max_entries <= 0) return 0;

    efi_file_protocol_t* dir = 0;
    efi_status_t s = ctx->root->open(ctx->root, &dir, (efi_char16_t*)dir_path,
                                     EFI_FILE_MODE_READ, 0);
    if (s != EFI_SUCCESS || !dir) return -1;

    int count = 0;
    uint8_t buf[512];

    while (count < max_entries) {
        uint64_t buf_size = sizeof(buf);
        s = dir->read(dir, &buf_size, buf);
        if (s != EFI_SUCCESS || buf_size == 0) break;

        efi_file_info_t* fi = (efi_file_info_t*)buf;
        amni_efi_dir_entry_t* e = &entries[count];
        e->size = fi->file_size;
        e->is_dir = (fi->attribute & EFI_FILE_DIRECTORY) ? 1 : 0;

        /* Copy filename (wide string) */
        int j = 0;
        while (j < AMNI_EFI_FILE_NAME_MAX - 1 && fi->file_name[j]) {
            e->name[j] = fi->file_name[j];
            j++;
        }
        e->name[j] = 0;

        /* Skip . and .. */
        if (e->name[0] == '.' && (e->name[1] == 0 || (e->name[1] == '.' && e->name[2] == 0)))
            continue;

        count++;
    }

    dir->close(dir);
    return count;
}

int amni_efi_file_write(amni_efi_file_ctx_t* ctx, const efi_char16_t* path,
                        const uint8_t* data, uint64_t size) {
    if (!ctx || !ctx->initialized || !path || !data) return 0;

    /* Delete any existing file first so a shorter overwrite can't leave a stale
       tail (EFI_FILE_PROTOCOL has no O_TRUNC; writing at position 0 only replaces
       the leading bytes). A non-existent file just fails to open — harmless. */
    efi_file_protocol_t* old = 0;
    if (ctx->root->open(ctx->root, &old, (efi_char16_t*)path,
                        EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE, 0) == EFI_SUCCESS && old) {
        old->delete_fn(old); /* closes + deletes */
    }

    efi_file_protocol_t* file = 0;
    efi_status_t s = ctx->root->open(ctx->root, &file, (efi_char16_t*)path,
                                     EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE, 0);
    if (s != EFI_SUCCESS || !file) return 0;

    uint64_t write_size = size;
    s = file->write(file, &write_size, (void*)data);
    file->close(file);
    return (s == EFI_SUCCESS && write_size == size) ? 1 : 0;
}

/* Create-if-absent without truncating (for `touch`): open with CREATE and close. */
int amni_efi_file_create(amni_efi_file_ctx_t* ctx, const efi_char16_t* path) {
    if (!ctx || !ctx->initialized || !path) return 0;
    efi_file_protocol_t* file = 0;
    efi_status_t s = ctx->root->open(ctx->root, &file, (efi_char16_t*)path,
                                     EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE, 0);
    if (s != EFI_SUCCESS || !file) return 0;
    file->close(file);
    return 1;
}

int amni_efi_dir_create(amni_efi_file_ctx_t* ctx, const efi_char16_t* path) {
    if (!ctx || !ctx->initialized || !path) return 0;
    efi_file_protocol_t* dir = 0;
    efi_status_t s = ctx->root->open(ctx->root, &dir, (efi_char16_t*)path,
                                     EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE, EFI_FILE_DIRECTORY);
    if (s != EFI_SUCCESS || !dir) return 0;
    dir->close(dir);
    return 1;
}
int amni_efi_file_delete(amni_efi_file_ctx_t* ctx, const efi_char16_t* path) {
    if (!ctx || !ctx->initialized || !path) return 0;

    efi_file_protocol_t* file = 0;
    efi_status_t s = ctx->root->open(ctx->root, &file, (efi_char16_t*)path,
                                     EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE, 0);
    if (s != EFI_SUCCESS || !file) return 0;

    /* EFI Delete closes the file handle automatically */
    s = file->delete_fn(file);
    return (s == EFI_SUCCESS) ? 1 : 0;
}
