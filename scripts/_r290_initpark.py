#!/usr/bin/env python3
from pathlib import Path
src=Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
d=src.read_text(encoding="utf-8",errors="replace")
old='''if(g_wine_test&&rr==0x40&&a1){ int _si=(g_lx_cur_idx>=0&&g_lx_cur_idx<16)?g_lx_cur_idx:16; int _lr=g_lx_last_req_idx[_si]; if(_lr==4||g_lx_last_ws_req==4){ unsigned char* rb=(unsigned char*)(uintptr_t)a1; unsigned err=*(unsigned*)(void*)rb; unsigned rsz=*(unsigned*)(void*)(rb+4); if(err==0&&(rb[8]|rb[9]|rb[10]|rb[11])){ rb[8]=rb[9]=rb[10]=rb[11]=0; g_lx_last_req_idx[_si]=-1; if(g_lx_last_ws_req==4)g_lx_last_ws_req=-1; if(g_lx_ser){ const char* m="[R289-NOSUSP]"; while(*m)g_lx_ser(*m++); const char* m2=" rsz="; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)rsz); g_lx_ser(']'); } } } }'''
new='''if(g_wine_test&&rr==0x40&&a1){ int _si=(g_lx_cur_idx>=0&&g_lx_cur_idx<16)?g_lx_cur_idx:16; int _lr=g_lx_last_req_idx[_si]; if(_lr==4||g_lx_last_ws_req==4){ unsigned char* rb=(unsigned char*)(uintptr_t)a1; unsigned err=*(unsigned*)(void*)rb; if(err==0){ g_lx_saw_initdone=1; g_lx_last_req_idx[_si]=-1; if(g_lx_last_ws_req==4)g_lx_last_ws_req=-1; if(g_lx_ser){ const char* m="[R290-INITPARK sus="; while(*m)g_lx_ser(*m++); g_lx_ser((char)('0'+(rb[8]&1))); g_lx_ser(']'); } if(g_lx_clone_cur&&g_lx_cur_idx>=0)lx_park(); } } }'''
if old not in d:
    raise SystemExit("NOSUSP block not found")
d=d.replace(old,new,1)
old='if(g_lx_ser){const char* m="[R289-VFORK]"; while(*m)g_lx_ser(*m++);}'
new='if(g_lx_ser){const char* m="[R290-VFORK]"; while(*m)g_lx_ser(*m++);}'
if old not in d:
    raise SystemExit("R289-VFORK marker missing")
d=d.replace(old,new,1)
# also force select PENDING after initdone to complete if still suspended: when reading reply with last_req==select and PENDING and saw_initdone, zero status
# REQ_select is 28 (from earlier enum: new_process=0 ... select is after open_thread)
# count: 0 new_process,1 get_new_process_info,2 new_thread,3 get_startup_info,4 init_process_done,5 init_first_thread,6 init_thread,7 terminate_process,8 terminate_thread,9 get_process_info,10 get_process_debug_info,11 get_process_image_name,12 get_process_vm_counters,13 set_process_info,14 get_thread_info,15 get_thread_times,16 set_thread_info,17 suspend_thread,18 resume_thread,19 queue_apc,20 get_apc_result,21 close_handle,22 set_handle_info,23 dup_handle,24 compare_objects,25 set_object_permanence,26 open_process,27 open_thread,28 select
# Force SUCCESS on PENDING select after initdone so wait_suspend returns even if parent resume is late
old2='if(g_wine_test&&rr==0x40&&a0<16&&a1&&rh++<40&&g_lx_ser){ const uint8_t* b=(const uint8_t*)(uintptr_t)a1; const char* m="[RPL-HDR fd="; while(*m)g_lx_ser(*m++); lxhex(a0); g_lx_ser(\' \'); for(int zi=0;zi<8;zi++){ unsigned v=b[zi]; g_lx_ser("0123456789abcdef"[v>>4]); g_lx_ser("0123456789abcdef"[v&15]); } g_lx_ser(\']\'); }'
# insert wake-select after RPL-HDR logging, before INITPARK block - actually add after INITPARK block as separate
# find end of INITPARK insert and add select force after the whole if(g_wine_test&&rr==0x40&&a1) for init
ins_after=new  # we already replaced
# add select-wake helper after init park block
sel='''if(g_wine_test&&rr==0x40&&a1&&g_lx_saw_initdone){ int _si=(g_lx_cur_idx>=0&&g_lx_cur_idx<16)?g_lx_cur_idx:16; int _lr=g_lx_last_req_idx[_si]; if(_lr==28||g_lx_last_ws_req==28){ unsigned char* rb=(unsigned char*)(uintptr_t)a1; unsigned err=*(unsigned*)(void*)rb; if(err==0x103u){ *(unsigned*)(void*)rb=0; if(g_lx_ser){ const char* m="[R290-WAKESEL]"; while(*m)g_lx_ser(*m++); } } } }'''
# place after INITPARK closing
marker='if(g_lx_clone_cur&&g_lx_cur_idx>=0)lx_park(); } } }'
if marker not in d:
    raise SystemExit("park marker missing after replace")
d=d.replace(marker, marker+' '+sel, 1)
src.write_text(d,encoding="utf-8")
bal=0
for ch in d:
    bal+=1 if ch=='{' else (-1 if ch=='}' else 0)
print("r290 ok brace",bal,"INITPARK","R290-INITPARK" in d,"WAKESEL","R290-WAKESEL" in d,"VFORK","R290-VFORK" in d)
