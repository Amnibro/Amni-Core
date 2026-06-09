#include <string.h>
#include "amni_core/usb_hotplug.h"
static int is_whitelisted(const amni_usb_hotplug_ctx_t* ctx, uint16_t vid, uint16_t pid){
    for(uint32_t i=0;i<AMNI_USB_HOTPLUG_WHITELIST_MAX;i++){
        const amni_usb_hotplug_allow_t* a=&ctx->allow[i];
        if(a->in_use&&a->vid==vid&&a->pid==pid)return 1;
    }
    return 0;
}
static int rate_check(amni_usb_hotplug_ctx_t* ctx){
    if(ctx->now_ms-ctx->window_start_ms>=1000ull){ctx->window_start_ms=ctx->now_ms;ctx->events_in_window=0u;}
    if(ctx->events_in_window>=AMNI_USB_HOTPLUG_RATE_LIMIT){ctx->dropped_rate++;return 0;}
    ctx->events_in_window++;
    return 1;
}
static void dispatch(amni_usb_hotplug_ctx_t* ctx, const amni_usb_hotplug_event_t* evt){
    for(uint32_t i=0;i<AMNI_USB_HOTPLUG_HANDLERS_MAX;i++){
        amni_usb_hotplug_handler_t* h=&ctx->handlers[i];
        if(!h->in_use||!h->fn)continue;
        if(h->dev_class!=0xFFu&&h->dev_class!=evt->dev_class)continue;
        h->fn(evt,h->priv);
        h->deliveries++;
        ctx->dispatches++;
    }
}
static uint32_t push_event(amni_usb_hotplug_ctx_t* ctx, uint32_t kind, uint32_t device_id, uint16_t vid, uint16_t pid, uint8_t cls, uint8_t sub, uint8_t proto){
    amni_usb_hotplug_event_t* e=&ctx->events[ctx->head];
    memset(e,0,sizeof(*e));
    e->kind=kind;
    e->device_id=device_id;
    e->vid=vid;
    e->pid=pid;
    e->dev_class=cls;
    e->dev_subclass=sub;
    e->dev_protocol=proto;
    e->timestamp_ms=ctx->now_ms;
    e->in_use=1u;
    ctx->head=(ctx->head+1u)%AMNI_USB_HOTPLUG_EVENTS_MAX;
    if(ctx->count<AMNI_USB_HOTPLUG_EVENTS_MAX)ctx->count++;
    dispatch(ctx,e);
    return device_id;
}
void amni_usb_hotplug_init(amni_usb_hotplug_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_device_id=1u;
}
int amni_usb_hotplug_allow(amni_usb_hotplug_ctx_t* ctx, uint16_t vid, uint16_t pid){
    if(!ctx)return 0;
    for(uint32_t i=0;i<AMNI_USB_HOTPLUG_WHITELIST_MAX;i++){
        if(!ctx->allow[i].in_use){
            ctx->allow[i].vid=vid;
            ctx->allow[i].pid=pid;
            ctx->allow[i].in_use=1u;
            return 1;
        }
    }
    return 0;
}
int amni_usb_hotplug_register(amni_usb_hotplug_ctx_t* ctx, uint8_t dev_class, amni_usb_hotplug_fn fn, void* priv){
    if(!ctx||!fn)return 0;
    for(uint32_t i=0;i<AMNI_USB_HOTPLUG_HANDLERS_MAX;i++){
        if(!ctx->handlers[i].in_use){
            ctx->handlers[i].in_use=1u;
            ctx->handlers[i].dev_class=dev_class;
            ctx->handlers[i].fn=fn;
            ctx->handlers[i].priv=priv;
            return 1;
        }
    }
    return 0;
}
uint32_t amni_usb_hotplug_arrived(amni_usb_hotplug_ctx_t* ctx, uint16_t vid, uint16_t pid, uint8_t cls, uint8_t sub, uint8_t proto){
    if(!ctx)return 0u;
    if(!rate_check(ctx))return 0u;
    if(cls==AMNI_USB_CLASS_VENDOR&&!is_whitelisted(ctx,vid,pid)){ctx->rejected_vendor_class++;return 0u;}
    uint32_t id=ctx->next_device_id++;
    ctx->total_arrived++;
    return push_event(ctx,AMNI_USB_HOTPLUG_ARRIVED,id,vid,pid,cls,sub,proto);
}
int amni_usb_hotplug_left(amni_usb_hotplug_ctx_t* ctx, uint32_t device_id){
    if(!ctx||device_id==0u)return 0;
    if(!rate_check(ctx))return 0;
    ctx->total_left++;
    push_event(ctx,AMNI_USB_HOTPLUG_LEFT,device_id,0u,0u,0u,0u,0u);
    return 1;
}
int amni_usb_hotplug_error(amni_usb_hotplug_ctx_t* ctx, uint32_t device_id){
    if(!ctx||device_id==0u)return 0;
    if(!rate_check(ctx))return 0;
    ctx->total_errors++;
    push_event(ctx,AMNI_USB_HOTPLUG_ERROR,device_id,0u,0u,0u,0u,0u);
    return 1;
}
uint32_t amni_usb_hotplug_pending(const amni_usb_hotplug_ctx_t* ctx){return ctx?ctx->count:0u;}
void amni_usb_hotplug_advance(amni_usb_hotplug_ctx_t* ctx, uint64_t delta_ms){if(ctx)ctx->now_ms+=delta_ms;}
