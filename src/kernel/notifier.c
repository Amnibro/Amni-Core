#include <string.h>
#include "amni_core/notifier.h"
static void copy_name(char* dst, const char* src){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<AMNI_NOTIFIER_NAME_MAX-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
void amni_notifier_init(amni_notifier_bus_t* b){
    if(!b)return;
    memset(b,0,sizeof(*b));
    b->next_id=1u;
}
static amni_notifier_topic_t* find_topic(amni_notifier_bus_t* b, uint32_t topic_id){
    if(topic_id==0u)return 0;
    for(uint32_t i=0;i<AMNI_NOTIFIER_MAX_TOPICS;i++)if(b->topics[i].in_use&&b->topics[i].id==topic_id)return &b->topics[i];
    return 0;
}
uint32_t amni_notifier_topic_create(amni_notifier_bus_t* b, const char* name){
    if(!b||!name||!name[0])return 0u;
    if(amni_notifier_topic_find(b,name))return 0u;
    for(uint32_t i=0;i<AMNI_NOTIFIER_MAX_TOPICS;i++){
        if(b->topics[i].in_use)continue;
        amni_notifier_topic_t* t=&b->topics[i];
        memset(t,0,sizeof(*t));
        t->id=b->next_id++;
        t->in_use=1u;
        copy_name(t->name,name);
        b->topic_count++;
        return t->id;
    }
    return 0u;
}
uint32_t amni_notifier_topic_find(amni_notifier_bus_t* b, const char* name){
    if(!b||!name)return 0u;
    for(uint32_t i=0;i<AMNI_NOTIFIER_MAX_TOPICS;i++)if(b->topics[i].in_use&&strcmp(b->topics[i].name,name)==0)return b->topics[i].id;
    return 0u;
}
int amni_notifier_subscribe(amni_notifier_bus_t* b, uint32_t topic_id, amni_notifier_fn fn, void* priv, uint32_t priority){
    if(!b||!fn)return 0;
    amni_notifier_topic_t* t=find_topic(b,topic_id);
    if(!t)return 0;
    if(t->sub_count>=AMNI_NOTIFIER_MAX_SUBS_PER_TOPIC)return 0;
    for(uint32_t i=0;i<AMNI_NOTIFIER_MAX_SUBS_PER_TOPIC;i++){
        if(t->subs[i].in_use)continue;
        t->subs[i].in_use=1u;
        t->subs[i].fn=fn;
        t->subs[i].priv=priv;
        t->subs[i].priority=priority;
        t->sub_count++;
        return 1;
    }
    return 0;
}
int amni_notifier_unsubscribe(amni_notifier_bus_t* b, uint32_t topic_id, amni_notifier_fn fn, void* priv){
    amni_notifier_topic_t* t=find_topic(b,topic_id);
    if(!t||!fn)return 0;
    for(uint32_t i=0;i<AMNI_NOTIFIER_MAX_SUBS_PER_TOPIC;i++){
        if(t->subs[i].in_use&&t->subs[i].fn==fn&&t->subs[i].priv==priv){
            memset(&t->subs[i],0,sizeof(t->subs[i]));
            t->sub_count--;
            return 1;
        }
    }
    return 0;
}
uint32_t amni_notifier_publish(amni_notifier_bus_t* b, uint32_t topic_id, const void* data, uint32_t len){
    amni_notifier_topic_t* t=find_topic(b,topic_id);
    if(!t)return 0u;
    t->publishes++;
    b->total_publishes++;
    uint8_t order[AMNI_NOTIFIER_MAX_SUBS_PER_TOPIC];
    uint32_t n=0u;
    for(uint8_t i=0;i<AMNI_NOTIFIER_MAX_SUBS_PER_TOPIC;i++)if(t->subs[i].in_use)order[n++]=i;
    for(uint32_t i=0;i+1u<n;i++){
        for(uint32_t j=i+1u;j<n;j++){
            if(t->subs[order[j]].priority>t->subs[order[i]].priority){
                uint8_t tmp=order[i];order[i]=order[j];order[j]=tmp;
            }
        }
    }
    uint32_t delivered=0u;
    for(uint32_t i=0;i<n;i++){
        amni_notifier_sub_t* s=&t->subs[order[i]];
        s->invocations++;
        int rc=s->fn(topic_id,data,len,s->priv);
        delivered++;
        t->deliveries++;
        b->total_deliveries++;
        if(rc==AMNI_NOTIFIER_STOP){s->stops++;t->stopped++;break;}
    }
    return delivered;
}
uint32_t amni_notifier_publish_named(amni_notifier_bus_t* b, const char* name, const void* data, uint32_t len){
    uint32_t id=amni_notifier_topic_find(b,name);
    return id?amni_notifier_publish(b,id,data,len):0u;
}
