#include <string.h>
#include "amni_core/fat32.h"
static uint8_t sector_buf[512];
static uint8_t cluster_buf[32u*512u];
static uint32_t cluster_to_sector(const amni_fat32_t* fs, uint32_t cluster){
    return fs->first_data_sector+(cluster-2u)*fs->sectors_per_cluster;
}
static int read_sectors(amni_fat32_t* fs, uint32_t lba, uint32_t count, void* buf){
    uint32_t dev_ss=fs->dev->sector_size;
    uint32_t need_bytes=count*fs->bytes_per_sector;
    uint32_t dev_count=need_bytes/dev_ss;
    if(dev_count==0u)dev_count=1u;
    uint32_t dev_lba=(uint32_t)((uint64_t)lba*fs->bytes_per_sector/dev_ss);
    if(!amni_block_read(fs->dev,dev_lba,dev_count,buf)){fs->errors++;return 0;}
    fs->reads++;
    return 1;
}
int amni_fat32_mount(amni_fat32_t* fs, amni_block_dev_t* dev){
    if(!fs||!dev)return 0;
    memset(fs,0,sizeof(*fs));
    fs->dev=dev;
    fs->bytes_per_sector=512u;
    if(!amni_block_read(dev,0,1,sector_buf)){fs->errors++;return 0;}
    const amni_fat32_bpb_t* b=(const amni_fat32_bpb_t*)sector_buf;
    if(b->bytes_per_sector!=512u&&b->bytes_per_sector!=1024u&&b->bytes_per_sector!=2048u&&b->bytes_per_sector!=4096u)return 0;
    if(b->sectors_per_cluster==0u||b->sectors_per_cluster>32u)return 0;
    if(b->num_fats==0u)return 0;
    if(b->fat_size_32==0u)return 0;
    if(b->root_cluster<2u)return 0;
    fs->bytes_per_sector=b->bytes_per_sector;
    fs->sectors_per_cluster=b->sectors_per_cluster;
    fs->reserved_sectors=b->reserved_sectors;
    fs->num_fats=b->num_fats;
    fs->fat_size=b->fat_size_32;
    fs->root_cluster=b->root_cluster;
    fs->first_data_sector=fs->reserved_sectors+fs->num_fats*fs->fat_size;
    uint32_t total=b->total_sectors_32?b->total_sectors_32:b->total_sectors_16;
    uint32_t data_sectors=total-fs->first_data_sector;
    fs->total_clusters=data_sectors/fs->sectors_per_cluster;
    fs->mounted=1u;
    return 1;
}
int amni_fat32_read_cluster(amni_fat32_t* fs, uint32_t cluster, void* buf){
    if(!fs||!fs->mounted||cluster<2u||cluster>=fs->total_clusters+2u)return 0;
    return read_sectors(fs,cluster_to_sector(fs,cluster),fs->sectors_per_cluster,buf);
}
uint32_t amni_fat32_next_cluster(amni_fat32_t* fs, uint32_t cluster){
    if(!fs||!fs->mounted||cluster<2u)return 0u;
    uint32_t fat_offset=cluster*4u;
    uint32_t fat_sector=fs->reserved_sectors+(fat_offset/fs->bytes_per_sector);
    uint32_t ent_offset=fat_offset%fs->bytes_per_sector;
    if(!read_sectors(fs,fat_sector,1,sector_buf))return 0u;
    uint32_t val=0u;
    const uint8_t* p=sector_buf+ent_offset;
    val=(uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
    return val&0x0FFFFFFFu;
}
static void name_from_83(const char* raw, char* out){
    uint32_t n=0u;
    for(uint32_t i=0;i<8u&&raw[i]!=' '&&raw[i]!='\0';i++)out[n++]=raw[i];
    if(raw[8]!=' '&&raw[8]!='\0'){out[n++]='.';for(uint32_t i=8;i<11u&&raw[i]!=' '&&raw[i]!='\0';i++)out[n++]=raw[i];}
    out[n]='\0';
}
int amni_fat32_readdir(amni_fat32_t* fs, uint32_t dir_cluster, amni_fat32_entry_t* out, uint32_t max_entries, uint32_t* count_out){
    if(!fs||!fs->mounted||!out||max_entries==0u)return 0;
    if(count_out)*count_out=0u;
    uint32_t cluster=dir_cluster?dir_cluster:fs->root_cluster;
    uint32_t emitted=0u;
    uint32_t loops=0u;
    while(cluster>=2u&&cluster<AMNI_FAT32_EOC_MIN){
        if(loops++>fs->total_clusters){fs->loop_detected++;return 0;}
        if(!amni_fat32_read_cluster(fs,cluster,cluster_buf))return 0;
        uint32_t entries=fs->sectors_per_cluster*fs->bytes_per_sector/sizeof(amni_fat32_dirent_t);
        const amni_fat32_dirent_t* d=(const amni_fat32_dirent_t*)cluster_buf;
        for(uint32_t i=0;i<entries&&emitted<max_entries;i++){
            uint8_t first=(uint8_t)d[i].name[0];
            if(first==0x00u){cluster=AMNI_FAT32_EOC_MIN;break;}
            if(first==0xE5u)continue;
            if((d[i].attr&AMNI_FAT32_ATTR_LFN)==AMNI_FAT32_ATTR_LFN)continue;
            if(d[i].attr&AMNI_FAT32_ATTR_VOLID)continue;
            amni_fat32_entry_t* e=&out[emitted++];
            memset(e,0,sizeof(*e));
            name_from_83(d[i].name,e->name);
            e->first_cluster=((uint32_t)d[i].first_cluster_hi<<16)|d[i].first_cluster_lo;
            e->size=d[i].size;
            e->attr=d[i].attr;
        }
        if(emitted>=max_entries||cluster==AMNI_FAT32_EOC_MIN)break;
        cluster=amni_fat32_next_cluster(fs,cluster);
    }
    fs->dir_walks++;
    if(count_out)*count_out=emitted;
    return 1;
}
int amni_fat32_read_file(amni_fat32_t* fs, uint32_t first_cluster, uint32_t size, void* buf, uint32_t buf_len, uint32_t* bytes_out){
    if(!fs||!fs->mounted||!buf)return 0;
    if(bytes_out)*bytes_out=0u;
    uint32_t remaining=size<buf_len?size:buf_len;
    uint32_t cluster=first_cluster;
    uint32_t cluster_bytes=fs->sectors_per_cluster*fs->bytes_per_sector;
    uint32_t written=0u;
    uint32_t loops=0u;
    while(cluster>=2u&&cluster<AMNI_FAT32_EOC_MIN&&remaining>0u){
        if(loops++>fs->total_clusters){fs->loop_detected++;return 0;}
        if(!amni_fat32_read_cluster(fs,cluster,cluster_buf))return 0;
        uint32_t n=remaining<cluster_bytes?remaining:cluster_bytes;
        memcpy((uint8_t*)buf+written,cluster_buf,n);
        written+=n;
        remaining-=n;
        cluster=amni_fat32_next_cluster(fs,cluster);
    }
    if(bytes_out)*bytes_out=written;
    return 1;
}
int amni_fat32_lookup(amni_fat32_t* fs, uint32_t dir_cluster, const char* name, amni_fat32_entry_t* out){
    if(!fs||!name||!out)return 0;
    static amni_fat32_entry_t scratch[64];
    uint32_t n=0u;
    if(!amni_fat32_readdir(fs,dir_cluster,scratch,64,&n))return 0;
    for(uint32_t i=0;i<n;i++){
        if(strcmp(scratch[i].name,name)==0){*out=scratch[i];return 1;}
    }
    return 0;
}
