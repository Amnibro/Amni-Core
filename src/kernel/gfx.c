#include"amni_core/gfx.h"
#include"amni_core/font_ui.h"
#include"amni_core/font_mono.h"
uint8_t gFontMode=1;void __chkstk(void){}
static inline uint32_t pk(col_t c){return *(uint32_t*)&c;}
static inline col_t lerp_col(col_t a,col_t b,int32_t t,int32_t max){return (col_t){(uint8_t)(a.b+(b.b-a.b)*t/max),(uint8_t)(a.g+(b.g-a.g)*t/max),(uint8_t)(a.r+(b.r-a.r)*t/max),0xFF};}
col_t gfx_blend(col_t bg,col_t fg,uint8_t alpha){return (col_t){(uint8_t)(bg.b+((fg.b-bg.b)*alpha)/255),(uint8_t)(bg.g+((fg.g-bg.g)*alpha)/255),(uint8_t)(bg.r+((fg.r-bg.r)*alpha)/255),0xFF};}
col_t gTH_accent=COL(255,140,40);col_t gTH_tbA=COL(22,20,26),gTH_tbB=COL(15,14,18);col_t gTH_title=COL(28,25,30);col_t gTH_winbody=COL(15,14,18);col_t gTH_winborder=COL(70,55,48);col_t gTH_taskfg=COL(255,255,255);col_t gTH_glass=COLA(18,17,22,170);uint8_t gTH_id=0;int gTH_custombg=0;int gTH_center=0;int gTB_startX=4,gTB_startW=84,gTB_winX0=94,gTB_winSpace=134,gTB_winW=130;
void gfx_set_theme(int id){gTH_id=(uint8_t)id;gTH_center=0;if(id==1){gTH_accent=COL(0,120,215);gTH_tbA=COL(28,28,34);gTH_tbB=COL(18,18,24);gTH_title=COL(32,34,40);gTH_winbody=COL(20,20,26);gTH_winborder=COL(70,76,90);gTH_taskfg=COL(240,240,245);}else if(id==2){gTH_accent=COL(203,166,247);gTH_tbA=COL(18,18,26);gTH_tbB=COL(12,12,18);gTH_title=COL(32,33,42);gTH_winbody=COL(20,20,30);gTH_winborder=COL(140,115,170);gTH_taskfg=COL(205,214,244);}else{gTH_accent=COL(255,140,40);gTH_tbA=COL(22,20,26);gTH_tbB=COL(15,14,18);gTH_title=COL(28,25,30);gTH_winbody=COL(15,14,18);gTH_winborder=COL(70,55,48);gTH_taskfg=COL(255,255,255);}}
static inline void glass_tint(col_t* p,uint8_t tr,uint8_t tg,uint8_t tb,uint8_t ta){int ia=255-ta;p->b=(uint8_t)((p->b*ia+tb*ta)/255);p->g=(uint8_t)((p->g*ia+tg*ta)/255);p->r=(uint8_t)((p->r*ia+tr*ta)/255);}
void gfx_glass_panel(gfx_ctx_t*c,int32_t x,int32_t y,int32_t w,int32_t h,int32_t r,col_t tint,uint8_t ta){for(int32_t j=y;j<y+h;j++)for(int32_t i=x;i<x+w;i++){if(i<0||j<0||(uint32_t)i>=c->w||(uint32_t)j>=c->h)continue;int32_t lx=(i<x+r)?(x+r-i):(i>=x+w-r)?(i-(x+w-1-r)):0;int32_t ly=(j<y+r)?(y+r-j):(j>=y+h-r)?(j-(y+h-1-r)):0;if(lx>0&&ly>0&&lx*lx+ly*ly>r*r)continue;col_t p=*(col_t*)&c->bb[(uint32_t)j*c->stride+(uint32_t)i];glass_tint(&p,tint.b,tint.g,tint.r,ta);c->bb[(uint32_t)j*c->stride+(uint32_t)i]=pk(p);}gfx_rect_round(c,x,y,w,h,r,gfx_blend(gTH_winborder,tint,60),RC_ALL);}
void gfx_glass_rim(gfx_ctx_t*c,int32_t x,int32_t y,int32_t w,int32_t h,int32_t r,col_t hi){(void)r;gfx_fill(c,x+1,y+1,w-2,1,hi);gfx_fill(c,x+1,y+1,1,h-2,hi);}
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
int32_t ri=(r-1)*(r-1),ro=r*r;
for(int32_t dy=0;dy<r;dy++)for(int32_t dx=0;dx<r;dx++){
int32_t ddx=r-1-dx,ddy=r-1-dy,d2=ddx*ddx+ddy*ddy;
int32_t px[4][2]={{x+dx,y+dy},{x+w-1-dx,y+dy},{x+dx,y+h-1-dy},{x+w-1-dx,y+h-1-dy}};
for(int k=0;k<4;k++){
if(!(cm&(1<<k))){gfx_px(c,px[k][0],px[k][1],col);continue;}
if(d2<=ri)gfx_px(c,px[k][0],px[k][1],col);
else if(d2<=ro)gfx_px(c,px[k][0],px[k][1],gfx_blend(gfx_rd(c,px[k][0],px[k][1]),col,150));
}}
}
void gfx_rect_round(gfx_ctx_t*c,int32_t x,int32_t y,int32_t w,int32_t h,int32_t r,col_t col,uint8_t cm){
if(r<1){gfx_rect(c,x,y,w,h,col);return;}
if(r>w/2)r=w/2;if(r>h/2)r=h/2;
gfx_fill(c,x+r,y,w-2*r,1,col);gfx_fill(c,x+r,y+h-1,w-2*r,1,col);
gfx_fill(c,x,y+r,1,h-2*r,col);gfx_fill(c,x+w-1,y+r,1,h-2*r,col);
int32_t ro=r*r,ri=(r-2)*(r-2);
for(int32_t dy=0;dy<r;dy++)for(int32_t dx=0;dx<r;dx++){
int32_t ddx=r-1-dx,ddy=r-1-dy,d2=ddx*ddx+ddy*ddy;
if(d2>ro||d2<ri)continue;
int32_t px[4][2]={{x+dx,y+dy},{x+w-1-dx,y+dy},{x+dx,y+h-1-dy},{x+w-1-dx,y+h-1-dy}};
for(int k=0;k<4;k++)if(cm&(1<<k))gfx_px(c,px[k][0],px[k][1],col);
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
uint8_t gFontAA=0;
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
void gfx_cursor(gfx_ctx_t* c){
int32_t mx=c->mx,my=c->my;
col_t fill,outline;
if(gCursorStyle==2){fill=gfx_blend(COL_BLK,gTH_accent,55);outline=gTH_accent;}
else if(gCursorStyle==1){fill=COL(245,245,247);outline=COL(28,28,32);}
else{fill=COL_WHT;outline=COL_BLK;}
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
void gfx_gen_wallpaper(gfx_ctx_t*c){
int32_t W=(int32_t)c->w,H=(int32_t)c->h-GFX_TASKBAR_H;
c->wallpaper=gfx_tex_new(c,W,H);
if(!c->wallpaper.d)return;
int32_t cx1=W*3/4,cy1=H/3;int64_t r1sq=(int64_t)(W/4)*(W/4);
int32_t cx2=W/5,cy2=H*2/3;int64_t r2sq=(int64_t)(W/5)*(W/5);
for(int32_t y=0;y<H;y++){
uint8_t br=(uint8_t)(14-((uint32_t)y*12/(uint32_t)H));
uint8_t bg=(uint8_t)(24-((uint32_t)y*20/(uint32_t)H));
uint8_t bb=(uint8_t)(64-((uint32_t)y*50/(uint32_t)H));
for(int32_t x=0;x<W;x++){
uint8_t r=br,g=bg,b=bb;
uint32_t h=wp_hash(x,y);
(h&0xFF)<2?(r=170+(h>>8)%80,g=175+(h>>16)%80,b=200+(h>>24)%55):(void)0;
((h&0xFF)==2)?(r=120+(h>>8)%60,g=100+(h>>12)%40,b=80):(void)0;
int32_t dx1=x-cx1,dy1=y-cy1;
int64_t d1=(int64_t)dx1*dx1+(int64_t)dy1*dy1;
if(d1<r1sq){uint8_t a=(uint8_t)(45-45*d1/r1sq);r=(uint8_t)(r+a/4>255?255:r+a/4);b=(uint8_t)(b+a>255?255:b+a);}
int32_t dx2=x-cx2,dy2=y-cy2;
int64_t d2=(int64_t)dx2*dx2+(int64_t)dy2*dy2;
if(d2<r2sq){uint8_t a=(uint8_t)(30-30*d2/r2sq);r=(uint8_t)(r+a>255?255:r+a);g=(uint8_t)(g+a/3>255?255:g+a/3);}
c->wallpaper.d[y*W+x]=(uint32_t)b|((uint32_t)g<<8)|((uint32_t)r<<16)|0xFF000000u;
}
}
}
void gfx_shadow(gfx_ctx_t*c,int32_t x,int32_t y,int32_t w,int32_t h){
gfx_fill_round(c,x+7,y+8,w,h,12,COL(1,2,5),RC_ALL);
gfx_fill_round(c,x+4,y+5,w,h,11,COL(4,5,10),RC_ALL);
gfx_fill_round(c,x+2,y+3,w,h,10,COL(7,9,16),RC_ALL);
}
void gfx_flip(gfx_ctx_t*c){
efi_status_t st=c->gop->blt(c->gop,(efi_gop_pixel_t*)c->bb,EfiBltBufferToVideo,0,0,0,0,(uint64_t)c->w,(uint64_t)c->h,(uint64_t)c->stride*4);
if(st!=EFI_SUCCESS){uint32_t n=c->stride*c->h;for(uint32_t i=0;i<n;i++)c->fb[i]=c->bb[i];}
}
void gfx_desktop(gfx_ctx_t* c){if(gTH_custombg){}else if(c->wallpaper.d)gfx_tex_blit(c,&c->wallpaper,0,0);else{col_t t1=COL(10,16,44),t2=COL(3,6,18);gfx_grad_v(c,0,0,(int32_t)c->w,(int32_t)c->h-GFX_TASKBAR_H,t1,t2);}static const char* names[]={"Terminal","System","Files","Bench","Settings","Notepad","Calc","Tasks","Images","Devices","Paint","Claude"};c->hover_icon=-1;for(int i=0;i<GFX_APP_COUNT;i++){int32_t bx=c->icon_x[i],by=c->icon_y[i];if(c->icon_drag==i)continue;if(c->mx>=bx-4&&c->mx<bx+GFX_ICON_SZ+4&&c->my>=by-4&&c->my<by+GFX_ICON_SZ+16)c->hover_icon=(int8_t)i;(c->hover_icon==i)?gfx_glass_panel(c,bx-7,by-7,GFX_ICON_SZ+14,GFX_ICON_SZ+26,11,gTH_glass,110):(void)0;gfx_shadow(c,bx+2,by+3,GFX_ICON_SZ,GFX_ICON_SZ);gfx_glass_panel(c,bx,by,GFX_ICON_SZ,GFX_ICON_SZ,13,gTH_glass,150);gfx_glass_rim(c,bx,by,GFX_ICON_SZ,GFX_ICON_SZ,13,gfx_blend(gTH_glass,COL_WHT,55));gfx_rect_round(c,bx,by,GFX_ICON_SZ,GFX_ICON_SZ,13,gfx_blend(gTH_winborder,COL_WHT,30),RC_ALL);gfx_draw_icon(c,bx+GFX_ICON_SZ/2,by+GFX_ICON_SZ/2,i,COL_LGRN);int32_t tw=gfx_str_ui_w(names[i]);gfx_str_ui(c,bx+GFX_ICON_SZ/2-tw/2+1,by+GFX_ICON_SZ+4,names[i],COL(4,5,8));gfx_str_ui(c,bx+GFX_ICON_SZ/2-tw/2,by+GFX_ICON_SZ+3,names[i],(c->hover_icon==i)?COL_WHT:COL(225,232,242));}if(c->icon_drag>=0&&c->icon_drag<GFX_APP_COUNT){int i=c->icon_drag;int32_t bx=c->icon_x[i],by=c->icon_y[i];gfx_fill(c,bx-2,by-2,GFX_ICON_SZ+4,GFX_ICON_SZ+18,COL(35,50,95));gfx_fill(c,bx,by,GFX_ICON_SZ,GFX_ICON_SZ,COL(25,38,75));gfx_rect(c,bx,by,GFX_ICON_SZ,GFX_ICON_SZ,COL(90,135,220));gfx_draw_icon(c,bx+GFX_ICON_SZ/2,by+GFX_ICON_SZ/2,i,COL_WHT);int32_t tw=gfx_str_w(names[i],1);gfx_str(c,bx+GFX_ICON_SZ/2-tw/2,by+GFX_ICON_SZ+3,names[i],COL_WHT,(col_t){0,0,0,0},1);}}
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
}
}
void gfx_taskbar(gfx_ctx_t* c,efi_time_t* t){int32_t ty=(int32_t)c->h-GFX_TASKBAR_H;gfx_glass_panel(c,0,ty,(int32_t)c->w,GFX_TASKBAR_H,6,gTH_glass,145);gfx_fill(c,0,ty,(int32_t)c->w,1,gfx_blend(gTH_accent,(col_t){255,255,255,255},30));int nw=0;for(int i=0;i<c->win_cnt;i++)if(c->wins[i].active)nw++;int32_t groupW=gTB_startW+(nw>0?6+(nw-1)*gTB_winSpace+gTB_winW:0);int32_t startX=gTH_center?((int32_t)c->w-groupW)/2:4;if(startX<4)startX=4;gTB_startX=startX;gTB_winX0=startX+gTB_startW+6;col_t ab=(c->menu_open==GFX_MENU_START)?gfx_blend(gTH_accent,COL_BLK,50):gTH_accent;gfx_fill_round(c,startX,ty+4,gTB_startW,GFX_TASKBAR_H-8,6,ab,RC_ALL);gfx_str_ui(c,startX+(gTB_startW-gfx_str_ui_w("Amni"))/2,ty+12,"Amni",gTH_taskfg);int32_t wx=gTB_winX0;for(int i=0;i<c->win_cnt;i++){if(!c->wins[i].active)continue;col_t bc=(i==c->focus_idx)?gTH_accent:c->wins[i].minimized?gfx_blend(gTH_tbA,COL_BLK,55):gfx_blend(gTH_tbA,gTH_accent,70);gfx_fill_round(c,wx,ty+4,gTB_winW,GFX_TASKBAR_H-8,6,bc,RC_ALL);if(i==c->focus_idx)gfx_fill_round(c,wx+6,ty+GFX_TASKBAR_H-8,gTB_winW-12,2,2,gTH_accent,RC_ALL);gfx_str_ui(c,wx+10,ty+12,c->wins[i].title,gTH_taskfg);wx+=gTB_winSpace;}{int32_t tx=(int32_t)c->w-140;gfx_fill(c,tx-3,ty+6,1,GFX_TASKBAR_H-12,COL(50,50,58));gfx_fill(c,tx,ty+9,5,5,COL(55,175,75));gfx_str(c,tx+8,ty+7,"FS",COL(110,115,125),(col_t){0,0,0,0},1);extern uint8_t caps_lock;if(caps_lock){gfx_fill(c,tx,ty+20,5,5,COL(210,190,50));gfx_str(c,tx+8,ty+18,"CAP",COL(210,190,50),(col_t){0,0,0,0},1);}else{gfx_fill(c,tx,ty+20,5,5,COL(45,45,52));gfx_str(c,tx+8,ty+18,"cap",COL(55,55,62),(col_t){0,0,0,0},1);}{int wc=0;for(int i=0;i<c->win_cnt;i++)if(c->wins[i].active)wc++;char wcs[4]={'0'+(char)wc,0,0,0};gfx_fill(c,tx+38,ty+9,5,5,wc?COL(75,130,210):COL(45,45,52));gfx_str(c,tx+46,ty+7,wcs,COL(110,115,125),(col_t){0,0,0,0},1);gfx_str(c,tx+54,ty+7,"win",COL(85,85,95),(col_t){0,0,0,0},1);}extern uint8_t gNetUp;gfx_fill(c,tx+38,ty+20,5,5,gNetUp?COL(70,190,110):COL(45,45,52));gfx_str(c,tx+46,ty+18,gNetUp?"NET":"net",gNetUp?COL(70,190,110):COL(55,55,62),(col_t){0,0,0,0},1);{extern int coop_active_count(void);int bg=coop_active_count();if(bg>0){char bgs[4]={'0'+(char)bg,'j',0,0};gfx_fill(c,tx+76,ty+9,5,5,COL(190,150,50));gfx_str(c,tx+84,ty+7,bgs,COL(190,150,50),(col_t){0,0,0,0},1);}}}if(t){char hm[6];hm[0]='0'+t->hour/10;hm[1]='0'+t->hour%10;hm[2]=':';hm[3]='0'+t->minute/10;hm[4]='0'+t->minute%10;hm[5]=0;int32_t cw=gfx_str_w(hm,3);int32_t cx2=(int32_t)c->w-cw-14;gfx_str(c,cx2,ty+(GFX_TASKBAR_H-24)/2,hm,COL_WHT,(col_t){0,0,0,0},3);char sb2[3];sb2[0]='0'+t->second/10;sb2[1]='0'+t->second%10;sb2[2]=0;char dbuf[6];dbuf[0]='0'+t->month/10;dbuf[1]='0'+t->month%10;dbuf[2]='/';dbuf[3]='0'+t->day/10;dbuf[4]='0'+t->day%10;dbuf[5]=0;int32_t dwx=cx2-gfx_str_ui_w(dbuf)-8;if(gfx_str_ui_w(sb2)>gfx_str_ui_w(dbuf))dwx=cx2-gfx_str_ui_w(sb2)-8;gfx_str_ui(c,dwx,ty+9,dbuf,gTH_taskfg);gfx_str_ui(c,dwx,ty+(GFX_TASKBAR_H-13)-9,sb2,COL(150,156,168));}}
void gfx_topbar(gfx_ctx_t* c,efi_time_t* t){int32_t H=26,W=(int32_t)c->w;gfx_glass_panel(c,0,0,W,H,0,gTH_glass,165);gfx_fill(c,0,H-1,W,1,gfx_blend(gTH_accent,COL_BLK,30));gfx_fill_round(c,12,(H-9)/2,9,9,2,gTH_accent,RC_ALL);gfx_str_ui(c,28,(H-13)/2,"Amni-Core",COL_WHT);gfx_str_ui(c,112,(H-13)/2,"File   Edit   View   Window   Help",COL(186,192,206));int32_t rx=W-12;if(t){char ck[6];ck[0]=(char)('0'+t->hour/10);ck[1]=(char)('0'+t->hour%10);ck[2]=':';ck[3]=(char)('0'+t->minute/10);ck[4]=(char)('0'+t->minute%10);ck[5]=0;rx-=gfx_str_ui_w(ck);gfx_str_ui(c,rx,(H-13)/2,ck,COL_WHT);rx-=16;}gfx_fill_round(c,rx-11,(H-8)/2,11,8,2,COL(120,200,140),RC_ALL);rx-=18;gfx_fill_round(c,rx-12,(H-8)/2,12,8,2,gfx_blend(gTH_accent,COL_WHT,40),RC_ALL);}
void gfx_start_menu(gfx_ctx_t*c){if(c->menu_open!=GFX_MENU_START)return;static const char*items[]={"Terminal","System Info","Files","Benchmark","Settings","Notepad","Calculator","Task Manager","Image Viewer","Device Manager","Paint","Claude"};static const col_t dots[]={{80,180,100,0xFF},{220,140,80,0xFF},{60,200,220,0xFF},{200,100,200,0xFF},{200,60,140,0xFF},{180,180,45,0xFF},{220,200,60,0xFF},{40,140,220,0xFF},{160,80,200,0xFF},{80,160,80,0xFF},{220,100,60,0xFF},{255,140,40,0xFF}};int32_t n=GFX_APP_COUNT,mh=n*GFX_START_ITEM_H+10+GFX_START_HDR;int32_t mx=gTH_center?(gTB_startX+gTB_startW/2-GFX_START_W/2):6;if(mx<6)mx=6;if(mx+GFX_START_W>(int32_t)c->w-6)mx=(int32_t)c->w-GFX_START_W-6;int32_t my=(int32_t)c->h-GFX_TASKBAR_H-mh-4;gfx_shadow(c,mx,my,GFX_START_W,mh);gfx_glass_panel(c,mx,my,GFX_START_W,mh,10,gTH_glass,155);gfx_fill_round(c,mx,my,GFX_START_W,GFX_START_HDR,10,gfx_blend(gTH_accent,COL_BLK,35),RC_TOP);gfx_str_ui(c,mx+14,my+(GFX_START_HDR-14)/2,"Amni-Core",COL_WHT);for(int i=0;i<n;i++){int32_t iy=my+4+GFX_START_HDR+i*GFX_START_ITEM_H;int32_t hov=(c->mx>=mx&&c->mx<mx+GFX_START_W&&c->my>=iy&&c->my<iy+GFX_START_ITEM_H)?1:0;(hov)?gfx_fill_round(c,mx+3,iy,GFX_START_W-6,GFX_START_ITEM_H,6,gfx_blend(gTH_winbody,gTH_accent,125),RC_ALL):(void)0;(hov)?gfx_fill_round(c,mx+3,iy+4,2,GFX_START_ITEM_H-8,1,gTH_accent,RC_ALL):(void)0;gfx_draw_icon(c,mx+18,iy+GFX_START_ITEM_H/2,i,dots[i]);gfx_str_ui(c,mx+40,iy+(GFX_START_ITEM_H-13)/2,items[i],hov?COL_WHT:COL(195,202,218));}}
void gfx_ctx_menu(gfx_ctx_t*c){if(c->menu_open!=GFX_MENU_CTX)return;static const char*items[]={"New Terminal","System Info","Files","Settings","Refresh"};int n=5;int32_t mh=n*GFX_CTX_ITEM_H+6;int32_t mx=c->ctx_x,my=c->ctx_y;(mx+GFX_CTX_W>(int32_t)c->w)?(mx=(int32_t)c->w-GFX_CTX_W):(void)0;(my+mh>(int32_t)c->h-GFX_TASKBAR_H)?(my=(int32_t)c->h-GFX_TASKBAR_H-mh):(void)0;gfx_shadow(c,mx,my,GFX_CTX_W,mh);gfx_glass_panel(c,mx,my,GFX_CTX_W,mh,8,gTH_glass,150);for(int i=0;i<n;i++){int32_t iy=my+3+i*GFX_CTX_ITEM_H;int32_t hov=(c->mx>=mx&&c->mx<mx+GFX_CTX_W&&c->my>=iy&&c->my<iy+GFX_CTX_ITEM_H)?1:0;(hov)?gfx_fill_round(c,mx+2,iy,GFX_CTX_W-4,GFX_CTX_ITEM_H,5,gfx_blend(gTH_winbody,gTH_accent,105),RC_ALL):(void)0;gfx_str_ui(c,mx+10,iy+(GFX_CTX_ITEM_H-13)/2,items[i],hov?COL_WHT:COL(190,196,210));}}
void gfx_win_ctx_menu(gfx_ctx_t*c){if(c->menu_open!=GFX_MENU_WIN_CTX)return;static const char*items[]={"Close","Minimize","Maximize","Snap Left","Snap Right"};int n=5;int32_t mh=n*GFX_CTX_ITEM_H+6;int32_t mx=c->ctx_x,my=c->ctx_y;(mx+GFX_CTX_W>(int32_t)c->w)?(mx=(int32_t)c->w-GFX_CTX_W):(void)0;(my+mh>(int32_t)c->h-GFX_TASKBAR_H)?(my=(int32_t)c->h-GFX_TASKBAR_H-mh):(void)0;gfx_shadow(c,mx,my,GFX_CTX_W,mh);gfx_glass_panel(c,mx,my,GFX_CTX_W,mh,8,gTH_glass,150);for(int i=0;i<n;i++){int32_t iy=my+3+i*GFX_CTX_ITEM_H;int32_t hov=(c->mx>=mx&&c->mx<mx+GFX_CTX_W&&c->my>=iy&&c->my<iy+GFX_CTX_ITEM_H)?1:0;(hov)?gfx_fill_round(c,mx+2,iy,GFX_CTX_W-4,GFX_CTX_ITEM_H,5,gfx_blend(gTH_winbody,gTH_accent,105),RC_ALL):(void)0;col_t ic=(i==0)?COL_RED:(i==1)?COL_YEL:(i==2)?COL_GRN:COL_LBLU;gfx_fill_round(c,mx+6,iy+(GFX_CTX_ITEM_H-6)/2,6,6,2,ic,RC_ALL);gfx_str_ui(c,mx+16,iy+(GFX_CTX_ITEM_H-13)/2,items[i],hov?COL_WHT:COL(190,196,210));}}
int gfx_win_open(gfx_ctx_t* c,const char* title,int32_t x,int32_t y,int32_t w,int32_t h,uint8_t app_id,col_t tbar){
if(c->win_cnt>=GFX_MAX_WIN)return -1;
int idx=c->win_cnt++;
win_t*wi=&c->wins[idx];
wi->active=1;wi->focused=1;wi->dragging=0;wi->minimized=0;wi->maximized=0;wi->resizing=0;
wi->x=x;wi->y=y;wi->w=w;wi->h=h;
wi->rx=x;wi->ry=y;wi->rw=w;wi->rh=h;
wi->drag_ox=0;wi->drag_oy=0;
wi->tbar_col=tbar;wi->title=title;wi->app_id=app_id;
for(int i=0;i<c->win_cnt-1;i++)c->wins[i].focused=0;
c->focus_idx=idx;
c->z_order[idx]=(int8_t)idx;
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
void gfx_win_draw(gfx_ctx_t* c,int idx){win_t*w=&c->wins[idx];if(!w->active||w->minimized)return;int32_t R=10;if(c->visual_fx_enabled)gfx_shadow(c,w->x,w->y,w->w,w->h);gfx_glass_panel(c,w->x,w->y,w->w,w->h,R,gTH_glass,165);gfx_glass_panel(c,w->x,w->y,w->w,GFX_TITLEBAR_H,R,(col_t){30,26,32,0},120);gfx_glass_rim(c,w->x,w->y,w->w,GFX_TITLEBAR_H,R,(col_t){255,255,255,255});if(w->focused)gfx_fill(c,w->x+2,w->y+1,w->w-4,2,gfx_blend(gTH_accent,(col_t){255,255,255,255},40));char tt[48];int tn=0;while(w->title[tn]&&tn<47){tt[tn]=w->title[tn];tn++;}tt[tn]=0;int32_t tmax=w->w-12-70;if(tmax<6)tmax=6;while(tn>0&&gfx_str_ui_w(tt)>tmax){tt[--tn]=0;}gfx_str_ui(c,w->x+12,w->y+(GFX_TITLEBAR_H-15)/2,tt,COL_WHT);int32_t ds=12,dty=w->y+(GFX_TITLEBAR_H-ds)/2,cdx=w->x+w->w-19,mdx=w->x+w->w-43,ndx=w->x+w->w-67;int hc=(c->mx>=cdx-3&&c->mx<cdx+ds+3&&c->my>=dty-3&&c->my<dty+ds+3)?1:0;int hm=(c->mx>=mdx-3&&c->mx<mdx+ds+3&&c->my>=dty-3&&c->my<dty+ds+3)?1:0;int hn=(c->mx>=ndx-3&&c->mx<ndx+ds+3&&c->my>=dty-3&&c->my<dty+ds+3)?1:0;col_t dc=COL(237,106,94),dm=COL(98,197,84),dn=COL(245,191,79);gfx_fill_round(c,ndx,dty,ds,ds,ds/2,hn?gfx_blend(dn,COL_WHT,60):dn,RC_ALL);gfx_rect_round(c,ndx,dty,ds,ds,ds/2,gfx_blend(dn,COL_BLK,55),RC_ALL);gfx_fill_round(c,ndx+2,dty+1,ds-6,3,1,gfx_blend(dn,COL_WHT,110),RC_ALL);gfx_fill_round(c,mdx,dty,ds,ds,ds/2,hm?gfx_blend(dm,COL_WHT,60):dm,RC_ALL);gfx_rect_round(c,mdx,dty,ds,ds,ds/2,gfx_blend(dm,COL_BLK,55),RC_ALL);gfx_fill_round(c,mdx+2,dty+1,ds-6,3,1,gfx_blend(dm,COL_WHT,110),RC_ALL);gfx_fill_round(c,cdx,dty,ds,ds,ds/2,hc?gfx_blend(dc,COL_WHT,60):dc,RC_ALL);gfx_rect_round(c,cdx,dty,ds,ds,ds/2,gfx_blend(dc,COL_BLK,55),RC_ALL);gfx_fill_round(c,cdx+2,dty+1,ds-6,3,1,gfx_blend(dc,COL_WHT,110),RC_ALL);if(w->focused){gfx_rect_round(c,w->x-3,w->y-3,w->w+6,w->h+6,R+3,gfx_blend(gTH_winbody,gTH_accent,55),RC_ALL);gfx_rect_round(c,w->x-1,w->y-1,w->w+2,w->h+2,R+1,gfx_blend(gTH_winbody,gTH_accent,130),RC_ALL);}gfx_rect_round(c,w->x,w->y,w->w,w->h,R,w->focused?gTH_winborder:COL(45,45,52),RC_ALL);int32_t rx=w->x+w->w-11,ry=w->y+w->h-11;gfx_line(c,rx+1,ry+9,rx+9,ry+1,COL(140,140,150));gfx_line(c,rx+4,ry+9,rx+9,ry+4,COL(140,140,150));gfx_line(c,rx+7,ry+9,rx+9,ry+7,COL(140,140,150));}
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
