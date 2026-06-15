extern void* xcb_connect(const char*, int*);
extern int xcb_connection_has_error(void*);
extern unsigned xcb_generate_id(void*);
extern unsigned xcb_create_window(void*,unsigned char,unsigned,unsigned,short,short,unsigned short,unsigned short,unsigned short,unsigned short,unsigned,unsigned,const void*);
extern unsigned xcb_map_window(void*,unsigned);
extern int xcb_flush(void*);
extern void* xcb_wait_for_event(void*);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
int main(void){
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("EV-ERR\n"); return 1; }
    unsigned win=xcb_generate_id(c);
    unsigned vals[2]={0x203040, 0x1u|0x4u|0x40u};
    xcb_create_window(c,0,win,0x26b,100,100,300,200,0,1,0x21,0x2u|0x800u,vals);
    xcb_map_window(c,win);
    xcb_flush(c);
    sw("EVWAIT\n");
    for(;;){ unsigned char* e=(unsigned char*)xcb_wait_for_event(c); if(e){ unsigned t=e[0]&0x7f; char m[6]; m[0]='E';m[1]='V';m[2]=(char)('0'+(t/10)%10);m[3]=(char)('0'+t%10);m[4]='\n';m[5]=0; sw(m); } }
    return 0;
}
