#include <string.h>
#include "amni_core/parttab.h"
static uint32_t rd32le(const uint8_t* p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t rd64le(const uint8_t* p){return (uint64_t)rd32le(p)|((uint64_t)rd32le(p+4)<<32);}
static int overlaps(const amni_part_entry_t* a, const amni_part_entry_t* b){
    if(a->start_lba>b->end_lba||b->start_lba>a->end_lba)return 0;
    return 1;
}
void amni_parttab_init(amni_parttab_ctx_t* ctx, uint64_t disk_lba_count){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->scheme=AMNI_PARTTAB_SCHEME_NONE;
    ctx->disk_lba_count=disk_lba_count;
}
int amni_parttab_parse_mbr(amni_parttab_ctx_t* ctx, const uint8_t s[512]){
    if(!ctx||!s)return 0;
    if(s[510]!=AMNI_PARTTAB_SIG_MBR_LO||s[511]!=AMNI_PARTTAB_SIG_MBR_HI){ctx->rejected_signature++;return 0;}
    const uint8_t* pt=s+446;
    amni_part_entry_t tmp[AMNI_PARTTAB_MBR_ENTRIES];
    memset(tmp,0,sizeof(tmp));
    uint32_t kept=0u;
    uint32_t has_protective=0u;
    for(uint32_t i=0;i<AMNI_PARTTAB_MBR_ENTRIES;i++){
        const uint8_t* e=pt+i*16u;
        uint8_t status=e[0];
        uint8_t type=e[4];
        uint32_t start=rd32le(e+8);
        uint32_t count=rd32le(e+12);
        if(type==0u||count==0u)continue;
        if(type==0xEEu)has_protective=1u;
        uint64_t end=(uint64_t)start+count-1u;
        if(ctx->disk_lba_count&&end>=ctx->disk_lba_count){ctx->rejected_oob++;continue;}
        tmp[kept].in_use=1u;
        tmp[kept].type_id=type;
        tmp[kept].start_lba=start;
        tmp[kept].end_lba=end;
        tmp[kept].bootable=(status&0x80u)?1u:0u;
        kept++;
    }
    for(uint32_t i=0;i<kept;i++)for(uint32_t j=i+1;j<kept;j++)if(overlaps(&tmp[i],&tmp[j])){ctx->rejected_overlap++;return 0;}
    if(ctx->scheme==AMNI_PARTTAB_SCHEME_GPT&&has_protective){ctx->scheme=AMNI_PARTTAB_SCHEME_HYBRID;return 1;}
    for(uint32_t i=0;i<kept;i++)ctx->parts[i]=tmp[i];
    ctx->part_count=kept;
    ctx->scheme=AMNI_PARTTAB_SCHEME_MBR;
    ctx->parsed_count++;
    return 1;
}
int amni_parttab_parse_gpt(amni_parttab_ctx_t* ctx, const uint8_t h[512], const uint8_t* entries, uint32_t entries_len){
    if(!ctx||!h||!entries)return 0;
    static const char sig[8]={'E','F','I',' ','P','A','R','T'};
    for(uint32_t i=0;i<8;i++)if(h[i]!=(uint8_t)sig[i]){ctx->rejected_signature++;return 0;}
    uint32_t num_entries=rd32le(h+80);
    uint32_t entry_size=rd32le(h+84);
    if(entry_size!=AMNI_PARTTAB_GPT_ENTRY_BYTES){ctx->rejected_signature++;return 0;}
    if(num_entries>AMNI_PARTTAB_GPT_ENTRIES_MAX)num_entries=AMNI_PARTTAB_GPT_ENTRIES_MAX;
    if(num_entries*entry_size>entries_len)return 0;
    amni_part_entry_t tmp[AMNI_PARTTAB_GPT_ENTRIES_MAX];
    memset(tmp,0,sizeof(tmp));
    uint32_t kept=0u;
    for(uint32_t i=0;i<num_entries;i++){
        const uint8_t* e=entries+i*entry_size;
        int zero=1;
        for(uint32_t k=0;k<16;k++)if(e[k]){zero=0;break;}
        if(zero)continue;
        uint64_t start=rd64le(e+32);
        uint64_t end=rd64le(e+40);
        if(end<start){ctx->rejected_oob++;continue;}
        if(ctx->disk_lba_count&&end>=ctx->disk_lba_count){ctx->rejected_oob++;continue;}
        tmp[kept].in_use=1u;
        tmp[kept].start_lba=start;
        tmp[kept].end_lba=end;
        memcpy(tmp[kept].guid,e,16);
        kept++;
    }
    for(uint32_t i=0;i<kept;i++)for(uint32_t j=i+1;j<kept;j++)if(overlaps(&tmp[i],&tmp[j])){ctx->rejected_overlap++;return 0;}
    for(uint32_t i=0;i<kept;i++)ctx->parts[i]=tmp[i];
    ctx->part_count=kept;
    ctx->scheme=AMNI_PARTTAB_SCHEME_GPT;
    ctx->parsed_count++;
    return 1;
}
int amni_parttab_is_hybrid(const amni_parttab_ctx_t* ctx){return ctx&&ctx->scheme==AMNI_PARTTAB_SCHEME_HYBRID;}
uint32_t amni_parttab_count(const amni_parttab_ctx_t* ctx){return ctx?ctx->part_count:0u;}
const amni_part_entry_t* amni_parttab_get(const amni_parttab_ctx_t* ctx, uint32_t index){
    if(!ctx||index>=ctx->part_count)return 0;
    return &ctx->parts[index];
}
