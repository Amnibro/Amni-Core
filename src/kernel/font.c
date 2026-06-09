#include <string.h>
#include "amni_core/font.h"
static void copy_name(char* dst, const char* src){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<AMNI_FONT_NAME_MAX-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
static int name_eq(const char* a, const char* b){
    uint32_t i=0u;
    for(;a[i]&&b[i]&&a[i]==b[i];i++);
    return a[i]==b[i];
}
void amni_font_ctx_init(amni_font_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_font_register(amni_font_ctx_t* ctx, const char* name, uint32_t base_size, uint32_t line_height, amni_font_render_fn render, void* priv){
    if(!ctx||!name||!name[0]||!render||ctx->font_count>=AMNI_FONT_MAX)return 0u;
    for(uint32_t i=0;i<AMNI_FONT_MAX;i++){
        if(ctx->fonts[i].in_use)continue;
        amni_font_t* f=&ctx->fonts[i];
        memset(f,0,sizeof(*f));
        f->id=ctx->next_id++;
        f->in_use=1u;
        f->base_size=base_size?base_size:12u;
        f->line_height=line_height?line_height:(f->base_size+4u);
        f->render=render;
        f->priv=priv;
        copy_name(f->name,name);
        ctx->font_count++;
        return f->id;
    }
    return 0u;
}
amni_font_t* amni_font_find(amni_font_ctx_t* ctx, uint32_t font_id){
    if(!ctx||font_id==0u)return 0;
    for(uint32_t i=0;i<AMNI_FONT_MAX;i++)if(ctx->fonts[i].in_use&&ctx->fonts[i].id==font_id)return &ctx->fonts[i];
    return 0;
}
amni_font_t* amni_font_find_name(amni_font_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_FONT_MAX;i++)if(ctx->fonts[i].in_use&&name_eq(ctx->fonts[i].name,name))return &ctx->fonts[i];
    return 0;
}
amni_font_glyph_t* amni_font_get_glyph(amni_font_ctx_t* ctx, uint32_t font_id, uint32_t codepoint, uint32_t size_px){
    if(!ctx)return 0;
    amni_font_t* f=amni_font_find(ctx,font_id);
    if(!f)return 0;
    if(size_px==0u)size_px=f->base_size;
    ctx->lru_seq++;
    for(uint32_t i=0;i<AMNI_FONT_CACHE_SLOTS;i++){
        amni_font_glyph_t* g=&ctx->cache[i];
        if(g->in_use&&g->font_id==font_id&&g->codepoint==codepoint&&g->size_px==size_px){
            g->last_used_seq=ctx->lru_seq;
            ctx->hits++;
            return g;
        }
    }
    ctx->misses++;
    uint32_t victim=0u;
    uint64_t oldest=~(uint64_t)0;
    int found_free=0;
    for(uint32_t i=0;i<AMNI_FONT_CACHE_SLOTS;i++){
        if(!ctx->cache[i].in_use){victim=i;found_free=1;break;}
        if(ctx->cache[i].last_used_seq<oldest){oldest=ctx->cache[i].last_used_seq;victim=i;}
    }
    if(!found_free)ctx->evictions++;
    amni_font_glyph_t* g=&ctx->cache[victim];
    memset(g,0,sizeof(*g));
    g->font_id=font_id;
    g->codepoint=codepoint;
    g->size_px=size_px;
    if(f->render(codepoint,size_px,g,f->priv)!=0){
        ctx->render_fails++;
        g->in_use=0u;
        return 0;
    }
    g->in_use=1u;
    g->last_used_seq=ctx->lru_seq;
    return g;
}
int amni_font_text_extent(amni_font_ctx_t* ctx, uint32_t font_id, uint32_t size_px, const uint32_t* codepoints, uint32_t n, uint32_t* out_w, uint32_t* out_h){
    if(out_w)*out_w=0u;
    if(out_h)*out_h=0u;
    if(!ctx||!codepoints)return 0;
    amni_font_t* f=amni_font_find(ctx,font_id);
    if(!f)return 0;
    uint32_t total_w=0u;
    uint32_t max_h=0u;
    for(uint32_t i=0;i<n;i++){
        amni_font_glyph_t* g=amni_font_get_glyph(ctx,font_id,codepoints[i],size_px);
        if(!g)continue;
        total_w+=g->advance_px;
        if(g->h>max_h)max_h=g->h;
    }
    if(out_w)*out_w=total_w;
    if(out_h)*out_h=max_h?max_h:(size_px?size_px:f->base_size);
    return 1;
}
void amni_font_cache_clear(amni_font_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx->cache,0,sizeof(ctx->cache));
    ctx->hits=0u;
    ctx->misses=0u;
    ctx->evictions=0u;
    ctx->render_fails=0u;
}
