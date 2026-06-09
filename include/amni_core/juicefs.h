#ifndef AMNI_CORE_JUICEFS_H
#define AMNI_CORE_JUICEFS_H
#include <stdint.h>
#define AMNI_JFS_MAX 32u
typedef struct { uint32_t inode; uint32_t link_count; uint32_t fsck_ok; } amni_jfs_inode_t;
typedef struct { amni_jfs_inode_t i[AMNI_JFS_MAX]; uint32_t n; uint32_t scanned; uint32_t rejected_fsck_fail; } amni_jfs_t;
void amni_jfs_init(amni_jfs_t* j);
uint32_t amni_jfs_add(amni_jfs_t* j, uint32_t inode, uint32_t link_count, uint32_t fsck_ok);
uint32_t amni_jfs_check(amni_jfs_t* j, uint32_t inode);
#endif
