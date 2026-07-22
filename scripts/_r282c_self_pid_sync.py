#!/usr/bin/env python3
from pathlib import Path
lp=Path("src/kernel/linuxabi.c")
s=lp.read_text(encoding="utf-8",errors="replace")
# After successful fk_cr3 apply in wine block, set self_pid
# Find wine_test rebind block ending with fk_cr3 force - insert self_pid after
needle="if((cur&0x000FFFFFFFFFF000ull)!=(want&0x000FFFFFFFFFF000ull)) __asm__ volatile(\"mov %0,%%cr3\"::\"r\"(want):\"memory\"); }"
# Only the wine_test one uses uint64_t want= with spaces after wine rebind
# Safer: after "if(hit>=0)g_lx_cur_idx=hit;" block, add self_pid from idx when forkstyle
old="if(hit>=0)g_lx_cur_idx=hit;\n\" }"
# actual file content
if "if(hit>=0)g_lx_cur_idx=hit;" not in s:
  print("no hit")
  raise SystemExit(1)
s=s.replace(
"if(hit>=0)g_lx_cur_idx=hit;",
"if(hit>=0)g_lx_cur_idx=hit; if(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)g_lx_self_pid=(int)g_lx_pend[g_lx_cur_idx].tid;",
1)
# also sync whenever forkstyle cr3 forced at top of syscall0 (non-wine path)
old2="if((cur&0x000FFFFFFFFFF000ull)!=(want&0x000FFFFFFFFFF000ull))__asm__ volatile(\"mov %0,%%cr3\"::\"r\"(want):\"memory\");}"
# compact form at line 282 style
count=s.count("g_lx_self_pid=(int)g_lx_pend")
lp.write_text(s,encoding="utf-8")
print("self_pid syncs", count+1)
