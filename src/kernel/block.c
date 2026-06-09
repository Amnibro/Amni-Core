#include <string.h>
#include "amni_core/block.h"
static void copy_name(char* dst, const char* src){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<31u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
void amni_block_registry_init(amni_block_registry_t* r){
    if(!r)return;
    memset(r,0,sizeof(*r));
    r->next_id=1u;
}
uint32_t amni_block_register(amni_block_registry_t* r, const char* name, uint64_t sector_count, uint32_t sector_size, amni_block_read_fn rd, amni_block_write_fn wr, amni_block_flush_fn fl, void* priv, uint8_t readonly){
    if(!r||r->dev_count>=AMNI_BLOCK_MAX_DEVS||!rd)return 0u;
    amni_block_dev_t* d=&r->devs[r->dev_count];
    memset(d,0,sizeof(*d));
    copy_name(d->name,name);
    d->id=r->next_id++;
    d->sector_count=sector_count;
    d->sector_size=(sector_size>0u)?sector_size:AMNI_BLOCK_SECTOR_SIZE;
    d->read=rd;
    d->write=wr;
    d->flush=fl;
    d->priv=priv;
    d->readonly=readonly;
    r->dev_count++;
    return d->id;
}
amni_block_dev_t* amni_block_find(amni_block_registry_t* r, uint32_t id){
    if(!r)return 0;
    for(uint32_t i=0;i<r->dev_count;i++)if(r->devs[i].id==id)return &r->devs[i];
    return 0;
}
amni_block_dev_t* amni_block_find_name(amni_block_registry_t* r, const char* name){
    if(!r||!name)return 0;
    for(uint32_t i=0;i<r->dev_count;i++)if(strcmp(r->devs[i].name,name)==0)return &r->devs[i];
    return 0;
}
int amni_block_read(amni_block_dev_t* d, uint64_t lba, uint32_t count, void* buf){
    if(!d||!buf||count==0u){if(buf&&count>0u&&d)memset(buf,0,d->sector_size*count);return 0;}
    if(lba+count>d->sector_count){memset(buf,0,d->sector_size*count);d->errors++;return 0;}
    int ok=d->read(d,lba,count,buf);
    if(!ok){memset(buf,0,d->sector_size*count);d->errors++;return 0;}
    d->reads++;
    return 1;
}
int amni_block_write(amni_block_dev_t* d, uint64_t lba, uint32_t count, const void* buf){
    if(!d||!buf||count==0u)return 0;
    if(d->readonly){d->errors++;return 0;}
    if(!d->write){d->errors++;return 0;}
    if(lba+count>d->sector_count){d->errors++;return 0;}
    int ok=d->write(d,lba,count,buf);
    if(!ok){d->errors++;return 0;}
    d->writes++;
    return 1;
}
int amni_block_flush(amni_block_dev_t* d){
    if(!d||!d->flush)return 0;
    return d->flush(d);
}
