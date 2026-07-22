from pathlib import Path
p=Path(r'C:\Users\antho\Documents\ai\Amni-Core\src\kernel\efi_syscalls.c')
t=p.read_text(encoding='utf-8',errors='replace')
# After SCM-Q block, the closing is pc(']'); } }
# Replace SCM-Q to include ev= of the sending fd
old_q='const char* m5=" wpos="; for(int z=0;m5[z];z++)pc(m5[z]); for(int z=16;z>=0;z-=4){int d=(int)((g_pipes[pi].wpos>>z)&0xf);pc((char)(d<10?\'0\'+d:\'a\'+d-10));} pc(\']\'); } }'
new_q=(
'const char* m5=" wpos="; for(int z=0;m5[z];z++)pc(m5[z]); for(int z=16;z>=0;z-=4){int d=(int)((g_pipes[pi].wpos>>z)&0xf);pc((char)(d<10?\'0\'+d:\'a\'+d-10));} '
'const char* m6=" ev="; for(int z=0;m6[z];z++)pc(m6[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)g_files[fd].evcount>>z)&0xf);pc((char)(d<10?\'0\'+d:\'a\'+d-10));} '
'if((int)g_files[fd].evcount==pi){const char* m7=" LOOP"; for(int z=0;m7[z];z++)pc(m7[z]);} pc(\']\'); } }'
)
assert t.count(old_q)==1, t.count(old_q)
t=t.replace(old_q,new_q,1)
old_r='const char* m5=" rpos="; for(int z=0;m5[z];z++)pc(m5[z]); for(int z=16;z>=0;z-=4){int d=(int)((g_pipes[pi].rpos>>z)&0xf);pc((char)(d<10?\'0\'+d:\'a\'+d-10));} pc(\']\'); } } return n;'
new_r=(
'const char* m5=" rpos="; for(int z=0;m5[z];z++)pc(m5[z]); for(int z=16;z>=0;z-=4){int d=(int)((g_pipes[pi].rpos>>z)&0xf);pc((char)(d<10?\'0\'+d:\'a\'+d-10));} '
'const char* m6=" wp="; for(int z=0;m6[z];z++)pc(m6[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)g_files[fd].pipe_idx>>z)&0xf);pc((char)(d<10?\'0\'+d:\'a\'+d-10));} '
'if(g_files[fd].pipe_idx==pi){const char* m7=" LOOP"; for(int z=0;m7[z];z++)pc(m7[z]);} pc(\']\'); } } return n;'
)
assert t.count(old_r)==1, t.count(old_r)
t=t.replace(old_r,new_r,1)
p.write_text(t,encoding='utf-8')
print('OK LOOP diags', t.count(' LOOP'))
