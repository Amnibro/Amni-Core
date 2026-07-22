#!/usr/bin/env python3
import os,struct,sys
PROGRAMS=os.path.join(os.path.dirname(__file__),"..","build","efi_boot","EFI","amni","programs")
SITE_LDT=0x3c284
SITE_R2=0x33a86
def f2o(f,va):
 e_shoff=struct.unpack_from('<Q',f,0x28)[0]
 e_shent=struct.unpack_from('<H',f,0x3a)[0]
 e_shnum=struct.unpack_from('<H',f,0x3c)[0]
 for i in range(e_shnum):
  typ,_,addr,off,size=struct.unpack_from('<IQQQQ',f,e_shoff+i*e_shent+4)
  if typ==1 and addr<=va<addr+size: return off+(va-addr)
 return None
def patch_one(path):
 f=bytearray(open(path,'rb').read())
 if len(f)<0x40 or f[:4]!=b'\x7fELF': return 'not-elf'
 tags=[]
 o=f2o(f,SITE_LDT)
 if o is None or o+1>=len(f): tags.append('ldt-no-site')
 elif f[o]==0x90 and f[o+1]==0x90: tags.append('ldt-already')
 elif f[o]==0x74 and f[o+1]==0x1a: f[o]=0x90;f[o+1]=0x90;tags.append('ldt-patched')
 else: tags.append('ldt-mismatch(%02x%02x)'%(f[o],f[o+1]))
 o2=f2o(f,SITE_R2)
 if o2 is None or o2+2>=len(f): tags.append('r2-no-site')
 elif f[o2:o2+3]==bytes([0x31,0xf6,0x90]): tags.append('r2-already')
 elif f[o2:o2+3]==bytes([0x8b,0x73,0x04]): f[o2:o2+3]=bytes([0x31,0xf6,0x90]);tags.append('r2-patched')
 else: tags.append('r2-mismatch(%s)'%f[o2:o2+3].hex())
 if any(t.endswith('patched') for t in tags): open(path,'wb').write(f)
 return '+'.join(tags)
def main():
 base=os.path.normpath(PROGRAMS)
 if not os.path.isdir(base): print('no staged programs dir:',base);return 1
 n=0
 for root,_,files in os.walk(base):
  for name in files:
   if name=='ntdll.so':
    p=os.path.join(root,name);r=patch_one(p);print('  %-28s %s'%(r,p));n+=1
 print('ntdll.so unix copies handled:',n)
 return 0
if __name__=='__main__': sys.exit(main())
