extern int SDL_Init(unsigned);
extern int SDL_setenv(const char*, const char*, int);
extern void* SDL_CreateWindow(const char*, int, int, int, int, unsigned);
extern void* SDL_CreateRenderer(void*, int, unsigned);
extern int SDL_SetRenderDrawColor(void*, unsigned char, unsigned char, unsigned char, unsigned char);
extern int SDL_RenderClear(void*);
extern void SDL_RenderPresent(void*);
extern void SDL_Delay(unsigned);
extern const char* SDL_GetError(void);
extern void SDL_Quit(void);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
static void emsg(const char* tag){ sw(tag); const char* e=SDL_GetError(); sw(" err="); sw(e?e:"(null)"); sw("\n"); }
int main(void){
    SDL_setenv("SDL_VIDEODRIVER","x11",1);
    if(SDL_Init(0x20)<0){ emsg("SDL-INIT-FAIL"); return 1; }
    sw("SDL-INIT-OK\n");
    void* win=SDL_CreateWindow("AmniSDL",0x1FFF0000,0x1FFF0000,400,300,0x4);
    if(!win){ emsg("SDL-WIN-FAIL"); SDL_Quit(); return 1; }
    sw("SDL-WIN-OK\n");
    void* r=SDL_CreateRenderer(win,-1,0x1);
    if(!r){ emsg("SDL-REN-FAIL"); SDL_Quit(); return 1; }
    sw("SDL-REN-OK\n");
    for(int i=0;i<8;i++){ SDL_SetRenderDrawColor(r,(unsigned char)(40+i*20),80,200,255); SDL_RenderClear(r); SDL_RenderPresent(r); SDL_Delay(120); }
    sw("SDL-OK\n");
    SDL_Quit();
    return 0;
}
