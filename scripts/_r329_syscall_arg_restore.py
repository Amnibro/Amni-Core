#!/usr/bin/env python3
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
p=root/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
old=(
'movq %rsp, g_lx_guest_rsp(%rip)\\n\\t"\n'
'"movq %rbx, -136(%rsp)\\n\\t movq %rbp, -144(%rsp)\\n\\t movq %r12, -152(%rsp)\\n\\t movq %r13, -160(%rsp)\\n\\t movq %r14, -168(%rsp)\\n\\t movq %r15, -176(%rsp)\\n\\t"\n'
'"movslq g_lx_cur_idx(%rip), %rax\\n\\t incq %rax\\n\\t shlq $16, %rax\\n\\t leaq g_lx_kstacks(%rip), %r11\\n\\t addq %rax, %r11\\n\\t addq $65536, %r11\\n\\t andq $-16, %r11\\n\\t subq $32, %r11\\n\\t movq %r11, %rsp\\n\\t call amni_linux_syscall0\\n\\t"\n'
'"movq g_lx_guest_rsp(%rip), %rsp\\n\\t"\n'
'"movq -136(%rsp), %rbx\\n\\t movq -144(%rsp), %rbp\\n\\t movq -152(%rsp), %r12\\n\\t movq -160(%rsp), %r13\\n\\t movq -168(%rsp), %r14\\n\\t movq -176(%rsp), %r15\\n\\t"\n'
'"movq g_lx_result(%rip), %rax\\n\\t"\n'
'"movq g_lx_a0(%rip), %rdi\\n\\t movq g_lx_a1(%rip), %rsi\\n\\t movq g_lx_a2(%rip), %rdx\\n\\t"\n'
'"movq g_lx_a3(%rip), %r10\\n\\t movq g_lx_a4(%rip), %r8\\n\\t movq g_lx_a5(%rip), %r9\\n\\t"\n'
)
new=(
'movq %rsp, g_lx_guest_rsp(%rip)\\n\\t"\n'
'"movq %rbx, -136(%rsp)\\n\\t movq %rbp, -144(%rsp)\\n\\t movq %r12, -152(%rsp)\\n\\t movq %r13, -160(%rsp)\\n\\t movq %r14, -168(%rsp)\\n\\t movq %r15, -176(%rsp)\\n\\t"\n'
'"movq %rdi, -184(%rsp)\\n\\t movq %rsi, -192(%rsp)\\n\\t movq %rdx, -200(%rsp)\\n\\t movq %r10, -208(%rsp)\\n\\t movq %r8, -216(%rsp)\\n\\t movq %r9, -224(%rsp)\\n\\t"\n'
'"movslq g_lx_cur_idx(%rip), %rax\\n\\t incq %rax\\n\\t shlq $16, %rax\\n\\t leaq g_lx_kstacks(%rip), %r11\\n\\t addq %rax, %r11\\n\\t addq $65536, %r11\\n\\t andq $-16, %r11\\n\\t subq $32, %r11\\n\\t movq %r11, %rsp\\n\\t call amni_linux_syscall0\\n\\t"\n'
'"movq g_lx_guest_rsp(%rip), %rsp\\n\\t"\n'
'"movq -136(%rsp), %rbx\\n\\t movq -144(%rsp), %rbp\\n\\t movq -152(%rsp), %r12\\n\\t movq -160(%rsp), %r13\\n\\t movq -168(%rsp), %r14\\n\\t movq -176(%rsp), %r15\\n\\t"\n'
'"movq g_lx_result(%rip), %rax\\n\\t"\n'
'"movq -184(%rsp), %rdi\\n\\t movq -192(%rsp), %rsi\\n\\t movq -200(%rsp), %rdx\\n\\t"\n'
'"movq -208(%rsp), %r10\\n\\t movq -216(%rsp), %r8\\n\\t movq -224(%rsp), %r9\\n\\t"\n'
)
if old not in t:
    print("FAIL asm")
    i=t.find("movq %rsp, g_lx_guest_rsp")
    print(repr(t[i:i+200]))
    sys.exit(1)
t=t.replace(old,new,1)
o2='if(g_wine_test&&g_lx_ser){ const char* m="[R293-QIP cls="; while(*m)g_lx_ser(*m++); lxhex(cls); const char* m2=" len="; while(*m2)g_lx_ser(*m2++); lxhex(len); const char* m3=" buf="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)(uintptr_t)buf); g_lx_ser(\']\'); }'
n2=('if(g_wine_test&&g_lx_ser){ const char* m="[R329-QIP cls="; while(*m)g_lx_ser(*m++); lxhex(cls);'
' const char* m2=" len="; while(*m2)g_lx_ser(*m2++); lxhex(len); const char* m3=" buf="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)(uintptr_t)buf);'
' const char* m4=" a1="; while(*m4)g_lx_ser(*m4++); lxhex(g_lx_a1); g_lx_ser(\']\'); }')
if o2 in t:
    t=t.replace(o2,n2,1)
    print("OK qip log")
else:
    print("WARN qip log missing", t.find("R293-QIP"))
t=t.replace("[R328-QIP-IMG]","[R329-QIP-IMG]",1)
t=t.replace("[R328-QIP-IMG-LEN]","[R329-QIP-IMG-LEN]",1)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r329", t.count("-184(%rsp)"), t.count("R329-QIP"))
