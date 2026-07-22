from pathlib import Path
p=Path(__file__).resolve().parents[1]/"src/kernel/linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
old="if(g_wine_test&&rr==0x40&&a0>=3&&a0<16&&a1&&av++<40&&g_lx_ser){ const uint8_t* b=(const uint8_t*)(uintptr_t)a1; unsigned rs=*(const unsigned*)(const void*)(b+4); if(rs&&rs<0x1000u){ extern int64_t amni_efi_pipe_avail(int); int64_t avl=amni_efi_pipe_avail((int)a0); const char* m=\"[RPL-AVAIL fd=\"; while(*m)g_lx_ser(*m++); lxhex(a0); const char* m2=\" rs=\"; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)rs); const char* m3=\" av=\"; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)avl); g_lx_ser(']'); if(avl>=(int64_t)rs&&rs>0&&rs<=2048){ uint8_t tmp[2048]; int64_t got=(g_lx_api&&g_lx_api->sys_read)?(int64_t)g_lx_api->sys_read((int)a0,tmp,rs):0; if(got==(int64_t)rs){ extern void reply_stash_put(int,const uint8_t*,unsigned); reply_stash_put((int)a0,tmp,(unsigned)rs); void* rd=*(void**)(void*)((char*)(uintptr_t)a1+72); if(rd){ unsigned char* d=(unsigned char*)rd; for(unsigned zi=0;zi<rs;zi++)d[zi]=tmp[zi]; const char* mf=\"[RPL-FILL rd=\"; while(*mf)g_lx_ser(*mf++); lxhex((uint64_t)(uintptr_t)rd);"
# find with simpler unique substring
mark="static int av=0; if(g_wine_test&&rr==0x40&&a0>=3&&a0<16&&a1&&av++<40&&g_lx_ser)"
if mark not in t:
    # try without static line attached
    mark2="if(g_wine_test&&rr==0x40&&a0>=3&&a0<16&&a1&&av++<40&&g_lx_ser)"
    if mark2 not in t:
        print("gate not found")
        i=t.find("RPL-AVAIL")
        print(repr(t[i-200:i+100]) if i>=0 else "no AVAIL")
        raise SystemExit(1)
    mark=mark2
print("found gate")
# Replace the condition: always attempt FILL for any reply fd with variable data; log capped
new_cond="if(g_wine_test&&rr==0x40&&a0>=3&&a1)"
# Need to carefully rewrite the block. Find full block from static int av to end of FILL log
i=t.find(mark)
# include preceding static if present
pre=t.rfind("static int av=0;",0,i+1)
if pre>=0 and i-pre<40:
    start=pre
else:
    start=i
# Find the structure - read from start to understand
chunk=t[start:start+2500]
print("CHUNK START:")
print(chunk[:500])
# Pattern: rewrite so FILL always happens, log is optional
# Old: static int av=0; if(...av++<40&&g_lx_ser){ ... log AVAIL; if(avl){ read; if(got){ stash; if(rd){ copy; log FILL; log cr3; log STASH}}}}
# New: if(...rr==0x40&&a0>=3&&a1){ parse rs; if(rs){ avl; if(dolog) log AVAIL; if(avl){ read; if(got){ stash; if(rd){ copy; if(dolog) log FILL...} else STASH}}}
old_full=None
# extract by unique start/end markers
s=t.find("static int av=0; if(g_wine_test&&rr==0x40&&a0>=3&&a0<16&&a1&&av++<40&&g_lx_ser)")
if s<0:
    s=t.find("if(g_wine_test&&rr==0x40&&a0>=3&&a0<16&&a1&&av++<40&&g_lx_ser)")
print("s",s)
# find end of this block - look for RPL-NO-STASH or similar closing
e=t.find("[RPL-NO-STASH", s)
if e<0:
    e=t.find("RPL-STASH n=", s)
    e=t.find("g_lx_ser(']');", e)
    # need full close of nested braces after STASH
print("partial e", e)
# Use a more surgical replace of just the gate condition and fd upper bound
t2=t.replace(
"if(g_wine_test&&rr==0x40&&a0>=3&&a0<16&&a1&&av++<40&&g_lx_ser){ const uint8_t* b=(const uint8_t*)(uintptr_t)a1; unsigned rs=*(const unsigned*)(const void*)(b+4); if(rs&&rs<0x1000u){ extern int64_t amni_efi_pipe_avail(int); int64_t avl=amni_efi_pipe_avail((int)a0); const char* m=\"[RPL-AVAIL fd=\"; while(*m)g_lx_ser(*m++); lxhex(a0); const char* m2=\" rs=\"; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)rs); const char* m3=\" av=\"; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)avl); g_lx_ser(']'); if(avl>=(int64_t)rs&&rs>0&&rs<=2048){",
"if(g_wine_test&&rr==0x40&&a0>=3&&a1){ const uint8_t* b=(const uint8_t*)(uintptr_t)a1; unsigned rs=*(const unsigned*)(const void*)(b+4); if(rs&&rs<0x1000u){ extern int64_t amni_efi_pipe_avail(int); int64_t avl=amni_efi_pipe_avail((int)a0); static int avlg=0; if(avlg++<80&&g_lx_ser){ const char* m=\"[RPL-AVAIL fd=\"; while(*m)g_lx_ser(*m++); lxhex(a0); const char* m2=\" rs=\"; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)rs); const char* m3=\" av=\"; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)avl); g_lx_ser(']'); } if(avl>=(int64_t)rs&&rs>0&&rs<=2048){",
1)
if t2==t:
    print("REPLACE1 failed, try without static")
    # dump exact bytes around av++
    j=t.find("av++<40")
    print(repr(t[j-100:j+200]))
    raise SystemExit(1)
# Also need to fix the FILL log to not require outer g_lx_ser always - FILL copy must always happen
# The fill copy is inside the block that no longer requires g_lx_ser - good.
# But FILL log lines still use g_lx_ser - need guards if g_lx_ser null. They're already using g_lx_ser without check inside - outer had g_lx_ser required. Add checks on log only.
# After replace, the fill body still has unconditional g_lx_ser calls for FILL - wrap is hard. g_lx_ser is always set in wine test.
t=t2
# Remove orphaned static int av=0 if now unused
t=t.replace("{ extern int g_wine_test; static int av=0; if(g_wine_test&&rr==0x40&&a0>=3&&a1)",
            "{ extern int g_wine_test; if(g_wine_test&&rr==0x40&&a0>=3&&a1)",1)
# Guard FILL log prints - optional safety: leave as-is if g_lx_ser always on
p.write_text(t,encoding="utf-8")
print("patched ok", p.stat().st_size)
# verify
assert "av++<40" not in t or t.count("av++<40")==0
assert "if(g_wine_test&&rr==0x40&&a0>=3&&a1)" in t
print("verified")
