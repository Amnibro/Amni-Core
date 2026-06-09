#include <string.h>
#include "amni_core/kafka.h"
static void amni_kafka_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_kafka_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_kafka_init(amni_kafka_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
static int amni_kafka_find(const amni_kafka_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_KAFKA_TOPIC_MAX;i++)if(ctx->topics[i].in_use&&amni_kafka_eq(ctx->topics[i].name,name))return (int)i;
    return -1;
}
int amni_kafka_create_topic(amni_kafka_ctx_t* ctx, const char* name, uint32_t partitions){
    if(!ctx||!name||!name[0]||partitions==0u||partitions>AMNI_KAFKA_PART_PER_TOPIC)return 0;
    if(amni_kafka_find(ctx,name)>=0){ctx->rejected_dup_topic++;return 0;}
    for(uint32_t i=0;i<AMNI_KAFKA_TOPIC_MAX;i++){
        if(!ctx->topics[i].in_use){
            amni_kafka_topic_t* t=&ctx->topics[i];
            memset(t,0,sizeof(*t));
            t->in_use=1u;t->partitions=partitions;
            amni_kafka_cpy(t->name,name,AMNI_KAFKA_NAME_MAX);
            ctx->topic_creates++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint64_t amni_kafka_produce(amni_kafka_ctx_t* ctx, const char* topic, uint32_t partition){
    if(!ctx||!topic)return 0ull;
    int ti=amni_kafka_find(ctx,topic);
    if(ti<0){ctx->rejected_no_topic++;return 0ull;}
    amni_kafka_topic_t* t=&ctx->topics[ti];
    if(partition>=t->partitions){ctx->rejected_bad_partition++;return 0ull;}
    uint64_t off=t->parts[partition].high_watermark++;
    ctx->produces++;
    return off+1ull;
}
int amni_kafka_fetch(amni_kafka_ctx_t* ctx, const char* topic, uint32_t partition, uint64_t offset){
    if(!ctx||!topic)return 0;
    int ti=amni_kafka_find(ctx,topic);
    if(ti<0){ctx->rejected_no_topic++;return 0;}
    amni_kafka_topic_t* t=&ctx->topics[ti];
    if(partition>=t->partitions){ctx->rejected_bad_partition++;return 0;}
    if(offset>=t->parts[partition].high_watermark){ctx->rejected_offset_past++;return 0;}
    ctx->fetches++;return 1;
}
