extern void* xcb_connect(const char*, int*);
extern int xcb_connection_has_error(void*);
extern unsigned xcb_generate_id(void*);
extern unsigned xcb_create_window(void*,unsigned char,unsigned,unsigned,short,short,unsigned short,unsigned short,unsigned short,unsigned short,unsigned,unsigned,const void*);
extern unsigned xcb_create_gc(void*,unsigned,unsigned,unsigned,const void*);
extern unsigned xcb_change_gc(void*,unsigned,unsigned,const void*);
extern unsigned xcb_map_window(void*,unsigned);
extern unsigned xcb_poly_fill_rectangle(void*,unsigned,unsigned,unsigned,const void*);
extern int xcb_flush(void*);
extern void* xcb_wait_for_event(void*);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
struct rect{ short x,y; unsigned short w,h; };
int main(void){
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("KEY-ERR\n"); return 1; }
    unsigned win=xcb_generate_id(c), gc=xcb_generate_id(c);
    unsigned vals[2]={0x202028, 0x1u|0x8000u};
    xcb_create_window(c,0,win,0x26b,100,100,300,200,0,1,0x21,0x2u|0x800u,vals);
    xcb_create_gc(c,gc,win,0,0);
    xcb_map_window(c,win);
    xcb_flush(c);
    sw("KEYWAIT\n");
    unsigned colors[6]={0xE04040,0x40E040,0x4060F0,0xF0D040,0xE040E0,0x40E0E0};
    int ci=0;
    for(;;){ unsigned char* e=(unsigned char*)xcb_wait_for_event(c); if(!e)continue; unsigned t=e[0]&0x7f; if(t==2){ ci=(ci+1)%6; unsigned col=colors[ci]; xcb_change_gc(c,gc,0x4u,&col); struct rect r={0,0,300,200}; xcb_poly_fill_rectangle(c,win,gc,1,&r); xcb_flush(c); sw("KEYFILL\n"); } }
    return 0;
}
