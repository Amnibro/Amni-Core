#ifndef AMNI_CORE_VFS_H
#define AMNI_CORE_VFS_H
#include <stdint.h>
#define AMNI_VFS_MAX_FS 8u
#define AMNI_VFS_MAX_MOUNTS 16u
#define AMNI_VFS_MAX_OPEN 64u
#define AMNI_VFS_NAME_MAX 64u
#define AMNI_VFS_PATH_MAX 256u
#define AMNI_VFS_O_READ   0x1u
#define AMNI_VFS_O_WRITE  0x2u
#define AMNI_VFS_O_CREATE 0x4u
#define AMNI_VFS_O_APPEND 0x8u
#define AMNI_VFS_T_FILE   1u
#define AMNI_VFS_T_DIR    2u
typedef struct amni_vfs amni_vfs_t;
typedef struct amni_vfs_file amni_vfs_file_t;
typedef struct{
    uint32_t type;
    uint64_t size;
    uint64_t mtime_ms;
}amni_vfs_stat_t;
typedef struct{
    char name[AMNI_VFS_NAME_MAX];
    int(*mount)(amni_vfs_file_t* root, const char* source, void* priv);
    int(*open)(amni_vfs_file_t* f, const char* path, uint32_t flags);
    int(*read)(amni_vfs_file_t* f, void* buf, uint32_t n, uint32_t* out);
    int(*write)(amni_vfs_file_t* f, const void* buf, uint32_t n, uint32_t* out);
    int(*close)(amni_vfs_file_t* f);
    int(*stat)(amni_vfs_file_t* mnt, const char* path, amni_vfs_stat_t* st);
    void* priv;
}amni_vfs_ops_t;
struct amni_vfs_file{
    uint32_t in_use;
    uint32_t mount_idx;
    uint32_t flags;
    uint64_t pos;
    uint64_t size;
    void* fs_priv;
    char path[AMNI_VFS_PATH_MAX];
};
typedef struct{
    char mountpoint[AMNI_VFS_PATH_MAX];
    uint32_t fs_idx;
    uint32_t in_use;
    amni_vfs_file_t root;
    void* fs_priv;
}amni_vfs_mount_t;
struct amni_vfs{
    amni_vfs_ops_t fs[AMNI_VFS_MAX_FS];
    uint32_t fs_count;
    amni_vfs_mount_t mounts[AMNI_VFS_MAX_MOUNTS];
    amni_vfs_file_t files[AMNI_VFS_MAX_OPEN];
    uint64_t opens;
    uint64_t closes;
    uint64_t errors;
};
void amni_vfs_init(amni_vfs_t* v);
int amni_vfs_register_fs(amni_vfs_t* v, const amni_vfs_ops_t* ops);
int amni_vfs_mount(amni_vfs_t* v, const char* fs_name, const char* mountpoint, const char* source);
int amni_vfs_unmount(amni_vfs_t* v, const char* mountpoint);
amni_vfs_file_t* amni_vfs_open(amni_vfs_t* v, const char* path, uint32_t flags);
int amni_vfs_read(amni_vfs_t* v, amni_vfs_file_t* f, void* buf, uint32_t n, uint32_t* out);
int amni_vfs_write(amni_vfs_t* v, amni_vfs_file_t* f, const void* buf, uint32_t n, uint32_t* out);
int amni_vfs_close(amni_vfs_t* v, amni_vfs_file_t* f);
int amni_vfs_stat(amni_vfs_t* v, const char* path, amni_vfs_stat_t* st);
#endif
