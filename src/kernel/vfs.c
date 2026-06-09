#include <string.h>
#include "amni_core/vfs.h"
static uint32_t path_match(const char* mp, const char* path){
    uint32_t i=0u;
    for(;mp[i]&&path[i];i++)if(mp[i]!=path[i])return 0u;
    return (mp[i]=='\0')?i:0u;
}
static amni_vfs_mount_t* resolve(amni_vfs_t* v, const char* path, uint32_t* matched){
    amni_vfs_mount_t* best=0;
    uint32_t best_len=0u;
    for(uint32_t i=0;i<AMNI_VFS_MAX_MOUNTS;i++){
        if(!v->mounts[i].in_use)continue;
        uint32_t m=path_match(v->mounts[i].mountpoint,path);
        if(m>best_len){best_len=m;best=&v->mounts[i];}
    }
    if(matched)*matched=best_len;
    return best;
}
void amni_vfs_init(amni_vfs_t* v){
    if(!v)return;
    memset(v,0,sizeof(*v));
}
int amni_vfs_register_fs(amni_vfs_t* v, const amni_vfs_ops_t* ops){
    if(!v||!ops||v->fs_count>=AMNI_VFS_MAX_FS||!ops->name[0])return 0;
    for(uint32_t i=0;i<v->fs_count;i++)if(strcmp(v->fs[i].name,ops->name)==0)return 0;
    v->fs[v->fs_count++]=*ops;
    return 1;
}
int amni_vfs_mount(amni_vfs_t* v, const char* fs_name, const char* mountpoint, const char* source){
    if(!v||!fs_name||!mountpoint||!mountpoint[0])return 0;
    int fs_idx=-1;
    for(uint32_t i=0;i<v->fs_count;i++)if(strcmp(v->fs[i].name,fs_name)==0){fs_idx=(int)i;break;}
    if(fs_idx<0){v->errors++;return 0;}
    for(uint32_t i=0;i<AMNI_VFS_MAX_MOUNTS;i++)if(v->mounts[i].in_use&&strcmp(v->mounts[i].mountpoint,mountpoint)==0){v->errors++;return 0;}
    for(uint32_t i=0;i<AMNI_VFS_MAX_MOUNTS;i++){
        if(v->mounts[i].in_use)continue;
        amni_vfs_mount_t* m=&v->mounts[i];
        memset(m,0,sizeof(*m));
        uint32_t k=0;
        for(;k<AMNI_VFS_PATH_MAX-1u&&mountpoint[k];k++)m->mountpoint[k]=mountpoint[k];
        m->mountpoint[k]='\0';
        m->fs_idx=(uint32_t)fs_idx;
        m->in_use=1u;
        m->root.in_use=1u;
        m->root.mount_idx=i;
        if(v->fs[fs_idx].mount){
            int ok=v->fs[fs_idx].mount(&m->root,source,v->fs[fs_idx].priv);
            if(!ok){m->in_use=0u;v->errors++;return 0;}
        }
        m->fs_priv=m->root.fs_priv;
        return 1;
    }
    v->errors++;
    return 0;
}
int amni_vfs_unmount(amni_vfs_t* v, const char* mountpoint){
    if(!v||!mountpoint)return 0;
    for(uint32_t i=0;i<AMNI_VFS_MAX_MOUNTS;i++){
        if(!v->mounts[i].in_use||strcmp(v->mounts[i].mountpoint,mountpoint)!=0)continue;
        for(uint32_t j=0;j<AMNI_VFS_MAX_OPEN;j++)if(v->files[j].in_use&&v->files[j].mount_idx==i)return 0;
        v->mounts[i].in_use=0u;
        return 1;
    }
    return 0;
}
amni_vfs_file_t* amni_vfs_open(amni_vfs_t* v, const char* path, uint32_t flags){
    if(!v||!path)return 0;
    uint32_t matched=0u;
    amni_vfs_mount_t* m=resolve(v,path,&matched);
    if(!m){v->errors++;return 0;}
    uint32_t fs_idx=m->fs_idx;
    if(!v->fs[fs_idx].open){v->errors++;return 0;}
    for(uint32_t i=0;i<AMNI_VFS_MAX_OPEN;i++){
        if(v->files[i].in_use)continue;
        amni_vfs_file_t* f=&v->files[i];
        memset(f,0,sizeof(*f));
        f->mount_idx=(uint32_t)(m-v->mounts);
        f->flags=flags;
        f->fs_priv=m->fs_priv;
        uint32_t k=0u;
        const char* rel=path+matched;
        if(*rel=='\0')rel="/";
        for(;k<AMNI_VFS_PATH_MAX-1u&&rel[k];k++)f->path[k]=rel[k];
        f->path[k]='\0';
        int ok=v->fs[fs_idx].open(f,f->path,flags);
        if(!ok){v->errors++;return 0;}
        f->in_use=1u;
        v->opens++;
        return f;
    }
    v->errors++;
    return 0;
}
int amni_vfs_read(amni_vfs_t* v, amni_vfs_file_t* f, void* buf, uint32_t n, uint32_t* out){
    if(out)*out=0u;
    if(!v||!f||!f->in_use||!buf)return 0;
    if((f->flags&AMNI_VFS_O_READ)==0u)return 0;
    uint32_t fs_idx=v->mounts[f->mount_idx].fs_idx;
    if(!v->fs[fs_idx].read)return 0;
    uint32_t got=0u;
    int ok=v->fs[fs_idx].read(f,buf,n,&got);
    if(ok)f->pos+=got;
    if(out)*out=got;
    return ok;
}
int amni_vfs_write(amni_vfs_t* v, amni_vfs_file_t* f, const void* buf, uint32_t n, uint32_t* out){
    if(out)*out=0u;
    if(!v||!f||!f->in_use||!buf)return 0;
    if((f->flags&AMNI_VFS_O_WRITE)==0u)return 0;
    uint32_t fs_idx=v->mounts[f->mount_idx].fs_idx;
    if(!v->fs[fs_idx].write)return 0;
    uint32_t wrote=0u;
    int ok=v->fs[fs_idx].write(f,buf,n,&wrote);
    if(ok){f->pos+=wrote;if(f->pos>f->size)f->size=f->pos;}
    if(out)*out=wrote;
    return ok;
}
int amni_vfs_close(amni_vfs_t* v, amni_vfs_file_t* f){
    if(!v||!f||!f->in_use)return 0;
    uint32_t fs_idx=v->mounts[f->mount_idx].fs_idx;
    int ok=v->fs[fs_idx].close?v->fs[fs_idx].close(f):1;
    f->in_use=0u;
    v->closes++;
    return ok;
}
int amni_vfs_stat(amni_vfs_t* v, const char* path, amni_vfs_stat_t* st){
    if(!v||!path||!st)return 0;
    memset(st,0,sizeof(*st));
    uint32_t matched=0u;
    amni_vfs_mount_t* m=resolve(v,path,&matched);
    if(!m)return 0;
    uint32_t fs_idx=m->fs_idx;
    if(!v->fs[fs_idx].stat)return 0;
    return v->fs[fs_idx].stat(&m->root,path+matched,st);
}
