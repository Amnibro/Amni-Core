#include <string.h>
#include "amni_core/kthread.h"
static void copy_name(char* dst, const char* src){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<AMNI_KTHREAD_NAME_MAX-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
void amni_kthread_init(amni_kthread_sched_t* s){
    if(!s)return;
    memset(s,0,sizeof(*s));
    s->next_id=1u;
}
amni_kthread_t* amni_kthread_find(amni_kthread_sched_t* s, uint32_t id){
    if(!s||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_KTHREAD_MAX;i++)if(s->threads[i].in_use&&s->threads[i].id==id)return &s->threads[i];
    return 0;
}
uint32_t amni_kthread_spawn(amni_kthread_sched_t* s, const char* name, amni_kthread_fn fn, void* arg, uint32_t prio){
    if(!s||!fn||prio>AMNI_KTHREAD_PRIO_HIGH)return 0u;
    for(uint32_t i=0;i<AMNI_KTHREAD_MAX;i++){
        if(s->threads[i].in_use)continue;
        amni_kthread_t* t=&s->threads[i];
        memset(t,0,sizeof(*t));
        t->id=s->next_id++;
        t->in_use=1u;
        t->state=AMNI_KTHREAD_STATE_READY;
        t->prio=prio;
        t->entry=fn;
        t->arg=arg;
        copy_name(t->name,name);
        return t->id;
    }
    return 0u;
}
int amni_kthread_sleep(amni_kthread_sched_t* s, uint32_t id, uint64_t ms){
    amni_kthread_t* t=amni_kthread_find(s,id);
    if(!t||t->state==AMNI_KTHREAD_STATE_EXITED)return 0;
    t->state=AMNI_KTHREAD_STATE_SLEEPING;
    t->wake_at_ms=s->now_ms+ms;
    return 1;
}
int amni_kthread_wake(amni_kthread_sched_t* s, uint32_t id){
    amni_kthread_t* t=amni_kthread_find(s,id);
    if(!t||t->state==AMNI_KTHREAD_STATE_EXITED)return 0;
    t->state=AMNI_KTHREAD_STATE_READY;
    t->wake_at_ms=0u;
    return 1;
}
int amni_kthread_exit(amni_kthread_sched_t* s, uint32_t id, int result){
    amni_kthread_t* t=amni_kthread_find(s,id);
    if(!t)return 0;
    t->state=AMNI_KTHREAD_STATE_EXITED;
    t->last_result=result;
    if(s->current==t->id)s->current=0u;
    return 1;
}
void amni_kthread_advance(amni_kthread_sched_t* s, uint64_t delta_ms){
    if(!s)return;
    s->now_ms+=delta_ms;
    for(uint32_t i=0;i<AMNI_KTHREAD_MAX;i++){
        amni_kthread_t* t=&s->threads[i];
        if(t->in_use&&t->state==AMNI_KTHREAD_STATE_SLEEPING&&t->wake_at_ms<=s->now_ms){
            t->state=AMNI_KTHREAD_STATE_READY;
            t->wake_at_ms=0u;
        }
    }
}
static amni_kthread_t* pick(amni_kthread_sched_t* s){
    amni_kthread_t* best=0;
    uint32_t best_prio=0u;
    uint64_t best_runs=~0ull;
    for(uint32_t i=0;i<AMNI_KTHREAD_MAX;i++){
        amni_kthread_t* t=&s->threads[i];
        if(!t->in_use||t->state!=AMNI_KTHREAD_STATE_READY)continue;
        if(!best||t->prio>best_prio||(t->prio==best_prio&&t->runs<best_runs)){
            best=t;
            best_prio=t->prio;
            best_runs=t->runs;
        }
    }
    return best;
}
int amni_kthread_run_one(amni_kthread_sched_t* s){
    if(!s)return 0;
    amni_kthread_t* t=pick(s);
    if(!t){s->idle_ticks++;s->current=0u;return 0;}
    s->current=t->id;
    t->state=AMNI_KTHREAD_STATE_RUNNING;
    s->switches++;
    int rc=t->entry(t->arg);
    t->runs++;
    t->yields++;
    if(t->state==AMNI_KTHREAD_STATE_RUNNING)t->state=AMNI_KTHREAD_STATE_READY;
    t->last_result=rc;
    s->current=0u;
    return 1;
}
uint32_t amni_kthread_ready_count(const amni_kthread_sched_t* s){
    if(!s)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_KTHREAD_MAX;i++)if(s->threads[i].in_use&&s->threads[i].state==AMNI_KTHREAD_STATE_READY)n++;
    return n;
}
