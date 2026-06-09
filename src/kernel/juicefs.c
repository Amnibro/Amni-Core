#include "amni_core/juicefs.h"
void amni_jfs_init(amni_jfs_t* j){ j->n=0u; j->scanned=0u; j->rejected_fsck_fail=0u; }
uint32_t amni_jfs_add(amni_jfs_t* j, uint32_t inode, uint32_t link_count, uint32_t fsck_ok){
  if(j->n>=AMNI_JFS_MAX) return 0u;
  j->i[j->n].inode=inode; j->i[j->n].link_count=link_count; j->i[j->n].fsck_ok=fsck_ok; ++j->n; return 1u;
}
uint32_t amni_jfs_check(amni_jfs_t* j, uint32_t inode){
  ++j->scanned;
  for(uint32_t i=0u;i<j->n;++i){
    if(j->i[i].inode==inode){
      return (j->i[i].fsck_ok && j->i[i].link_count>0u) ? 1u : (++j->rejected_fsck_fail, 0u);
    }
  }
  ++j->rejected_fsck_fail; return 0u;
}
