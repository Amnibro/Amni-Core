#include <string.h>
#include "amni_core/widget.h"
static void copy_text(char* dst, const char* src){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<AMNI_WIDGET_TEXT_MAX-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
static int point_in(amni_rect_t r, int32_t x, int32_t y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
static uint32_t default_flags(uint32_t kind){
    uint32_t f=AMNI_WIDGET_FLAG_VISIBLE|AMNI_WIDGET_FLAG_ENABLED;
    if(kind==AMNI_WIDGET_KIND_BUTTON||kind==AMNI_WIDGET_KIND_TEXTFIELD||kind==AMNI_WIDGET_KIND_CHECKBOX||kind==AMNI_WIDGET_KIND_MENU)f|=AMNI_WIDGET_FLAG_FOCUSABLE;
    return f;
}
void amni_widget_ctx_init(amni_widget_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_widget_create(amni_widget_ctx_t* ctx, uint32_t parent_wid, uint32_t kind, amni_rect_t rect, const char* text){
    if(!ctx||kind==0u||kind>AMNI_WIDGET_KIND_MENU)return 0u;
    for(uint32_t i=0;i<AMNI_WIDGET_MAX;i++){
        if(ctx->widgets[i].in_use)continue;
        amni_widget_t* w=&ctx->widgets[i];
        memset(w,0,sizeof(*w));
        w->id=ctx->next_id++;
        w->in_use=1u;
        w->kind=kind;
        w->flags=default_flags(kind);
        w->parent_wid=parent_wid;
        w->rect=rect;
        copy_text(w->text,text);
        ctx->widget_count++;
        return w->id;
    }
    return 0u;
}
amni_widget_t* amni_widget_find(amni_widget_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_WIDGET_MAX;i++)if(ctx->widgets[i].in_use&&ctx->widgets[i].id==id)return &ctx->widgets[i];
    return 0;
}
int amni_widget_destroy(amni_widget_ctx_t* ctx, uint32_t id){
    amni_widget_t* w=amni_widget_find(ctx,id);
    if(!w)return 0;
    w->in_use=0u;
    if(ctx->widget_count>0u)ctx->widget_count--;
    if(ctx->focused_id==id)ctx->focused_id=0u;
    if(ctx->hover_id==id)ctx->hover_id=0u;
    return 1;
}
int amni_widget_set_text(amni_widget_ctx_t* ctx, uint32_t id, const char* text){
    amni_widget_t* w=amni_widget_find(ctx,id);
    if(!w)return 0;
    copy_text(w->text,text);
    w->cursor=0u;
    return 1;
}
int amni_widget_set_flag(amni_widget_ctx_t* ctx, uint32_t id, uint32_t flag, int on){
    amni_widget_t* w=amni_widget_find(ctx,id);
    if(!w)return 0;
    w->flags=on?(w->flags|flag):(w->flags&~flag);
    return 1;
}
int amni_widget_focus(amni_widget_ctx_t* ctx, uint32_t id){
    amni_widget_t* w=amni_widget_find(ctx,id);
    if(!w||(w->flags&AMNI_WIDGET_FLAG_FOCUSABLE)==0u||(w->flags&AMNI_WIDGET_FLAG_ENABLED)==0u)return 0;
    ctx->focused_id=id;
    w->event_count++;
    return 1;
}
uint32_t amni_widget_focus_next(amni_widget_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t start=0u;
    for(uint32_t i=0;i<AMNI_WIDGET_MAX;i++)if(ctx->widgets[i].in_use&&ctx->widgets[i].id==ctx->focused_id){start=i+1u;break;}
    for(uint32_t k=0;k<AMNI_WIDGET_MAX;k++){
        uint32_t i=(start+k)%AMNI_WIDGET_MAX;
        amni_widget_t* w=&ctx->widgets[i];
        if(!w->in_use)continue;
        if((w->flags&AMNI_WIDGET_FLAG_FOCUSABLE)==0u||(w->flags&AMNI_WIDGET_FLAG_ENABLED)==0u||(w->flags&AMNI_WIDGET_FLAG_VISIBLE)==0u)continue;
        if(w->id==ctx->focused_id)continue;
        ctx->focused_id=w->id;
        return w->id;
    }
    return ctx->focused_id;
}
uint32_t amni_widget_hit_test(amni_widget_ctx_t* ctx, uint32_t parent_wid, int32_t x, int32_t y){
    if(!ctx)return 0u;
    for(uint32_t i=0;i<AMNI_WIDGET_MAX;i++){
        amni_widget_t* w=&ctx->widgets[i];
        if(!w->in_use||w->parent_wid!=parent_wid||(w->flags&AMNI_WIDGET_FLAG_VISIBLE)==0u)continue;
        if(point_in(w->rect,x,y))return w->id;
    }
    return 0u;
}
uint32_t amni_widget_handle_mouse(amni_widget_ctx_t* ctx, uint32_t parent_wid, int32_t x, int32_t y, int down){
    if(!ctx)return AMNI_WIDGET_EVENT_NONE;
    uint32_t id=amni_widget_hit_test(ctx,parent_wid,x,y);
    amni_widget_t* w=amni_widget_find(ctx,id);
    if(ctx->hover_id&&ctx->hover_id!=id){
        amni_widget_t* h=amni_widget_find(ctx,ctx->hover_id);
        if(h)h->flags&=~AMNI_WIDGET_FLAG_HOVER;
    }
    ctx->hover_id=id;
    if(!w||(w->flags&AMNI_WIDGET_FLAG_ENABLED)==0u)return AMNI_WIDGET_EVENT_NONE;
    w->flags|=AMNI_WIDGET_FLAG_HOVER;
    if(!down){
        if(w->flags&AMNI_WIDGET_FLAG_PRESSED){
            w->flags&=~AMNI_WIDGET_FLAG_PRESSED;
            if(w->kind==AMNI_WIDGET_KIND_CHECKBOX){w->flags^=AMNI_WIDGET_FLAG_CHECKED;ctx->changes++;w->event_count++;return AMNI_WIDGET_EVENT_CHANGE;}
            ctx->clicks++;
            w->event_count++;
            return AMNI_WIDGET_EVENT_CLICK;
        }
        return AMNI_WIDGET_EVENT_NONE;
    }
    w->flags|=AMNI_WIDGET_FLAG_PRESSED;
    if(w->flags&AMNI_WIDGET_FLAG_FOCUSABLE){ctx->focused_id=id;w->event_count++;return AMNI_WIDGET_EVENT_FOCUS;}
    return AMNI_WIDGET_EVENT_NONE;
}
uint32_t amni_widget_handle_key(amni_widget_ctx_t* ctx, uint32_t key, uint32_t codepoint){
    if(!ctx||!ctx->focused_id)return AMNI_WIDGET_EVENT_NONE;
    amni_widget_t* w=amni_widget_find(ctx,ctx->focused_id);
    if(!w||(w->flags&AMNI_WIDGET_FLAG_ENABLED)==0u)return AMNI_WIDGET_EVENT_NONE;
    if(w->kind==AMNI_WIDGET_KIND_TEXTFIELD){
        if(key==0x08u&&w->cursor>0u){w->cursor--;w->text[w->cursor]='\0';ctx->changes++;w->event_count++;return AMNI_WIDGET_EVENT_CHANGE;}
        if(codepoint>=0x20u&&codepoint<0x7Fu&&w->cursor<AMNI_WIDGET_TEXT_MAX-1u){
            w->text[w->cursor++]=(char)codepoint;
            w->text[w->cursor]='\0';
            ctx->changes++;
            w->event_count++;
            return AMNI_WIDGET_EVENT_CHANGE;
        }
    }
    if(key==0x0Du||key==0x20u){
        if(w->kind==AMNI_WIDGET_KIND_BUTTON){ctx->clicks++;w->event_count++;return AMNI_WIDGET_EVENT_CLICK;}
        if(w->kind==AMNI_WIDGET_KIND_CHECKBOX){w->flags^=AMNI_WIDGET_FLAG_CHECKED;ctx->changes++;w->event_count++;return AMNI_WIDGET_EVENT_CHANGE;}
    }
    return AMNI_WIDGET_EVENT_NONE;
}
