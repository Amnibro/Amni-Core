extern void* xcb_connect(const char*, int*);
extern int xcb_connection_has_error(void*);
extern unsigned xcb_generate_id(void*);
extern unsigned xcb_create_window(void*,unsigned char,unsigned,unsigned,short,short,unsigned short,unsigned short,unsigned short,unsigned short,unsigned,unsigned,const void*);
extern unsigned xcb_change_property(void*,unsigned char,unsigned,unsigned,unsigned,unsigned char,unsigned,const void*);
extern unsigned xcb_map_window(void*,unsigned);
extern int xcb_flush(void*);
extern void* xcb_wait_for_event(void*);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
int main(void){
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("TITLE-ERR\n"); return 1; }
    unsigned win=xcb_generate_id(c);
    unsigned vals[1]={0x203040};
    xcb_create_window(c,0,win,0x26b,120,120,300,180,0,1,0x21,0x2,vals);
    const char* title="Amni Rocks Rao";
    int tl=0; while(title[tl])tl++;
    xcb_change_property(c,0,win,39,31,8,(unsigned)tl,title);
    xcb_map_window(c,win);
    xcb_flush(c);
    sw("TITLE-OK\n");
    for(;;){ void* e=xcb_wait_for_event(c); (void)e; }
    return 0;
}
