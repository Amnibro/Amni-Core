#!/usr/bin/env python3
from pathlib import Path
lp=Path("src/kernel/linuxabi.c")
ls=lp.read_text(encoding="utf-8",errors="replace")
old=("if(xenv){ for(int k=0;xenv[k]&&en<62;k++){ const char* xe=xenv[k]; int prio=0; "
"const char* a=\"WINESERVERSOCKET=\"; const char* b=\"WINEPRELOADRESERVE=\"; "
"int ia=1,ib=1; for(int z=0;a[z];z++)if(xe[z]!=a[z]){ia=0;break;} for(int z=0;b[z];z++)if(xe[z]!=b[z]){ib=0;break;} "
"if(ia||ib){ for(int j=en;j>0;j--)envp[j]=envp[j-1]; envp[0]=(uint64_t)(uintptr_t)xe; en++; prio=1; } "
"if(!prio)envp[en++]=(uint64_t)(uintptr_t)xe; } }")
new=old+(" { int has=0; for(int k=0;k<en;k++){ const char* e=(const char*)(uintptr_t)envp[k]; "
"const char* a=\"WINESERVERSOCKET=\"; int ok=1; for(int z=0;a[z];z++)if(!e||e[z]!=a[z]){ok=0;break;} if(ok){has=1;break;} } "
"if(!has&&en<62){ extern int amni_efi_find_sockpair_fd(void); int sfd=amni_efi_find_sockpair_fd(); "
"if(sfd>=0){ static char wss[28]; const char* pfx=\"WINESERVERSOCKET=\"; int i=0; while(pfx[i]){wss[i]=pfx[i];i++;} "
"if(sfd>=10){wss[i++]=(char)('0'+(sfd/10));wss[i++]=(char)('0'+(sfd%10));} else wss[i++]=(char)('0'+sfd); wss[i]=0; "
"envp[en++]=(uint64_t)(uintptr_t)wss; if(g_lx_ser){const char* m=\"[INJECT-WSS \"; while(*m)g_lx_ser(*m++); "
"for(int z=0;wss[z];z++)g_lx_ser(wss[z]); g_lx_ser(']');} } } }")
if old not in ls:
 raise SystemExit("linuxabi block missing")
ls=ls.replace(old,new,1)
lp.write_text(ls,encoding="utf-8",newline="\n")
print("linuxabi brace", ls.count("{")-ls.count("}"))
ep=Path("src/kernel/efi_syscalls.c")
es=ep.read_text(encoding="utf-8",errors="replace")
if "amni_efi_find_sockpair_fd" not in es:
  insert_at=es.find("void amni_efi_fdtab_fork")
  if insert_at<0: raise SystemExit("fdtab_fork missing")
  helper=("int amni_efi_find_sockpair_fd(void){ for(int i=3;i<EFI_NFD;i++){ if(!g_files[i].used||g_files[i].kind!=FK_UNIX)continue; "
"if(g_files[i].ux_role==1){ int pr=(int)g_files[i].evcount; if(g_files[i].pipe_idx>=0&&pr>=0&&g_files[i].pipe_idx!=pr)return i; } } return -1; }\n")
  es=es[:insert_at]+helper+es[insert_at:]
  ep.write_text(es,encoding="utf-8",newline="\n")
  print("efi helper added", es.count("{")-es.count("}"))
else:
  print("helper exists")
