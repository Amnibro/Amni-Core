#include <string.h>
#include "amni_core/wm.h"
#define TITLE_BAR_H 24
#define CLOSE_BTN_W 20
#define RESIZE_GRIP 12
static void copy_title(char* dst, const char* src){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<AMNI_WM_TITLE_MAX-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
static int point_in(amni_rect_t r, int32_t x, int32_t y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
void amni_wm_init(amni_wm_t* wm, int32_t screen_w, int32_t screen_h){
    if(!wm)return;
    memset(wm,0,sizeof(*wm));
    wm->next_wid=1u;
    wm->next_z=1u;
    wm->screen_w=screen_w>0?screen_w:1920;
    wm->screen_h=screen_h>0?screen_h:1080;
}
amni_wm_window_t* amni_wm_find(amni_wm_t* wm, uint32_t wid){
    if(!wm||wid==0u)return 0;
    for(uint32_t i=0;i<AMNI_WM_MAX_WINDOWS;i++)if(wm->windows[i].in_use&&wm->windows[i].wid==wid)return &wm->windows[i];
    return 0;
}
uint32_t amni_wm_create(amni_wm_t* wm, const char* title, amni_rect_t rect, uint32_t flags, uint32_t owner_pid){
    if(!wm||rect.w<=0||rect.h<=0)return 0u;
    for(uint32_t i=0;i<AMNI_WM_MAX_WINDOWS;i++){
        if(wm->windows[i].in_use)continue;
        amni_wm_window_t* w=&wm->windows[i];
        memset(w,0,sizeof(*w));
        w->wid=wm->next_wid++;
        w->in_use=1u;
        w->flags=flags|AMNI_WM_FLAG_VISIBLE;
        w->owner_pid=owner_pid;
        w->rect=rect;
        w->saved_rect=rect;
        w->z=wm->next_z++;
        copy_title(w->title,title);
        wm->window_count++;
        if(flags&AMNI_WM_FLAG_FOCUSABLE)wm->focused_wid=w->wid;
        return w->wid;
    }
    return 0u;
}
int amni_wm_destroy(amni_wm_t* wm, uint32_t wid){
    amni_wm_window_t* w=amni_wm_find(wm,wid);
    if(!w)return 0;
    w->in_use=0u;
    if(wm->window_count>0u)wm->window_count--;
    if(wm->focused_wid==wid)wm->focused_wid=amni_wm_top_visible(wm);
    if(wm->dragging_wid==wid)wm->dragging_wid=0u;
    if(wm->resizing_wid==wid)wm->resizing_wid=0u;
    return 1;
}
int amni_wm_raise(amni_wm_t* wm, uint32_t wid){
    amni_wm_window_t* w=amni_wm_find(wm,wid);
    if(!w)return 0;
    w->z=wm->next_z++;
    return 1;
}
int amni_wm_focus(amni_wm_t* wm, uint32_t wid){
    amni_wm_window_t* w=amni_wm_find(wm,wid);
    if(!w||(w->flags&AMNI_WM_FLAG_FOCUSABLE)==0u)return 0;
    wm->focused_wid=wid;
    amni_wm_raise(wm,wid);
    return 1;
}
int amni_wm_move(amni_wm_t* wm, uint32_t wid, int32_t x, int32_t y){
    amni_wm_window_t* w=amni_wm_find(wm,wid);
    if(!w)return 0;
    if(x>wm->screen_w-w->rect.w)x=wm->screen_w-w->rect.w;
    if(y>wm->screen_h-w->rect.h)y=wm->screen_h-w->rect.h;
    if(x<0)x=0;
    if(y<0)y=0;
    w->rect.x=x;
    w->rect.y=y;
    return 1;
}
int amni_wm_resize(amni_wm_t* wm, uint32_t wid, int32_t w, int32_t h){
    amni_wm_window_t* win=amni_wm_find(wm,wid);
    if(!win||(win->flags&AMNI_WM_FLAG_RESIZABLE)==0u)return 0;
    if(w<64)w=64;
    if(h<48)h=48;
    if(win->rect.x+w>wm->screen_w)w=wm->screen_w-win->rect.x;
    if(win->rect.y+h>wm->screen_h)h=wm->screen_h-win->rect.y;
    win->rect.w=w;
    win->rect.h=h;
    return 1;
}
int amni_wm_set_flag(amni_wm_t* wm, uint32_t wid, uint32_t flag, int on){
    amni_wm_window_t* w=amni_wm_find(wm,wid);
    if(!w)return 0;
    if(flag==AMNI_WM_FLAG_MAXIMIZED&&on){
        w->saved_rect=w->rect;
        w->rect.x=0;w->rect.y=0;w->rect.w=wm->screen_w;w->rect.h=wm->screen_h;
        w->flags|=AMNI_WM_FLAG_MAXIMIZED;
    }else if(flag==AMNI_WM_FLAG_MAXIMIZED&&!on){
        w->rect=w->saved_rect;
        w->flags&=~AMNI_WM_FLAG_MAXIMIZED;
    }else{
        w->flags=on?(w->flags|flag):(w->flags&~flag);
    }
    return 1;
}
uint32_t amni_wm_top_visible(amni_wm_t* wm){
    if(!wm)return 0u;
    uint32_t best_z=0u;
    uint32_t best=0u;
    for(uint32_t i=0;i<AMNI_WM_MAX_WINDOWS;i++){
        amni_wm_window_t* w=&wm->windows[i];
        if(w->in_use&&(w->flags&AMNI_WM_FLAG_VISIBLE)&&!(w->flags&AMNI_WM_FLAG_MINIMIZED)&&w->z>best_z){
            best_z=w->z;best=w->wid;
        }
    }
    return best;
}
uint32_t amni_wm_hit_test(amni_wm_t* wm, int32_t x, int32_t y, uint32_t* out_part){
    if(out_part)*out_part=AMNI_WM_HIT_NONE;
    if(!wm)return 0u;
    uint32_t best_z=0u;
    uint32_t best=0u;
    uint32_t part=AMNI_WM_HIT_NONE;
    for(uint32_t i=0;i<AMNI_WM_MAX_WINDOWS;i++){
        amni_wm_window_t* w=&wm->windows[i];
        if(!w->in_use||!(w->flags&AMNI_WM_FLAG_VISIBLE)||(w->flags&AMNI_WM_FLAG_MINIMIZED))continue;
        amni_rect_t outer=w->rect;
        if(w->flags&AMNI_WM_FLAG_DECORATED){outer.y-=TITLE_BAR_H;outer.h+=TITLE_BAR_H;}
        if(!point_in(outer,x,y))continue;
        if(w->z<=best_z)continue;
        best_z=w->z;
        best=w->wid;
        if(w->flags&AMNI_WM_FLAG_DECORATED&&y<w->rect.y){
            amni_rect_t close={w->rect.x+w->rect.w-CLOSE_BTN_W,w->rect.y-TITLE_BAR_H,CLOSE_BTN_W,TITLE_BAR_H};
            part=point_in(close,x,y)?AMNI_WM_HIT_CLOSE:AMNI_WM_HIT_TITLE;
        }else{
            amni_rect_t br={w->rect.x+w->rect.w-RESIZE_GRIP,w->rect.y+w->rect.h-RESIZE_GRIP,RESIZE_GRIP,RESIZE_GRIP};
            part=(point_in(br,x,y)&&(w->flags&AMNI_WM_FLAG_RESIZABLE))?AMNI_WM_HIT_RESIZE_BR:AMNI_WM_HIT_CLIENT;
        }
    }
    if(out_part)*out_part=part;
    return best;
}
int amni_wm_dispatch(amni_wm_t* wm, const amni_wm_event_t* ev){
    if(!wm||!ev)return 0;
    wm->events_dispatched++;
    if(ev->kind==AMNI_WM_EVENT_MOUSE_MOVE){
        wm->mouse_x=ev->x;
        wm->mouse_y=ev->y;
        if(wm->dragging_wid){
            amni_wm_window_t* w=amni_wm_find(wm,wm->dragging_wid);
            if(w)amni_wm_move(wm,w->wid,ev->x-wm->drag_offset_x,ev->y-wm->drag_offset_y);
        }else if(wm->resizing_wid){
            amni_wm_window_t* w=amni_wm_find(wm,wm->resizing_wid);
            if(w)amni_wm_resize(wm,w->wid,ev->x-w->rect.x,ev->y-w->rect.y);
        }
        return 1;
    }
    if(ev->kind==AMNI_WM_EVENT_MOUSE_DOWN){
        uint32_t part=0u;
        uint32_t wid=amni_wm_hit_test(wm,ev->x,ev->y,&part);
        if(!wid)return 0;
        amni_wm_window_t* w=amni_wm_find(wm,wid);
        if(!w)return 0;
        amni_wm_focus(wm,wid);
        w->event_count++;
        if(part==AMNI_WM_HIT_CLOSE)return 1;
        if(part==AMNI_WM_HIT_TITLE){wm->dragging_wid=wid;wm->drag_offset_x=ev->x-w->rect.x;wm->drag_offset_y=ev->y-w->rect.y;}
        else if(part==AMNI_WM_HIT_RESIZE_BR)wm->resizing_wid=wid;
        return 1;
    }
    if(ev->kind==AMNI_WM_EVENT_MOUSE_UP){
        wm->dragging_wid=0u;
        wm->resizing_wid=0u;
        return 1;
    }
    if(ev->kind==AMNI_WM_EVENT_KEY_DOWN||ev->kind==AMNI_WM_EVENT_KEY_UP){
        amni_wm_window_t* w=amni_wm_find(wm,wm->focused_wid);
        if(!w)return 0;
        w->event_count++;
        return 1;
    }
    return 0;
}
