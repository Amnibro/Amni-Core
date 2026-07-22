from pathlib import Path
root = Path(__file__).resolve().parents[1]
ep = root / "src" / "kernel" / "efi_syscalls.c"
t = ep.read_text(encoding="utf-8", errors="replace")
if "R305-DE-SKIP" in t:
    print("already patched efi")
else:
    needle = "void amni_ud_install(void){\n  if(g_ud_installed)return;g_ud_installed=1;\n  struct __attribute__((packed)){uint16_t limit;uint64_t base;} idtr;__asm__ volatile(\"sidt %0\":\"=m\"(idtr));\n  uint8_t* gate=(uint8_t*)(uintptr_t)idtr.base+6*16;\n  uint64_t my=(uint64_t)(uintptr_t)&amni_ud_isr;\n  uint64_t cr0;__asm__ volatile(\"mov %%cr0,%0\":\"=r\"(cr0));__asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0&~0x10000ull):\"memory\");\n  *(uint16_t*)(gate+0)=(uint16_t)(my&0xFFFF);*(uint16_t*)(gate+6)=(uint16_t)((my>>16)&0xFFFF);*(uint32_t*)(gate+8)=(uint32_t)(my>>32);\n  __asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0):\"memory\");\n  if(g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m=\"[#UD hook installed]\\r\\n\";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}\n}"
    if needle not in t:
        # try flexible find
        i = t.find("void amni_ud_install(void)")
        print("ud_install at", i)
        print(repr(t[i:i+500]))
        raise SystemExit("ud_install needle missing")
    de = r'''void amni_ud_install(void){
  if(g_ud_installed)return;g_ud_installed=1;
  struct __attribute__((packed)){uint16_t limit;uint64_t base;} idtr;__asm__ volatile("sidt %0":"=m"(idtr));
  uint8_t* gate=(uint8_t*)(uintptr_t)idtr.base+6*16;
  uint64_t my=(uint64_t)(uintptr_t)&amni_ud_isr;
  uint64_t cr0;__asm__ volatile("mov %%cr0,%0":"=r"(cr0));__asm__ volatile("mov %0,%%cr0"::"r"(cr0&~0x10000ull):"memory");
  *(uint16_t*)(gate+0)=(uint16_t)(my&0xFFFF);*(uint16_t*)(gate+6)=(uint16_t)((my>>16)&0xFFFF);*(uint32_t*)(gate+8)=(uint32_t)(my>>32);
  __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
  if(g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[#UD hook installed]\r\n";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}
}
static int g_de_installed=0;
uint64_t amni_de_fix(uint64_t* f){
  uint64_t rip=f[10]; uint8_t* ip=(uint8_t*)(uintptr_t)rip; if(!ip||rip<0x1000ull||rip>=0x800000000000ull)return 0;
  int p=0,rexB=0,rexW=0; if((ip[p]&0xF0)==0x40){rexW=(ip[p]>>3)&1;rexB=ip[p]&1;p++;}
  if(ip[p++]!=0xF7)return 0; uint8_t m=ip[p++]; int op=(m>>3)&7; if(op!=6&&op!=7)return 0; if((m>>6)!=3)return 0;
  int rn=(m&7)+(rexB?8:0); uint64_t divv=0;
  divv=(rn==0)?f[8]:(rn==1)?f[7]:(rn==2)?f[6]:(rn==4)?f[4]:(rn==5)?f[5]:(rn==6)?0:(rn==7)?f[9]:(rn==8)?f[3]:(rn==9)?f[2]:(rn==10)?f[1]:(rn==11)?f[0]:0;
  if(!rexW)divv&=0xffffffffull; if(divv)return 0;
  f[8]=0; f[6]=0; f[10]=rip+(uint64_t)p;
  if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int dc=0;if(dc++<40){const char* s="[R305-DE-SKIP rip=";for(int z=0;s[z];z++)g_syscall_ctx->ser_putc(s[z]);for(int z=44;z>=0;z-=4){int d=(int)((rip>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}const char* s2=" rn=";for(int z=0;s2[z];z++)g_syscall_ctx->ser_putc(s2[z]);g_syscall_ctx->ser_putc((char)('0'+(rn%10)));g_syscall_ctx->ser_putc(']');}}
  return 1;
}
extern void amni_de_isr(void);
__asm__(".globl amni_de_isr\namni_de_isr:\n  push %rbp\n  push %rax\n  push %rcx\n  push %rdx\n  push %rsi\n  push %rdi\n  push %r8\n  push %r9\n  push %r10\n  push %r11\n  mov %rsp,%rdi\n  mov %rsp,%rbp\n  and $-16,%rsp\n  sub $32,%rsp\n  call amni_de_fix\n  mov %rbp,%rsp\n  test %rax,%rax\n  jz 1f\n  pop %r11\n  pop %r10\n  pop %r9\n  pop %r8\n  pop %rdi\n  pop %rsi\n  pop %rdx\n  pop %rcx\n  pop %rax\n  pop %rbp\n  iretq\n1:\n  cli\n2:\n  hlt\n  jmp 2b\n");
void amni_de_install(void){
  if(g_de_installed)return;g_de_installed=1;
  struct __attribute__((packed)){uint16_t limit;uint64_t base;} idtr;__asm__ volatile("sidt %0":"=m"(idtr));
  uint8_t* gate=(uint8_t*)(uintptr_t)idtr.base+0*16;
  uint64_t my=(uint64_t)(uintptr_t)&amni_de_isr;
  uint64_t cr0;__asm__ volatile("mov %%cr0,%0":"=r"(cr0));__asm__ volatile("mov %0,%%cr0"::"r"(cr0&~0x10000ull):"memory");
  *(uint16_t*)(gate+0)=(uint16_t)(my&0xFFFF);*(uint16_t*)(gate+6)=(uint16_t)((my>>16)&0xFFFF);*(uint32_t*)(gate+8)=(uint32_t)(my>>32);
  gate[4]=(uint8_t)((gate[4]&~0x07)|0x01);
  __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
  if(g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R305-DE hook]\r\n";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}
}'''
    t = t.replace(needle, de, 1)
    # bulk: multi-shot dense cursor instead of one-shot 8GB sparse
    oldb = """            static int bulk=0;
            if(!bulk){ bulk=1; uint64_t top=cr2&~0x1FFFFFull; uint64_t bot=0x100000000ull; uint64_t span=0x200000ull*4096ull; uint64_t n=0,f=0;
              for(uint64_t v=top;;){ if(amni_map_zero_ro2m(v)==0)n++; else f++;
                if(v<bot+span){ if(v>bot)amni_map_zero_ro2m(bot+0x1FFFFFull); break; }
                v-=span; if(n+f>4096ull)break; }
              if(g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m=\"[R304-BULK n=\";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);
                for(int z=28;z>=0;z-=4){int d=(int)((n>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
                const char* m2=\" f=\";for(int z=0;m2[z];z++)g_syscall_ctx->ser_putc(m2[z]);
                for(int z=28;z>=0;z-=4){int d=(int)((f>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
                g_syscall_ctx->ser_putc(']');}
              g_lazy_faults++; g_reent=0; return 1; }"""
    newb = """            static uint64_t bulk_cur=0; uint64_t bot=0x100000000ull; uint64_t span=0x200000ull*4096ull;
            if(!bulk_cur||cr2>bulk_cur) bulk_cur=cr2&~0x1FFFFFull;
            if(bulk_cur>=bot){ uint64_t n=0,f=0; uint64_t v=bulk_cur;
              for(int k=0;k<32&&v>=bot;k++){ if(amni_map_zero_ro2m(v)==0)n++; else f++; if(v<bot+span){v=bot;break;} v-=span; }
              bulk_cur=v;
              if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int bc=0;if(bc++<80){const char* m=\"[R305-BULK n=\";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);
                for(int z=28;z>=0;z-=4){int d=(int)((n>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
                const char* m2=\" f=\";for(int z=0;m2[z];z++)g_syscall_ctx->ser_putc(m2[z]);
                for(int z=28;z>=0;z-=4){int d=(int)((f>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
                const char* m3=\" cur=\";for(int z=0;m3[z];z++)g_syscall_ctx->ser_putc(m3[z]);
                for(int z=44;z>=0;z-=4){int d=(int)((bulk_cur>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
                g_syscall_ctx->ser_putc(']');}}
              g_lazy_faults++; g_reent=0; return 1; }"""
    if oldb not in t:
        print("bulk needle missing, try count R304", t.count("R304-BULK"))
        i=t.find("R304-BULK")
        print(repr(t[i-200:i+300]))
        raise SystemExit("bulk missing")
    t=t.replace(oldb,newb,1)
    ep.write_text(t,encoding="utf-8")
    print("efi patched", "R305-DE" , t.count("R305-DE"), "R305-BULK", t.count("R305-BULK"), "bal", sum(1 if c=='{' else -1 if c=='}' else 0 for c in t))

# efi_main: call amni_de_install next to ud
em = root / "src" / "kernel" / "efi_main.c"
et = em.read_text(encoding="utf-8", errors="replace")
if "amni_de_install" in et:
    print("efi_main already has de_install")
else:
    old = "{extern void amni_ud_install(void);amni_ud_install();}"
    new = "{extern void amni_ud_install(void);amni_ud_install();}{extern void amni_de_install(void);amni_de_install();}"
    if old not in et:
        # find ud_install call
        i = et.find("amni_ud_install")
        print("context", repr(et[i-80:i+80]))
        raise SystemExit("efi_main needle")
    et = et.replace(old, new, 1)
    em.write_text(et, encoding="utf-8")
    print("efi_main de_install ok", et.count("amni_de_install"))
