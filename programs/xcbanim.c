extern void* xcb_connect(const char*, int*);
extern int xcb_connection_has_error(void*);
extern unsigned xcb_generate_id(void*);
extern unsigned xcb_create_window(void*,unsigned char,unsigned,unsigned,short,short,unsigned short,unsigned short,unsigned short,unsigned short,unsigned,unsigned,const void*);
extern unsigned xcb_create_gc(void*,unsigned,unsigned,unsigned,const void*);
extern unsigned xcb_map_window(void*,unsigned);
extern unsigned xcb_put_image(void*,unsigned char,unsigned,unsigned,unsigned short,unsigned short,short,short,unsigned char,unsigned char,unsigned,const void*);
extern int xcb_flush(void*);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
static void swn(int v){char b[12];int i=0;if(!v)b[i++]='0';while(v){b[i++]=(char)('0'+v%10);v/=10;}char o[14];int k=0;while(i)o[k++]=b[--i];o[k++]='\n';o[k]=0;sw(o);}
#define W 200
#define H 140
static unsigned img[W*H];
int main(void){
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("ANIM-ERR\n"); return 1; }
    unsigned win=xcb_generate_id(c), gc=xcb_generate_id(c);
    unsigned vals[1]={0x0A1020};
    xcb_create_window(c,0,win,0x26b,90,90,W,H,0,1,0x21,0x2,vals);
    xcb_create_gc(c,gc,win,0,0);
    xcb_map_window(c,win);
    sw("ANIM-MAP\n");
    int f=0;
    for(;;){
        int bx=(f*3)%(W-40), by=(int)((H-30)/2+((f%60<30)?(f%30):(30-f%30)));
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){ unsigned r=(unsigned)(x*200)/W,g=(unsigned)(y*200)/H,b=60; img[y*W+x]=(r<<16)|(g<<8)|b; }
        for(int y=0;y<30;y++)for(int x=0;x<40;x++){ int px=bx+x,py=by+y; if(px>=0&&px<W&&py>=0&&py<H)img[py*W+px]=0xFFD040; }
        xcb_put_image(c,2,win,gc,W,H,0,0,0,24,W*H*4,(const void*)img);
        xcb_flush(c);
        f++;
        if((f%30)==0)swn(f);
        for(volatile long i=0;i<3000000;i++){}
    }
    return 0;
}
