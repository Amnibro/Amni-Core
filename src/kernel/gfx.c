#include"amni_core/gfx.h"
#include"amni_core/font_ui.h"
#include"amni_core/font_mono.h"
uint8_t gFontMode=1;void __chkstk(void){}
static inline uint32_t pk(col_t c){return *(uint32_t*)&c;}
int gGlassMul=100;
static inline int32_t isqrt32(int32_t v){if(v<=0)return 0;int32_t x=v,y=(x+1)/2;while(y<x){x=y;y=(x+v/x)/2;}return x;}
static inline col_t lerp_col(col_t a,col_t b,int32_t t,int32_t max){return (col_t){(uint8_t)(a.b+(b.b-a.b)*t/max),(uint8_t)(a.g+(b.g-a.g)*t/max),(uint8_t)(a.r+(b.r-a.r)*t/max),0xFF};}
col_t gfx_blend(col_t bg,col_t fg,uint8_t alpha){return (col_t){(uint8_t)(bg.b+((fg.b-bg.b)*alpha)/255),(uint8_t)(bg.g+((fg.g-bg.g)*alpha)/255),(uint8_t)(bg.r+((fg.r-bg.r)*alpha)/255),0xFF};}
col_t gTH_accent=COL(112,116,126);col_t gTH_tbA=COL(22,20,26),gTH_tbB=COL(15,14,18);col_t gTH_title=COL(28,25,30);col_t gTH_winbody=COL(15,14,18);col_t gTH_winborder=COL(70,55,48);col_t gTH_taskfg=COL(255,255,255);col_t gTH_glass=COLA(46,48,54,170);uint8_t gTH_id=0;int gTH_custombg=0;int gTH_center=0;int gTB_startX=4,gTB_startW=84,gTB_winX0=94,gTB_winSpace=134,gTB_winW=130;
void gfx_set_theme(int id){gTH_id=(uint8_t)id;gTH_center=0;if(id==1){gTH_accent=COL(0,120,215);gTH_tbA=COL(28,28,34);gTH_tbB=COL(18,18,24);gTH_title=COL(32,34,40);gTH_winbody=COL(20,20,26);gTH_winborder=COL(70,76,90);gTH_taskfg=COL(240,240,245);}else if(id==2){gTH_accent=COL(203,166,247);gTH_tbA=COL(18,18,26);gTH_tbB=COL(12,12,18);gTH_title=COL(32,33,42);gTH_winbody=COL(20,20,30);gTH_winborder=COL(140,115,170);gTH_taskfg=COL(205,214,244);}else{gTH_accent=COL(112,116,126);gTH_tbA=COL(22,20,26);gTH_tbB=COL(15,14,18);gTH_title=COL(28,25,30);gTH_winbody=COL(15,14,18);gTH_winborder=COL(120,134,156);gTH_taskfg=COL(255,255,255);}}
static inline void glass_tint(col_t* p,uint8_t tr,uint8_t tg,uint8_t tb,uint8_t ta){int ia=255-ta;p->b=(uint8_t)((p->b*ia+tb*ta)/255);p->g=(uint8_t)((p->g*ia+tg*ta)/255);p->r=(uint8_t)((p->r*ia+tr*ta)/255);}
static inline col_t gfx_blur_px(gfx_ctx_t*c,int32_t x,int32_t y,int32_t s){int32_t ar=0,ag=0,ab=0,n=0;for(int32_t dy=-1;dy<=1;dy++)for(int32_t dx=-1;dx<=1;dx++){int32_t sx=x+dx*s,sy=y+dy*s;if(sx<0||sy<0||(uint32_t)sx>=c->w||(uint32_t)sy>=c->h)continue;uint32_t v=c->bb[(uint32_t)sy*c->stride+(uint32_t)sx];col_t cc=*(col_t*)&v;ab+=cc.b;ag+=cc.g;ar+=cc.r;n++;}n=n?n:1;return (col_t){(uint8_t)(ab/n),(uint8_t)(ag/n),(uint8_t)(ar/n),0xFF};}
void gfx_glass_panel(gfx_ctx_t*c,int32_t x,int32_t y,int32_t w,int32_t h,int32_t r,col_t tint,uint8_t ta){int32_t blur=c->visual_fx_enabled,sheenH=(h*42/100)+1,te=ta*gGlassMul/100;te=te<8?8:te>250?250:te;for(int32_t j=y;j<y+h;j++)for(int32_t i=x;i<x+w;i++){if(i<0||j<0||(uint32_t)i>=c->w||(uint32_t)j>=c->h)continue;int32_t lx=(i<x+r)?(x+r-i):(i>=x+w-r)?(i-(x+w-1-r)):0;int32_t ly=(j<y+r)?(y+r-j):(j>=y+h-r)?(j-(y+h-1-r)):0;int32_t cov=255;if(lx>0&&ly>0){int32_t dd=isqrt32((lx*lx+ly*ly)*16);cov=(r*4-dd+2)*64;if(cov<=0)continue;if(cov>255)cov=255;}uint32_t idx=(uint32_t)j*c->stride+(uint32_t)i;col_t orig=*(col_t*)&c->bb[idx];col_t p=blur?gfx_blur_px(c,i,j,2):orig;glass_tint(&p,tint.b,tint.g,tint.r,(uint8_t)te);int32_t ft=j-y;ft<sheenH?(void)(p=gfx_blend(p,COL_WHT,(uint8_t)(30*(sheenH-ft)/sheenH))):(void)0;c->bb[idx]=pk(cov>=255?p:gfx_blend(orig,p,(uint8_t)cov));}gfx_rect_round(c,x,y,w,h,r,gfx_blend(tint,COL_WHT,18),RC_ALL);gfx_rect_round(c,x,y,w,h,r,gfx_blend(tint,COL_WHT,52),RC_TOP);r<w/2&&r<h/2?(gfx_fill(c,x+r,y+1,w-2*r,1,gfx_blend(tint,COL_WHT,70)),gfx_fill(c,x+r,y+h-2,w-2*r,1,gfx_blend(tint,COL_BLK,46))):(void)0;}
void gfx_glass_rim(gfx_ctx_t*c,int32_t x,int32_t y,int32_t w,int32_t h,int32_t r,col_t hi){int32_t rr=r>1?r:1;gfx_fill(c,x+rr,y+1,w-2*rr,1,hi);gfx_fill(c,x+1,y+rr,1,h-2*rr,hi);}
void gfx_init(gfx_ctx_t* c,struct efi_gop* gop,struct efi_simple_pointer* ptr,struct efi_boot_services* bs,struct efi_simple_text_input_protocol* in,struct efi_runtime_services* rt){
c->gop=gop;c->ptr=ptr;c->bs=bs;c->in=in;c->rt=rt;
c->w=gop->mode->info->w;c->h=gop->mode->info->h;c->stride=gop->mode->info->stride;
c->fb=(uint32_t*)(uint64_t)gop->mode->fb_base;
c->is_bgr=(gop->mode->info->fmt==PixelBGRX)?1:0;
c->mx=(int32_t)c->w/2;c->my=(int32_t)c->h/2;
c->ml=0;c->mr=0;c->ml_prev=0;c->mr_prev=0;
c->win_cnt=0;c->focus_idx=-1;c->desktop_dirty=1;
c->menu_open=GFX_MENU_NONE;c->ctx_x=0;c->ctx_y=0;
c->hover_icon=-1;c->frame_cnt=0;c->visual_fx_enabled=1;
c->icon_drag=-1;c->icon_drag_ox=0;c->icon_drag_oy=0;
for(int i=0;i<GFX_APP_COUNT;i++){c->icon_x[i]=40;c->icon_y[i]=50+i*GFX_ICON_GRID_H;}
for(int i=0;i<GFX_MAX_WIN;i++)c->z_order[i]=(int8_t)i;
c->wallpaper.d=0;c->wallpaper.w=0;c->wallpaper.h=0;
uint64_t bbsz=(uint64_t)c->stride*c->h*4;
bs->allocate_pool(EfiLoaderData,bbsz,(void**)&c->bb);
for(uint32_t i=0;i<c->stride*c->h;i++)c->bb[i]=0;
c->shadow=0;bs->allocate_pool(EfiLoaderData,bbsz,(void**)&c->shadow);
if(c->shadow)for(uint32_t i=0;i<c->stride*c->h;i++)c->shadow[i]=0xFFFFFFFFu;
{extern uint32_t* gTaskGlassCache;bs->allocate_pool(EfiLoaderData,(uint64_t)c->w*GFX_TASKBAR_H*4,(void**)&gTaskGlassCache);}
gfx_gen_wallpaper(c);
}
void gfx_px(gfx_ctx_t* c,int32_t x,int32_t y,col_t col){
if(x<0||y<0||(uint32_t)x>=c->w||(uint32_t)y>=c->h)return;
c->bb[(uint32_t)y*c->stride+(uint32_t)x]=pk(col);
}
void gfx_fill(gfx_ctx_t* c,int32_t x,int32_t y,int32_t w,int32_t h,col_t col){
int32_t x0=x<0?0:x,y0=y<0?0:y;
int32_t x1=(x+w>(int32_t)c->w)?(int32_t)c->w:x+w;
int32_t y1=(y+h>(int32_t)c->h)?(int32_t)c->h:y+h;
uint32_t p=pk(col);
for(int32_t j=y0;j<y1;j++)
for(int32_t i=x0;i<x1;i++)
c->bb[(uint32_t)j*c->stride+(uint32_t)i]=p;
}
void gfx_rect(gfx_ctx_t* c,int32_t x,int32_t y,int32_t w,int32_t h,col_t col){
gfx_fill(c,x,y,w,1,col);gfx_fill(c,x,y+h-1,w,1,col);
gfx_fill(c,x,y,1,h,col);gfx_fill(c,x+w-1,y,1,h,col);
}
static inline col_t gfx_rd(gfx_ctx_t*c,int32_t x,int32_t y){
if(x<0||y<0||(uint32_t)x>=c->w||(uint32_t)y>=c->h)return COL_BLK;
uint32_t v=c->bb[(uint32_t)y*c->stride+(uint32_t)x];return *(col_t*)&v;
}
void gfx_fill_round(gfx_ctx_t*c,int32_t x,int32_t y,int32_t w,int32_t h,int32_t r,col_t col,uint8_t cm){
if(r<1||w<2||h<2){gfx_fill(c,x,y,w,h,col);return;}
if(r>w/2)r=w/2;if(r>h/2)r=h/2;
gfx_fill(c,x+r,y,w-2*r,h,col);
gfx_fill(c,x,y+r,r,h-2*r,col);
gfx_fill(c,x+w-r,y+r,r,h-2*r,col);
for(int32_t dy=0;dy<r;dy++)for(int32_t dx=0;dx<r;dx++){
int32_t ddx=r-1-dx,ddy=r-1-dy,d2=ddx*ddx+ddy*ddy;
int32_t dd=isqrt32(d2*16),cov=(r*4-dd+2)*64;cov=cov<0?0:cov>255?255:cov;
int32_t px[4][2]={{x+dx,y+dy},{x+w-1-dx,y+dy},{x+dx,y+h-1-dy},{x+w-1-dx,y+h-1-dy}};
for(int k=0;k<4;k++){
if(!(cm&(1<<k))){gfx_px(c,px[k][0],px[k][1],col);continue;}
if(cov<=0)continue;
gfx_px(c,px[k][0],px[k][1],cov>=255?col:gfx_blend(gfx_rd(c,px[k][0],px[k][1]),col,(uint8_t)cov));
}}
}
void gfx_rect_round(gfx_ctx_t*c,int32_t x,int32_t y,int32_t w,int32_t h,int32_t r,col_t col,uint8_t cm){
if(r<1){gfx_rect(c,x,y,w,h,col);return;}
if(r>w/2)r=w/2;if(r>h/2)r=h/2;
gfx_fill(c,x+r,y,w-2*r,1,col);gfx_fill(c,x+r,y+h-1,w-2*r,1,col);
gfx_fill(c,x,y+r,1,h-2*r,col);gfx_fill(c,x+w-1,y+r,1,h-2*r,col);
for(int32_t dy=0;dy<r;dy++)for(int32_t dx=0;dx<r;dx++){
int32_t ddx=r-1-dx,ddy=r-1-dy,d2=ddx*ddx+ddy*ddy;
int32_t dd=isqrt32(d2*16),diff=dd-(r-1)*4;if(diff<0)diff=-diff;int32_t cov=(5-diff)*72;if(cov<=0)continue;if(cov>255)cov=255;
int32_t px[4][2]={{x+dx,y+dy},{x+w-1-dx,y+dy},{x+dx,y+h-1-dy},{x+w-1-dx,y+h-1-dy}};
for(int k=0;k<4;k++)if(cm&(1<<k))gfx_px(c,px[k][0],px[k][1],cov>=255?col:gfx_blend(gfx_rd(c,px[k][0],px[k][1]),col,(uint8_t)cov));
}}
void gfx_grad_v(gfx_ctx_t* c,int32_t x,int32_t y,int32_t w,int32_t h,col_t top,col_t bot){
for(int32_t j=0;j<h;j++){
col_t row=lerp_col(top,bot,j,h>1?h-1:1);
gfx_fill(c,x,y+j,w,1,row);
}
}
void gfx_line(gfx_ctx_t* c,int32_t x0,int32_t y0,int32_t x1,int32_t y1,col_t col){
int32_t dx=x1-x0,dy=y1-y0;
int32_t sx=dx>0?1:-1,sy=dy>0?1:-1;
dx=dx<0?-dx:dx;dy=dy<0?-dy:dy;
int32_t err=dx-dy;
for(;;){
gfx_px(c,x0,y0,col);
if(x0==x1&&y0==y1)break;
int32_t e2=2*err;
if(e2>-dy){err-=dy;x0+=sx;}
if(e2<dx){err+=dx;y0+=sy;}
}
}
uint8_t gFontAA=1;
void gfx_char(gfx_ctx_t* c,int32_t x,int32_t y,char ch,col_t fg,col_t bg,int32_t scale){
int idx=ch-32;
if(idx<0||idx>=95)idx=0;
int32_t use_bg=(bg.a>0)?1:0;
if(gFontMode==1){
/* 8x16 font with edge anti-aliasing */
const uint8_t*g=FONT8X16[idx];
#define GBT(rr,cc) (((rr)>=0&&(rr)<16&&(cc)>=0&&(cc)<8)?((g[rr]&(0x80>>(cc)))?1:0):0)
for(int32_t row=0;row<16;row++)
for(int32_t col_=0;col_<8;col_++){
if(GBT(row,col_)){gfx_px(c,x+col_,y+row,fg);continue;}
if(use_bg)gfx_px(c,x+col_,y+row,bg);
if(gFontAA&&scale==1){
int l=GBT(row,col_-1),r=GBT(row,col_+1),u=GBT(row-1,col_),d=GBT(row+1,col_);
if((l&&u)||(r&&u)||(l&&d)||(r&&d)){
col_t under=use_bg?bg:gfx_rd(c,x+col_,y+row);
gfx_px(c,x+col_,y+row,gfx_blend(under,fg,120));
}
}
}
#undef GBT
}else{
const uint8_t*g=FONT8X8[idx];
for(int32_t row=0;row<8;row++)
for(int32_t col_=0;col_<8;col_++){
uint8_t on=g[row]&(0x80>>col_);
if(on){
for(int32_t sy=0;sy<scale;sy++)
for(int32_t sx=0;sx<scale;sx++)
gfx_px(c,x+col_*scale+sx,y+row*scale+sy,fg);
}else if(use_bg){
for(int32_t sy=0;sy<scale;sy++)
for(int32_t sx=0;sx<scale;sx++)
gfx_px(c,x+col_*scale+sx,y+row*scale+sy,bg);
}
}
}
}
int gfx_font_h(void){return gFontMode?16:8;}
void gfx_str(gfx_ctx_t* c,int32_t x,int32_t y,const char* s,col_t fg,col_t bg,int32_t scale){
int32_t ox=x;int32_t fh=gFontMode?16:8;
while(*s){
if(*s=='\n'){y+=fh*scale+2;x=ox;s++;continue;}
gfx_char(c,x,y,*s,fg,bg,scale);
x+=8*scale;s++;
}
}
int gfx_str_w(const char* s,int32_t scale){
int n=0;while(s[n])n++;
return n*8*scale;
}
int gfx_str_ui_w(const char* s){
int w=0;while(*s){int i=(unsigned char)*s-32;if(i<0||i>=95)i=0;w+=FUI_ADV[i];s++;}return w;
}
int gfx_ui_h(void){return 14;}
int gfx_mono_w(void){return FMONO_ADV[0];}
int gfx_mono_lh(void){return 16;}
void gfx_char_mono(gfx_ctx_t* c,int32_t x,int32_t y,char ch,col_t fg){
int i=(unsigned char)ch-32;if(i<0||i>=95)i=0;
int gw=FMONO_GW[i],gh=FMONO_GH[i];const uint8_t*d=&FMONO_DATA[FMONO_OFF[i]];
int32_t gx=x+(int8_t)FMONO_XOFF[i],gy=y+FMONO_YOFF[i];
for(int row=0;row<gh;row++)for(int col=0;col<gw;col++){
uint8_t cov=d[row*gw+col];
if(cov<10)continue;
int32_t px=gx+col,py=gy+row;
gfx_px(c,px,py,cov>=248?fg:gfx_blend(gfx_rd(c,px,py),fg,cov));
}
}
void gfx_str_ui(gfx_ctx_t* c,int32_t x,int32_t y,const char* s,col_t fg){
while(*s){
int i=(unsigned char)*s-32;if(i<0||i>=95)i=0;
int gw=FUI_GW[i],gh=FUI_GH[i];const uint8_t*d=&FUI_DATA[FUI_OFF[i]];
int32_t gx=x+(int8_t)FUI_XOFF[i],gy=y+FUI_YOFF[i];
for(int row=0;row<gh;row++)for(int col=0;col<gw;col++){
uint8_t cov=d[row*gw+col];
if(cov<10)continue;
int32_t px=gx+col,py=gy+row;
gfx_px(c,px,py,cov>=248?fg:gfx_blend(gfx_rd(c,px,py),fg,cov));
}
x+=FUI_ADV[i];s++;
}
}
int gCursorStyle=0; /* 0 arrow, 1 ubuntu, 2 amni-neon */
static const uint16_t CUR_PTR[16]={
0x8000,0xC000,0xE000,0xF000,0xF800,0xFC00,0xFE00,0xFF00,
0xFF80,0xFFC0,0xFFE0,0xFB00,0xE300,0x4380,0x0180,0x0180};
#define CURBIT(r,col) (((r)>=0&&(r)<16&&(col)>=0&&(col)<16)?((CUR_PTR[r]&(0x8000>>(col)))?1:0):0)
int g_cursor_link=0;
void gfx_cursor(gfx_ctx_t* c){
int32_t mx=c->mx,my=c->my;
col_t fill,outline;
if(gCursorStyle==2){fill=gfx_blend(COL_BLK,gTH_accent,55);outline=gTH_accent;}
else if(gCursorStyle==1){fill=COL(245,245,247);outline=COL(28,28,32);}
else{fill=COL_WHT;outline=COL_BLK;}
if(g_cursor_link){fill=gTH_accent;outline=COL_WHT;}
if(gCursorStyle==2){
int ph=(int)(c->frame_cnt%50);int tri=ph<25?ph:50-ph;int glow=50+tri*6;
for(int r=0;r<16;r++)for(int col=0;col<16;col++){
if(!CURBIT(r,col))continue;
for(int dr=-2;dr<=2;dr++)for(int dc=-2;dc<=2;dc++){
int rr=r+dr,cc=col+dc;if(CURBIT(rr,cc))continue;
int ad=dr<0?-dr:dr,ac=dc<0?-dc:dc;int fall=ad+ac;if(fall>3)continue;
int32_t px=mx+cc,py=my+rr;
gfx_px(c,px,py,gfx_blend(gfx_rd(c,px,py),gTH_accent,(uint8_t)(glow/(fall+1))));
}}
}
if(gCursorStyle==1){
for(int r=0;r<16;r++)for(int col=0;col<16;col++)if(CURBIT(r,col)){
int32_t px=mx+col+1,py=my+r+2;gfx_px(c,px,py,gfx_blend(gfx_rd(c,px,py),COL_BLK,95));}
}
for(int r=0;r<16;r++)for(int col=0;col<16;col++){
if(CURBIT(r,col)){gfx_px(c,mx+col,my+r,fill);continue;}
int nb=0;for(int dr=-1;dr<=1&&!nb;dr++)for(int dc=-1;dc<=1;dc++)if(CURBIT(r+dr,col+dc)){nb=1;break;}
if(nb)gfx_px(c,mx+col,my+r,outline);
}
}
static inline uint32_t wp_hash(int32_t x,int32_t y){
uint32_t h=((uint32_t)(x*2654435761U)^(uint32_t)(y*2246822519U));
h=((h>>16)^h)*0x45d9f3b;return((h>>16)^h);
}
tex_t gfx_tex_new(gfx_ctx_t*c,int32_t w,int32_t h){
tex_t t={0,w,h};
c->bs->allocate_pool(EfiLoaderData,(uint64_t)w*h*4,(void**)&t.d);
if(t.d)for(int32_t i=0;i<w*h;i++)t.d[i]=0;
return t;
}
void gfx_tex_blit(gfx_ctx_t*c,tex_t*t,int32_t x,int32_t y){
if(!t||!t->d)return;
for(int32_t j=0;j<t->h;j++){
int32_t dy=y+j;
if(dy<0||(uint32_t)dy>=c->h)continue;
int32_t sx=0,dx=x,cw=t->w;
int32_t cl=(dx<0)?-dx:0;
sx+=cl;dx+=cl;cw-=cl;
(dx+cw>(int32_t)c->w)?(cw=(int32_t)c->w-dx):(void)0;
if(cw<=0)continue;
uint32_t*dst=c->bb+(uint32_t)dy*c->stride+(uint32_t)dx;
uint32_t*src=t->d+j*t->w+sx;
for(int32_t i=0;i<cw;i++)dst[i]=src[i];
}
}
void gfx_tex_free(gfx_ctx_t*c,tex_t*t){
if(t->d){c->bs->free_pool(t->d);t->d=0;}
t->w=0;t->h=0;
}
static inline int32_t wp_vn(int32_t x,int32_t seed,int32_t cell){int32_t xi=x/cell,t=x%cell;int32_t h0=(int32_t)(wp_hash(xi,seed)&0xFF),h1=(int32_t)(wp_hash(xi+1,seed)&0xFF);int32_t tt=t*t*(3*cell-2*t)/(cell*cell);return h0+(h1-h0)*tt/cell;}
void gfx_gen_wallpaper(gfx_ctx_t*c){
int32_t W=(int32_t)c->w,H=(int32_t)c->h-GFX_TASKBAR_H;
c->wallpaper=gfx_tex_new(c,W,H);
if(!c->wallpaper.d)return;
static const int32_t skyY[6]={0,360,580,760,910,1000},skyR[6]={20,92,210,252,255,255},skyG[6]={26,52,76,132,184,150},skyB[6]={70,140,122,76,98,80};
int32_t mbase[3]={H*77/100,H*86/100,H*95/100},mamp[3]={H*9/100,H*10/100,H*11/100},mcell[3]={210,140,96},mseed[3]={11,23,37};
int32_t mcr[3]={74,48,26},mcg[3]={52,34,20},mcb[3]={104,70,44};
int32_t sunx=W*72/100,suny=H*70/100;int64_t sunr=(int64_t)(W*32/100)*(W*32/100);
int32_t vcx=W/2,vcy=H/2;int64_t vmax=(int64_t)vcx*vcx+(int64_t)vcy*vcy+1;
for(int32_t y=0;y<H;y++){
int32_t fy=y*1000/(H>1?H-1:1),sk=0;for(int k=0;k<4;k++)if(fy>=skyY[k+1])sk=k+1;
int32_t span=skyY[sk+1]-skyY[sk],tt=span>0?(fy-skyY[sk])*255/span:0;
int32_t sr=skyR[sk]+(skyR[sk+1]-skyR[sk])*tt/255,sg=skyG[sk]+(skyG[sk+1]-skyG[sk])*tt/255,sb=skyB[sk]+(skyB[sk+1]-skyB[sk])*tt/255;
for(int32_t x=0;x<W;x++){
int32_t r=sr,g=sg,b=sb;
int32_t dxs=x-sunx,dys=y-suny;int64_t ds=(int64_t)dxs*dxs+(int64_t)dys*dys;if(ds<sunr){int64_t f=sunr-ds;int32_t a=(int32_t)(f*f/sunr*200/sunr);r+=255*a/255;g+=216*a/255;b+=150*a/255;}
(y<H*55/100&&(wp_hash(x,y)%380)<2)?(r+=140+(int32_t)(wp_hash(x,y)>>8)%110,g+=140+(int32_t)(wp_hash(x,y)>>12)%110,b+=150+(int32_t)(wp_hash(x,y)>>16)%100):0;
for(int L=0;L<3;L++){int32_t rg=mbase[L]-mamp[L]*wp_vn(x,mseed[L],mcell[L])/255;if(y>=rg){if(y<rg+2){r=255;g=190+L*10;b=150;}else{int32_t sh=100-(y-rg)*26/(H/4+1);sh=sh<62?62:sh;r=mcr[L]*sh/100;g=mcg[L]*sh/100;b=mcb[L]*sh/100;}}}
int32_t gn=(int32_t)(wp_hash(x,y)&7)-3;r+=gn;g+=gn;b+=gn;
int64_t vd=(int64_t)(x-vcx)*(x-vcx)+(int64_t)(y-vcy)*(y-vcy);int32_t vf=100-(int32_t)(30*vd/vmax);r=r*vf/100;g=g*vf/100;b=b*vf/100;
r=r<0?0:r>255?255:r;g=g<0?0:g>255?255:g;b=b<0?0:b>255?255:b;
c->wallpaper.d[y*W+x]=(uint32_t)b|((uint32_t)g<<8)|((uint32_t)r<<16)|0xFF000000u;
}
}
}
static void gfx_shadow_layer(gfx_ctx_t*c,int32_t x,int32_t y,int32_t w,int32_t h,int32_t r,uint8_t a,int32_t bx,int32_t by,int32_t bw,int32_t bh){
if(r>w/2)r=w/2;if(r>h/2)r=h/2;
for(int32_t j=y;j<y+h;j++){if(j<0||(uint32_t)j>=c->h)continue;
int32_t inby=(j>=by&&j<by+bh);
for(int32_t i=x;i<x+w;i++){if(i<0||(uint32_t)i>=c->w)continue;
if(inby&&i>=bx&&i<bx+bw){i=bx+bw-1;continue;}
int32_t lx=(i<x+r)?(x+r-i):(i>=x+w-r)?(i-(x+w-1-r)):0;
int32_t ly=(j<y+r)?(y+r-j):(j>=y+h-r)?(j-(y+h-1-r)):0;
if(lx>0&&ly>0&&lx*lx+ly*ly>r*r)continue;
c->bb[(uint32_t)j*c->stride+(uint32_t)i]=pk(gfx_blend(gfx_rd(c,i,j),COL_BLK,a));
}}
}
void gfx_shadow(gfx_ctx_t*c,int32_t x,int32_t y,int32_t w,int32_t h){
gfx_shadow_layer(c,x-3,y+1,w+6,h+8,18,14,x,y,w,h);
gfx_shadow_layer(c,x-1,y+3,w+2,h+6,15,20,x,y,w,h);
gfx_shadow_layer(c,x+2,y+4,w-4,h+2,13,26,x,y,w,h);
}
uint32_t gFlipStrips=0,gFlipStripTotal=0;int g_flip_force_full=0;
extern int g_substrate_active;
void gfx_flip(gfx_ctx_t*c){
if(g_substrate_active){uint32_t n=c->h*c->stride;for(uint32_t i=0;i<n;i++)c->fb[i]=c->bb[i];return;}
if(!c->shadow){c->gop->blt(c->gop,(efi_gop_pixel_t*)c->bb,EfiBltBufferToVideo,0,0,0,0,(uint64_t)c->w,(uint64_t)c->h,(uint64_t)c->stride*4);return;}
int32_t SH=24,blit=0,tot=0;int ff=g_flip_force_full;g_flip_force_full=0;
for(int32_t y=0;y<(int32_t)c->h;y+=SH){
int32_t hh=(y+SH<=(int32_t)c->h)?SH:((int32_t)c->h-y);
uint32_t off=(uint32_t)y*c->stride,cnt=(uint32_t)hh*c->stride,diff=(unsigned)ff;
for(uint32_t i=0;i<cnt&&!diff;i++){if(c->bb[off+i]!=c->shadow[off+i]){diff=1;break;}}
tot++;
if(diff){blit++;c->gop->blt(c->gop,(efi_gop_pixel_t*)c->bb,EfiBltBufferToVideo,0,y,0,y,(uint64_t)c->w,(uint64_t)hh,(uint64_t)c->stride*4);
for(uint32_t i=0;i<cnt;i++)c->shadow[off+i]=c->bb[off+i];}
}
gFlipStrips=(uint32_t)blit;gFlipStripTotal=(uint32_t)tot;
}
void gfx_desktop(gfx_ctx_t* c){if(gTH_custombg){}else if(c->wallpaper.d)gfx_tex_blit(c,&c->wallpaper,0,0);else{col_t t1=COL(10,16,44),t2=COL(3,6,18);gfx_grad_v(c,0,0,(int32_t)c->w,(int32_t)c->h-GFX_TASKBAR_H,t1,t2);}static const char* names[]={"Terminal","System","Files","Bench","Settings","Notepad","Calc","Tasks","Images","Devices","Paint","Claude","Web","Mail","Explore"};static const col_t appcol[GFX_APP_COUNT]={COL(46,52,64),COL(40,120,220),COL(240,178,58),COL(38,180,168),COL(150,100,230),COL(120,128,140),COL(58,198,210),COL(244,142,58),COL(220,92,180),COL(70,190,112),COL(240,104,80),COL(255,140,40),COL(64,150,240),COL(80,175,120),COL(150,90,200)};c->hover_icon=-1;for(int i=0;i<GFX_APP_COUNT;i++){int32_t bx=c->icon_x[i],by=c->icon_y[i];if(c->icon_drag==i)continue;if(c->mx>=bx-4&&c->mx<bx+GFX_ICON_SZ+4&&c->my>=by-4&&c->my<by+GFX_ICON_SZ+16)c->hover_icon=(int8_t)i;(c->hover_icon==i)?gfx_glass_panel(c,bx-7,by-7,GFX_ICON_SZ+14,GFX_ICON_SZ+26,11,gTH_glass,95):(void)0;gfx_shadow(c,bx+2,by+3,GFX_ICON_SZ,GFX_ICON_SZ);col_t ac=appcol[i];uint8_t aa=(c->hover_icon==i)?188:158;gfx_glass_panel(c,bx,by,GFX_ICON_SZ,GFX_ICON_SZ,16,ac,aa);gfx_glass_rim(c,bx,by,GFX_ICON_SZ,GFX_ICON_SZ,16,gfx_blend(ac,COL_WHT,120));gfx_draw_icon(c,bx+GFX_ICON_SZ/2,by+GFX_ICON_SZ/2,i,COL_WHT);int32_t tw=gfx_str_ui_w(names[i]);gfx_str_ui(c,bx+GFX_ICON_SZ/2-tw/2+1,by+GFX_ICON_SZ+4,names[i],COL(4,5,8));gfx_str_ui(c,bx+GFX_ICON_SZ/2-tw/2,by+GFX_ICON_SZ+3,names[i],(c->hover_icon==i)?COL_WHT:COL(225,232,242));}if(c->icon_drag>=0&&c->icon_drag<GFX_APP_COUNT){int i=c->icon_drag;int32_t bx=c->icon_x[i],by=c->icon_y[i];gfx_fill(c,bx-2,by-2,GFX_ICON_SZ+4,GFX_ICON_SZ+18,COL(35,50,95));gfx_fill(c,bx,by,GFX_ICON_SZ,GFX_ICON_SZ,COL(25,38,75));gfx_rect(c,bx,by,GFX_ICON_SZ,GFX_ICON_SZ,COL(90,135,220));gfx_draw_icon(c,bx+GFX_ICON_SZ/2,by+GFX_ICON_SZ/2,i,COL_WHT);int32_t tw=gfx_str_w(names[i],1);gfx_str(c,bx+GFX_ICON_SZ/2-tw/2,by+GFX_ICON_SZ+3,names[i],COL_WHT,(col_t){0,0,0,0},1);}}
void gfx_draw_icon(gfx_ctx_t* c,int32_t cx,int32_t cy,int id,col_t col){
switch(id){
case 0:
gfx_fill(c,cx-14,cy-12,28,24,COL(20,30,20));
gfx_rect(c,cx-14,cy-12,28,24,col);
gfx_str(c,cx-8,cy-4,">_",col,(col_t){0,0,0,0},1);break;
case 1:
gfx_fill(c,cx-12,cy-12,24,24,COL(20,20,40));
gfx_rect(c,cx-12,cy-12,24,24,COL_LBLU);
gfx_str(c,cx-4,cy-4,"i",COL_LBLU,(col_t){0,0,0,0},1);break;
case 2:
gfx_fill(c,cx-12,cy-10,24,20,COL(40,35,20));
gfx_fill(c,cx-12,cy-12,12,4,COL(50,45,25));
gfx_rect(c,cx-12,cy-10,24,20,COL_YEL);break;
case 3:
for(int i=0;i<4;i++){int32_t bh=8+i*5;
gfx_fill(c,cx-12+i*7,cy+12-bh,5,bh,col);
}break;
case 4:
gfx_fill(c,cx-12,cy-12,24,24,COL(30,25,40));
gfx_rect(c,cx-12,cy-12,24,24,COL_PURP);
gfx_fill(c,cx-4,cy-4,8,8,COL_PURP);
gfx_fill(c,cx-1,cy-10,2,20,COL_PURP);
gfx_fill(c,cx-10,cy-1,20,2,COL_PURP);break;
case 5:
gfx_fill(c,cx-12,cy-12,24,24,COL(42,42,38));
gfx_rect(c,cx-12,cy-12,24,24,COL_WHT);
gfx_fill(c,cx-7,cy-7,14,2,COL_LGRY);
gfx_fill(c,cx-7,cy-2,14,2,COL_LGRY);
gfx_fill(c,cx-7,cy+3,10,2,COL_LGRY);break;
case 6:
gfx_fill(c,cx-12,cy-12,24,24,COL(25,30,50));
gfx_rect(c,cx-12,cy-12,24,24,COL_CYAN);
gfx_str(c,cx-4,cy-4,"=",COL_CYAN,(col_t){0,0,0,0},1);
gfx_fill(c,cx-8,cy-1,16,2,COL_CYAN);
gfx_fill(c,cx-8,cy+3,16,2,COL_CYAN);break;
case 7:
gfx_fill(c,cx-12,cy-12,24,24,COL(35,25,25));
gfx_rect(c,cx-12,cy-12,24,24,COL_ORG);
for(int i=0;i<4;i++){int32_t bh=6+i*4;
gfx_fill(c,cx-10+i*6,cy+10-bh,4,bh,(i<2)?COL_GRN:COL_ORG);
}break;
case 8: /* Image Viewer */
gfx_fill(c,cx-12,cy-12,24,24,COL(30,20,40));
gfx_rect(c,cx-12,cy-12,24,24,COL_PURP);
gfx_fill(c,cx-8,cy-4,6,6,COL_GRN);
gfx_fill(c,cx-2,cy-6,4,8,COL_LGRN);
gfx_fill(c,cx+4,cy-2,4,4,COL_GRN);
gfx_line(c,cx-8,cy+6,cx+8,cy+6,COL_LGRY);break;
case 9: /* Device Manager */
gfx_fill(c,cx-12,cy-12,24,24,COL(25,35,25));
gfx_rect(c,cx-12,cy-12,24,24,COL_GRN);
gfx_fill(c,cx-6,cy-8,12,4,COL_GRN);
gfx_fill(c,cx-2,cy-4,4,16,COL_GRN);
gfx_fill(c,cx-8,cy+2,16,4,COL_GRN);break;
case 10: /* Paint */
gfx_fill(c,cx-12,cy-12,24,24,COL(40,30,25));
gfx_rect(c,cx-12,cy-12,24,24,COL_ORG);
gfx_line(c,cx-8,cy+8,cx+4,cy-6,COL_WHT);
gfx_fill(c,cx+4,cy-8,4,4,COL_YEL);
gfx_fill(c,cx-8,cy+6,4,4,COL_RED);break;
case 11: /* Claude */
gfx_fill_round(c,cx-13,cy-11,26,18,6,COL(255,140,40),RC_ALL);
gfx_fill(c,cx-7,cy+5,7,6,COL(255,140,40));
gfx_fill(c,cx-7,cy-3,3,3,COL(40,24,10));
gfx_fill(c,cx-1,cy-3,3,3,COL(40,24,10));
gfx_fill(c,cx+5,cy-3,3,3,COL(40,24,10));break;
case 13: /* Mail (envelope) */
gfx_fill(c,cx-13,cy-9,26,18,COL(252,252,255));gfx_rect(c,cx-13,cy-9,26,18,COL(70,90,80));gfx_line(c,cx-12,cy-8,cx,cy+1,COL(70,90,80));gfx_line(c,cx+12,cy-8,cx,cy+1,COL(70,90,80));break;
case 14: /* WASM (module cube) */
gfx_fill(c,cx-11,cy-10,22,20,COL(150,90,200));gfx_rect(c,cx-11,cy-10,22,20,COL(220,200,240));gfx_line(c,cx-11,cy-1,cx+11,cy-1,COL(220,200,240));gfx_line(c,cx,cy-10,cx,cy+10,COL(220,200,240));break;
}
}
uint32_t* gTaskGlassCache=0;static int gTaskGlassValid=0,gTaskGlassW=0,gTaskGlassMul=-1;
void gfx_taskbar(gfx_ctx_t* c,efi_time_t* t){int32_t ty=(int32_t)c->h-GFX_TASKBAR_H;
{int reblur=(!gTaskGlassValid||!gTaskGlassCache||gTaskGlassW!=(int32_t)c->w||gTaskGlassMul!=gGlassMul||(c->frame_cnt%30==0));
if(reblur){gfx_glass_panel(c,0,ty,(int32_t)c->w,GFX_TASKBAR_H,6,gTH_glass,122);
if(gTaskGlassCache){for(int32_t j=0;j<GFX_TASKBAR_H;j++){uint32_t so=(uint32_t)(ty+j)*c->stride,*dst=gTaskGlassCache+(uint32_t)j*c->w;for(uint32_t i=0;i<c->w;i++)dst[i]=c->bb[so+i];}gTaskGlassValid=1;gTaskGlassW=(int32_t)c->w;gTaskGlassMul=gGlassMul;}}
else{for(int32_t j=0;j<GFX_TASKBAR_H;j++){uint32_t so=(uint32_t)(ty+j)*c->stride,*src=gTaskGlassCache+(uint32_t)j*c->w;for(uint32_t i=0;i<c->w;i++)c->bb[so+i]=src[i];}}}
gfx_fill(c,0,ty,(int32_t)c->w,1,gfx_blend(gTH_accent,(col_t){255,255,255,255},30));int nw=0;for(int i=0;i<c->win_cnt;i++)if(c->wins[i].active)nw++;int32_t groupW=gTB_startW+(nw>0?6+(nw-1)*gTB_winSpace+gTB_winW:0);int32_t startX=gTH_center?((int32_t)c->w-groupW)/2:4;if(startX<4)startX=4;gTB_startX=startX;gTB_winX0=startX+gTB_startW+6;col_t ab=(c->menu_open==GFX_MENU_START)?gfx_blend(gTH_accent,COL_BLK,50):gTH_accent;gfx_fill_round(c,startX,ty+4,gTB_startW,GFX_TASKBAR_H-8,6,ab,RC_ALL);gfx_str_ui(c,startX+(gTB_startW-gfx_str_ui_w("Amni"))/2,ty+12,"Amni",gTH_taskfg);int32_t wx=gTB_winX0;for(int i=0;i<c->win_cnt;i++){if(!c->wins[i].active)continue;col_t bc=(i==c->focus_idx)?gTH_accent:c->wins[i].minimized?gfx_blend(gTH_tbA,COL_BLK,55):gfx_blend(gTH_tbA,gTH_accent,70);gfx_fill_round(c,wx,ty+4,gTB_winW,GFX_TASKBAR_H-8,6,bc,RC_ALL);if(i==c->focus_idx)gfx_fill_round(c,wx+6,ty+GFX_TASKBAR_H-8,gTB_winW-12,2,2,gTH_accent,RC_ALL);gfx_str_ui(c,wx+10,ty+12,c->wins[i].title,gTH_taskfg);wx+=gTB_winSpace;}{int32_t bw=(int32_t)c->w,hasT=t?1:0;char hm[6];hasT?(hm[0]='0'+t->hour/10,hm[1]='0'+t->hour%10,hm[2]=':',hm[3]='0'+t->minute/10,hm[4]='0'+t->minute%10,hm[5]=0):(hm[0]=0);int32_t cw=hasT?gfx_str_w(hm,3):0,clockX=bw-cw-16;hasT?gfx_str(c,clockX,ty+(GFX_TASKBAR_H-24)/2,hm,COL_WHT,(col_t){0,0,0,0},3):(void)0;char dbuf[6],sb2[3];int32_t colW=0;hasT?(dbuf[0]='0'+t->month/10,dbuf[1]='0'+t->month%10,dbuf[2]='/',dbuf[3]='0'+t->day/10,dbuf[4]='0'+t->day%10,dbuf[5]=0,sb2[0]='0'+t->second/10,sb2[1]='0'+t->second%10,sb2[2]=0,colW=gfx_str_ui_w(dbuf)>gfx_str_ui_w(sb2)?gfx_str_ui_w(dbuf):gfx_str_ui_w(sb2)):0;int32_t colX=clockX-14-colW;hasT?(gfx_str_ui(c,colX,ty+9,dbuf,gTH_taskfg),gfx_str_ui(c,colX,ty+(GFX_TASKBAR_H-13)-9,sb2,COL(150,156,168))):(void)0;int32_t tx=colX-18-110;tx<gTB_winX0+gTB_winSpace?(tx=gTB_winX0+gTB_winSpace):0;gfx_fill(c,tx-10,ty+8,1,GFX_TASKBAR_H-16,COL(60,62,72));gfx_fill(c,tx,ty+9,5,5,COL(55,175,75));gfx_str(c,tx+8,ty+7,"FS",COL(120,126,138),(col_t){0,0,0,0},1);extern uint8_t caps_lock;caps_lock?(gfx_fill(c,tx,ty+20,5,5,COL(210,190,50)),gfx_str(c,tx+8,ty+18,"CAP",COL(210,190,50),(col_t){0,0,0,0},1)):(gfx_fill(c,tx,ty+20,5,5,COL(45,45,52)),gfx_str(c,tx+8,ty+18,"cap",COL(70,70,78),(col_t){0,0,0,0},1));int wc=0;for(int i=0;i<c->win_cnt;i++)wc+=c->wins[i].active?1:0;char wcs[2]={'0'+(char)wc,0};gfx_fill(c,tx+40,ty+9,5,5,wc?COL(75,130,210):COL(45,45,52));gfx_str(c,tx+48,ty+7,wcs,COL(120,126,138),(col_t){0,0,0,0},1);gfx_str(c,tx+56,ty+7,"win",COL(95,95,105),(col_t){0,0,0,0},1);extern uint8_t gNetUp;gfx_fill(c,tx+40,ty+20,5,5,gNetUp?COL(70,190,110):COL(45,45,52));gfx_str(c,tx+48,ty+18,gNetUp?"NET":"net",gNetUp?COL(70,190,110):COL(70,70,78),(col_t){0,0,0,0},1);extern int coop_active_count(void);int bg=coop_active_count();bg>0?({char bgs[3]={'0'+(char)bg,'j',0};gfx_fill(c,tx+82,ty+9,5,5,COL(190,150,50));gfx_str(c,tx+90,ty+7,bgs,COL(190,150,50),(col_t){0,0,0,0},1);0;}):0;}}
void gfx_topbar(gfx_ctx_t* c,efi_time_t* t){int32_t H=26,W=(int32_t)c->w;gfx_glass_panel(c,0,0,W,H,0,gTH_glass,128);gfx_fill(c,0,H-1,W,1,gfx_blend(gTH_accent,COL_BLK,30));gfx_fill_round(c,12,(H-9)/2,9,9,2,gTH_accent,RC_ALL);gfx_str_ui(c,28,(H-13)/2,"Amni-Core",COL_WHT);gfx_str_ui(c,112,(H-13)/2,"File   Edit   View   Window   Help",COL(186,192,206));int32_t rx=W-12;if(t){char ck[6];ck[0]=(char)('0'+t->hour/10);ck[1]=(char)('0'+t->hour%10);ck[2]=':';ck[3]=(char)('0'+t->minute/10);ck[4]=(char)('0'+t->minute%10);ck[5]=0;rx-=gfx_str_ui_w(ck);gfx_str_ui(c,rx,(H-13)/2,ck,COL_WHT);rx-=16;}gfx_fill_round(c,rx-11,(H-8)/2,11,8,2,COL(120,200,140),RC_ALL);rx-=18;gfx_fill_round(c,rx-12,(H-8)/2,12,8,2,gfx_blend(gTH_accent,COL_WHT,40),RC_ALL);}
void gfx_start_menu(gfx_ctx_t*c){if(c->menu_open!=GFX_MENU_START)return;static const char*items[]={"Terminal","System Info","Files","Benchmark","Settings","Notepad","Calculator","Task Manager","Image Viewer","Device Manager","Paint","Claude","Web Browser","Mail","CoreExplore"};static const col_t dots[]={{80,180,100,0xFF},{220,140,80,0xFF},{60,200,220,0xFF},{200,100,200,0xFF},{200,60,140,0xFF},{180,180,45,0xFF},{220,200,60,0xFF},{40,140,220,0xFF},{160,80,200,0xFF},{80,160,80,0xFF},{220,100,60,0xFF},{255,140,40,0xFF},{64,150,240,0xFF},{80,175,120,0xFF},{150,90,200,0xFF}};int32_t n=GFX_APP_COUNT,mh=n*GFX_START_ITEM_H+10+GFX_START_HDR;int32_t mx=gTH_center?(gTB_startX+gTB_startW/2-GFX_START_W/2):6;if(mx<6)mx=6;if(mx+GFX_START_W>(int32_t)c->w-6)mx=(int32_t)c->w-GFX_START_W-6;int32_t my=(int32_t)c->h-GFX_TASKBAR_H-mh-4;gfx_shadow(c,mx,my,GFX_START_W,mh);gfx_glass_panel(c,mx,my,GFX_START_W,mh,10,gTH_glass,126);gfx_fill_round(c,mx,my,GFX_START_W,GFX_START_HDR,10,gfx_blend(gTH_accent,COL_BLK,35),RC_TOP);gfx_str_ui(c,mx+14,my+(GFX_START_HDR-14)/2,"Amni-Core",COL_WHT);for(int i=0;i<n;i++){int32_t iy=my+4+GFX_START_HDR+i*GFX_START_ITEM_H;int32_t hov=(c->mx>=mx&&c->mx<mx+GFX_START_W&&c->my>=iy&&c->my<iy+GFX_START_ITEM_H)?1:0;(hov)?gfx_fill_round(c,mx+3,iy,GFX_START_W-6,GFX_START_ITEM_H,6,gfx_blend(gTH_winbody,gTH_accent,125),RC_ALL):(void)0;(hov)?gfx_fill_round(c,mx+3,iy+4,2,GFX_START_ITEM_H-8,1,gTH_accent,RC_ALL):(void)0;gfx_draw_icon(c,mx+18,iy+GFX_START_ITEM_H/2,i,dots[i]);gfx_str_ui(c,mx+40,iy+(GFX_START_ITEM_H-13)/2,items[i],hov?COL_WHT:COL(195,202,218));}}
void gfx_ctx_menu(gfx_ctx_t*c){if(c->menu_open!=GFX_MENU_CTX)return;static const char*items[]={"New Terminal","System Info","Files","Settings","Refresh"};int n=5;int32_t mh=n*GFX_CTX_ITEM_H+6;int32_t mx=c->ctx_x,my=c->ctx_y;(mx+GFX_CTX_W>(int32_t)c->w)?(mx=(int32_t)c->w-GFX_CTX_W):(void)0;(my+mh>(int32_t)c->h-GFX_TASKBAR_H)?(my=(int32_t)c->h-GFX_TASKBAR_H-mh):(void)0;gfx_shadow(c,mx,my,GFX_CTX_W,mh);gfx_glass_panel(c,mx,my,GFX_CTX_W,mh,8,gTH_glass,126);for(int i=0;i<n;i++){int32_t iy=my+3+i*GFX_CTX_ITEM_H;int32_t hov=(c->mx>=mx&&c->mx<mx+GFX_CTX_W&&c->my>=iy&&c->my<iy+GFX_CTX_ITEM_H)?1:0;(hov)?gfx_fill_round(c,mx+2,iy,GFX_CTX_W-4,GFX_CTX_ITEM_H,5,gfx_blend(gTH_winbody,gTH_accent,105),RC_ALL):(void)0;gfx_str_ui(c,mx+10,iy+(GFX_CTX_ITEM_H-13)/2,items[i],hov?COL_WHT:COL(190,196,210));}}
void gfx_win_ctx_menu(gfx_ctx_t*c){if(c->menu_open!=GFX_MENU_WIN_CTX)return;static const char*items[]={"Close","Minimize","Maximize","Snap Left","Snap Right"};int n=5;int32_t mh=n*GFX_CTX_ITEM_H+6;int32_t mx=c->ctx_x,my=c->ctx_y;(mx+GFX_CTX_W>(int32_t)c->w)?(mx=(int32_t)c->w-GFX_CTX_W):(void)0;(my+mh>(int32_t)c->h-GFX_TASKBAR_H)?(my=(int32_t)c->h-GFX_TASKBAR_H-mh):(void)0;gfx_shadow(c,mx,my,GFX_CTX_W,mh);gfx_glass_panel(c,mx,my,GFX_CTX_W,mh,8,gTH_glass,126);for(int i=0;i<n;i++){int32_t iy=my+3+i*GFX_CTX_ITEM_H;int32_t hov=(c->mx>=mx&&c->mx<mx+GFX_CTX_W&&c->my>=iy&&c->my<iy+GFX_CTX_ITEM_H)?1:0;(hov)?gfx_fill_round(c,mx+2,iy,GFX_CTX_W-4,GFX_CTX_ITEM_H,5,gfx_blend(gTH_winbody,gTH_accent,105),RC_ALL):(void)0;col_t ic=(i==0)?COL_RED:(i==1)?COL_YEL:(i==2)?COL_GRN:COL_LBLU;gfx_fill_round(c,mx+6,iy+(GFX_CTX_ITEM_H-6)/2,6,6,2,ic,RC_ALL);gfx_str_ui(c,mx+16,iy+(GFX_CTX_ITEM_H-13)/2,items[i],hov?COL_WHT:COL(190,196,210));}}
int gfx_win_open(gfx_ctx_t* c,const char* title,int32_t x,int32_t y,int32_t w,int32_t h,uint8_t app_id,col_t tbar){
int idx=c->win_cnt<GFX_MAX_WIN?c->win_cnt:-1;
for(int i=0;i<c->win_cnt&&idx<0;i++)if(!c->wins[i].active&&c->wins[i].app_id==app_id)idx=i;
for(int i=0;i<c->win_cnt&&idx<0;i++)if(!c->wins[i].active)idx=i;
if(idx<0)return -1;
if(idx==c->win_cnt){c->win_cnt++;c->z_order[idx]=(int8_t)idx;}
win_t*wi=&c->wins[idx];
wi->active=1;wi->focused=1;wi->dragging=0;wi->minimized=0;wi->maximized=0;wi->resizing=0;
wi->x=x;wi->y=y;wi->w=w;wi->h=h;
wi->rx=x;wi->ry=y;wi->rw=w;wi->rh=h;
wi->drag_ox=0;wi->drag_oy=0;
wi->tbar_col=tbar;wi->title=title;wi->app_id=app_id;
for(int i=0;i<c->win_cnt;i++)if(i!=idx)c->wins[i].focused=0;
c->focus_idx=idx;
gfx_bring_front(c,idx);
return idx;
}
void gfx_win_close(gfx_ctx_t* c,int idx){
if(idx<0||idx>=c->win_cnt||!c->wins[idx].active)return;
c->wins[idx].active=0;
c->focus_idx=-1;
for(int zi=c->win_cnt-1;zi>=0;zi--){
int i=c->z_order[zi];
if(i>=0&&i<c->win_cnt&&c->wins[i].active){
c->wins[i].focused=1;c->focus_idx=i;break;
}
}
c->desktop_dirty=1;
}
void gfx_win_draw(gfx_ctx_t* c,int idx){win_t*w=&c->wins[idx];if(!w->active||w->minimized)return;int32_t R=14;if(c->visual_fx_enabled)gfx_shadow(c,w->x,w->y,w->w,w->h);gfx_glass_panel(c,w->x,w->y,w->w,w->h,R,COL(51,51,51),77);gfx_glass_panel(c,w->x,w->y,w->w,GFX_TITLEBAR_H,R,(col_t){62,62,62,0},86);gfx_glass_rim(c,w->x,w->y,w->w,GFX_TITLEBAR_H,R,(col_t){255,255,255,255});if(w->focused)gfx_fill(c,w->x+2,w->y+1,w->w-4,2,COL(150,152,158));char tt[48];int tn=0;while(w->title[tn]&&tn<47){tt[tn]=w->title[tn];tn++;}tt[tn]=0;int32_t tmax=w->w-12-70;if(tmax<6)tmax=6;while(tn>0&&gfx_str_ui_w(tt)>tmax){tt[--tn]=0;}gfx_str_ui(c,w->x+12,w->y+(GFX_TITLEBAR_H-15)/2,tt,COL_WHT);int32_t ds=12,dty=w->y+(GFX_TITLEBAR_H-ds)/2,cdx=w->x+w->w-19,mdx=w->x+w->w-43,ndx=w->x+w->w-67;int hc=(c->mx>=cdx-3&&c->mx<cdx+ds+3&&c->my>=dty-3&&c->my<dty+ds+3)?1:0;int hm=(c->mx>=mdx-3&&c->mx<mdx+ds+3&&c->my>=dty-3&&c->my<dty+ds+3)?1:0;int hn=(c->mx>=ndx-3&&c->mx<ndx+ds+3&&c->my>=dty-3&&c->my<dty+ds+3)?1:0;col_t bbg=COL(58,58,64),bhi=COL(86,86,94),bsym=COL(208,210,216);gfx_fill_round(c,ndx,dty,ds,ds,3,hn?bhi:bbg,RC_ALL);gfx_fill(c,ndx+3,dty+ds-5,ds-6,2,bsym);gfx_fill_round(c,mdx,dty,ds,ds,3,hm?bhi:bbg,RC_ALL);gfx_rect(c,mdx+3,dty+3,ds-6,ds-6,bsym);gfx_fill_round(c,cdx,dty,ds,ds,3,hc?bhi:bbg,RC_ALL);gfx_line(c,cdx+3,dty+3,cdx+ds-4,dty+ds-4,bsym);gfx_line(c,cdx+ds-4,dty+3,cdx+3,dty+ds-4,bsym);if(w->focused){gfx_rect_round(c,w->x-3,w->y-3,w->w+6,w->h+6,R+3,gfx_blend(gTH_winbody,COL(110,112,120),55),RC_ALL);gfx_rect_round(c,w->x-1,w->y-1,w->w+2,w->h+2,R+1,gfx_blend(gTH_winbody,COL(110,112,120),130),RC_ALL);}gfx_rect_round(c,w->x,w->y,w->w,w->h,R,w->focused?COL(82,84,92):COL(45,45,52),RC_ALL);int32_t rx=w->x+w->w-11,ry=w->y+w->h-11;gfx_line(c,rx+1,ry+9,rx+9,ry+1,COL(140,140,150));gfx_line(c,rx+4,ry+9,rx+9,ry+4,COL(140,140,150));gfx_line(c,rx+7,ry+9,rx+9,ry+7,COL(140,140,150));}
void gfx_win_draw_all(gfx_ctx_t* c){for(int zi=0;zi<c->win_cnt;zi++){int i=c->z_order[zi];if(i>=0&&i<c->win_cnt&&c->wins[i].active&&!c->wins[i].minimized)gfx_win_draw(c,i);}}
int gfx_hit_test(gfx_ctx_t* c,int32_t x,int32_t y){
for(int zi=c->win_cnt-1;zi>=0;zi--){
int i=c->z_order[zi];
if(i<0||i>=c->win_cnt)continue;
win_t*w=&c->wins[i];
if(!w->active||w->minimized)continue;
if(x>=w->x&&x<w->x+w->w&&y>=w->y&&y<w->y+w->h)return i;
}
return -1;
}
int gfx_hit_close(win_t* w,int32_t x,int32_t y){
int32_t bw=22,bh=18;
int32_t cbx=w->x+w->w-bw-2,cby=w->y+(GFX_TITLEBAR_H-bh)/2;
return(x>=cbx&&x<cbx+bw&&y>=cby&&y<cby+bh);
}
int gfx_hit_max(win_t*w,int32_t x,int32_t y){
int32_t bw=22,bh=18;
int32_t mbx=w->x+w->w-2*bw-4,mby=w->y+(GFX_TITLEBAR_H-bh)/2;
return(x>=mbx&&x<mbx+bw&&y>=mby&&y<mby+bh);
}
int gfx_hit_min(win_t*w,int32_t x,int32_t y){
int32_t bw=22,bh=18;
int32_t nbx=w->x+w->w-3*bw-6,nby=w->y+(GFX_TITLEBAR_H-bh)/2;
return(x>=nbx&&x<nbx+bw&&y>=nby&&y<nby+bh);
}
int gfx_hit_resize(win_t*w,int32_t x,int32_t y){
return(x>=w->x+w->w-14&&x<w->x+w->w&&y>=w->y+w->h-14&&y<w->y+w->h);
}
int gfx_hit_titlebar(win_t* w,int32_t x,int32_t y){
return(x>=w->x&&x<w->x+w->w-70&&y>=w->y&&y<w->y+GFX_TITLEBAR_H);
}
void gfx_bring_front(gfx_ctx_t*c,int idx){
int pos=-1;
for(int i=0;i<c->win_cnt;i++)
if(c->z_order[i]==(int8_t)idx){pos=i;break;}
if(pos<0||pos>=c->win_cnt-1)return;
for(int i=pos;i<c->win_cnt-1;i++)
c->z_order[i]=c->z_order[i+1];
c->z_order[c->win_cnt-1]=(int8_t)idx;
}
void gfx_button(gfx_ctx_t*c,int32_t x,int32_t y,int32_t w,int32_t h,const char*label,col_t bg,int hov){
col_t fc=hov?gTH_accent:gfx_blend(bg,COL_WHT,30);
int32_t r=h/3;if(r>8)r=8;
gfx_fill_round(c,x,y,w,h,r,hov?gfx_blend(bg,gTH_accent,80):bg,RC_ALL);
gfx_rect_round(c,x,y,w,h,r,fc,RC_ALL);
int32_t tw=gfx_str_ui_w(label);
gfx_str_ui(c,x+(w-tw)/2,y+(h-14)/2,label,COL_WHT);
}
int gfx_hit_btn(int32_t bx,int32_t by,int32_t bw,int32_t bh,int32_t mx,int32_t my){
return(mx>=bx&&mx<bx+bw&&my>=by&&my<by+bh);
}
void gfx_scrollbar_v(gfx_ctx_t*c,int32_t x,int32_t y,int32_t h,int32_t total,int32_t visible){
gfx_fill(c,x,y,12,h,COL(30,30,36));
gfx_rect(c,x,y,12,h,COL(50,50,58));
if(total<=0)total=1;
int32_t th=(visible>=total)?h:(h*visible)/total;
if(th<16)th=16;
gfx_fill(c,x+1,y+1,10,th-2,COL(80,80,95));
}
void gfx_textfield(gfx_ctx_t*c,int32_t x,int32_t y,int32_t w,const char*text,int cur_pos,int focused){
gfx_fill(c,x,y,w,20,COL(24,24,30));
gfx_rect(c,x,y,w,20,focused?COL_ACCENT:COL(60,60,68));
gfx_str(c,x+4,y+4,text,COL_WHT,(col_t){0,0,0,0},1);
if(focused&&(c->frame_cnt/15)%2==0)
gfx_fill(c,x+4+cur_pos*8,y+3,2,14,COL_WHT);
}
void gfx_checkbox(gfx_ctx_t*c,int32_t x,int32_t y,const char*label,int checked,int hov){
gfx_fill(c,x,y,16,16,checked?COL_ACCENT:COL(30,30,38));
gfx_rect(c,x,y,16,16,hov?COL_LBLU:COL(70,70,80));
if(checked){
gfx_line(c,x+3,y+8,x+6,y+12,COL_WHT);
gfx_line(c,x+6,y+12,x+12,y+4,COL_WHT);
}
gfx_str(c,x+22,y+2,label,COL_WHT,(col_t){0,0,0,0},1);
}
void evt_push(gfx_ctx_t*c,uint8_t type,uint8_t data,efi_time_t*t){
evt_entry_t*e=&c->evlog.buf[c->evlog.head];
e->type=type;e->data=data;
e->hour=t?t->hour:0;e->min=t?t->minute:0;e->sec=t?t->second:0;
c->evlog.head=(c->evlog.head+1)%EVT_LOG_SZ;
(c->evlog.count<EVT_LOG_SZ)?(c->evlog.count++):(void)0;
}
