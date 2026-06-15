extern void* xcb_connect(const char*, int*);
extern int xcb_connection_has_error(void*);
extern unsigned xcb_generate_id(void*);
extern unsigned xcb_create_window(void* c, unsigned char depth, unsigned wid, unsigned parent, short x, short y, unsigned short w, unsigned short h, unsigned short bw, unsigned short cls, unsigned visual, unsigned mask, const void* vals);
extern unsigned xcb_create_gc(void* c, unsigned cid, unsigned drawable, unsigned mask, const void* vals);
extern unsigned xcb_map_window(void* c, unsigned win);
extern unsigned xcb_image_text_8(void* c, unsigned char len, unsigned drawable, unsigned gc, short x, short y, const char* s);
extern unsigned xcb_poly_text_8(void* c, unsigned drawable, unsigned gc, short x, short y, unsigned text_len, const unsigned char* text);
extern unsigned xcb_open_font(void* c, unsigned fid, unsigned short name_len, const char* name);
extern unsigned xcb_query_font(void* c, unsigned font);
extern void* xcb_query_font_reply(void* c, unsigned cookie, void** e);
extern int xcb_flush(void* c);
extern unsigned xcb_get_input_focus(void* c);
extern void* xcb_get_input_focus_reply(void* c, unsigned cookie, void** e);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
static void dec(int v){ char b[8]; int n=0; if(v<0){sw("-");v=-v;} if(!v)b[n++]='0'; while(v){b[n++]=(char)('0'+v%10);v/=10;} char o[10]; int k=0; while(n)o[k++]=b[--n]; o[k++]='\n'; o[k]=0; sw(o); }
int main(void){
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("XT-ERR\n"); return 1; }
    sw("XT-CONN\n");
    unsigned root=0x26b, visual=0x21;
    unsigned win=xcb_generate_id(c);
    unsigned wvals[1]={0xFFF0F0F0u};
    xcb_create_window(c,24,win,root,0,0,420,160,0,1,visual,0x2,wvals);
    unsigned gc=xcb_generate_id(c);
    unsigned gvals[1]={0xFF000000u};
    xcb_create_gc(c,gc,win,0x4,gvals);
    xcb_map_window(c,win);
    xcb_flush(c); sw("XT-WIN\n");
    unsigned fid=xcb_generate_id(c);
    xcb_open_font(c,fid,5,"fixed");
    void* e=0;
    unsigned qck=xcb_query_font(c,fid); unsigned char* qr=(unsigned char*)xcb_query_font_reply(c,qck,&e);
    if(qr){ short asc=*(short*)(void*)(qr+52); sw("XT-QFONT-ascent="); dec((int)asc); } else sw("XT-QFONT-NULL\n");
    const char* a="ImageText8 (op76): 0123456789";
    xcb_image_text_8(c,(unsigned char)29,win,gc,12,40,a);
    const char* b="PolyText8 (op74): ABCxyz!";
    unsigned char tb[64]; int bl=0; while(b[bl])bl++; unsigned char buf[80]; buf[0]=(unsigned char)bl; buf[1]=0; for(int i=0;i<bl;i++)buf[2+i]=(unsigned char)b[i]; (void)tb;
    xcb_poly_text_8(c,win,gc,12,90,(unsigned)(2+bl),buf);
    xcb_flush(c); sw("XT-TEXT\n");
    unsigned ck=xcb_get_input_focus(c); void* r=xcb_get_input_focus_reply(c,ck,&e); sw(r?"XT-SYNC-OK\n":"XT-SYNC-NULL\n");
    sw("XT-DONE\n");
    for(;;){ unsigned fk=xcb_get_input_focus(c); void* fr=xcb_get_input_focus_reply(c,fk,&e); if(!fr)break; }
    return 0;
}
