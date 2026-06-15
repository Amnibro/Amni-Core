extern void* xcb_connect(const char*, int*);
extern int xcb_connection_has_error(void*);
extern unsigned xcb_generate_id(void*);
extern unsigned xcb_create_window(void* c, unsigned char depth, unsigned wid, unsigned parent, short x, short y, unsigned short w, unsigned short h, unsigned short bw, unsigned short cls, unsigned visual, unsigned mask, const void* vals);
extern unsigned xcb_create_gc(void* c, unsigned cid, unsigned drawable, unsigned mask, const void* vals);
extern unsigned xcb_map_window(void* c, unsigned win);
extern unsigned xcb_put_image(void* c, unsigned char format, unsigned drawable, unsigned gc, unsigned short w, unsigned short h, short dx, short dy, unsigned char left_pad, unsigned char depth, unsigned data_len, const void* data);
extern int xcb_flush(void* c);
extern unsigned xcb_get_input_focus(void* c);
extern void* xcb_get_input_focus_reply(void* c, unsigned cookie, void** e);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
#define IW 200
#define IH 150
static unsigned char img[IW*IH*4];
int main(void){
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("XP-ERR\n"); return 1; }
    sw("XP-CONN\n");
    unsigned root=0x26b, visual=0x21;
    unsigned win=xcb_generate_id(c);
    unsigned wvals[1]={0xFF101820u};
    xcb_create_window(c,24,win,root,0,0,400,300,0,1,visual,0x2,wvals);
    unsigned gc=xcb_generate_id(c);
    unsigned gvals[1]={0xFFFFFFFFu};
    xcb_create_gc(c,gc,win,0x4,gvals);
    xcb_map_window(c,win);
    xcb_flush(c); sw("XP-WIN\n");
    for(int y=0;y<IH;y++)for(int x=0;x<IW;x++){ unsigned char* sp=img+(y*IW+x)*4; sp[0]=(unsigned char)(x*255/IW); sp[1]=(unsigned char)(y*255/IH); sp[2]=128; sp[3]=255; }
    xcb_put_image(c,2,win,gc,IW,IH,40,40,0,24,IW*IH*4,img);
    xcb_flush(c); sw("XP-PUT\n");
    void* e=0;
    unsigned ck=xcb_get_input_focus(c); void* r=xcb_get_input_focus_reply(c,ck,&e);
    sw(r?"XP-SYNC-OK\n":"XP-SYNC-NULL\n");
    sw("XP-DONE\n");
    for(;;){ unsigned fk=xcb_get_input_focus(c); void* fr=xcb_get_input_focus_reply(c,fk,&e); if(!fr)break; }
    return 0;
}
