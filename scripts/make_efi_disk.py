import struct,sys,os,random,shutil
BPS=512;SPC=64;CS=BPS*SPC;RESERVED=1;NFATS=2;ROOTENT=512
def gen83(name,is_dir,used):
    base,ext=(name,'') if is_dir or '.' not in name else name.rsplit('.',1)
    cl=lambda s:''.join((c if (c.isalnum() or c in '_-') else '_') for c in s.upper())
    b=cl(base);e=cl(ext)[:3]
    short=(b[:8].ljust(8)+e.ljust(3))
    if len(b)<=8 and len(ext)<=3 and short not in used:
        used.add(short);return short.encode('latin1')
    i=1
    while True:
        suf='~'+str(i);nm=((b[:8-len(suf)]+suf)[:8].ljust(8)+e.ljust(3))
        if nm not in used:used.add(nm);return nm.encode('latin1')
        i+=1
def lfn_cksum(n11):
    s=0
    for ch in n11:s=(((s&1)<<7)+(s>>1)+ch)&0xFF
    return s
def lfn_block(longname,n11):
    cks=lfn_cksum(n11);chars=[ord(c) for c in longname]+[0]
    while len(chars)%13:chars.append(0xFFFF)
    total=len(chars)//13;out=bytearray()
    for seq in range(total,0,-1):
        g=chars[(seq-1)*13:seq*13];en=bytearray(32);en[0]=seq|(0x40 if seq==total else 0);en[11]=0x0F;en[13]=cks
        for k in range(5):struct.pack_into('<H',en,1+k*2,g[k])
        for k in range(6):struct.pack_into('<H',en,14+k*2,g[5+k])
        for k in range(2):struct.pack_into('<H',en,28+k*2,g[11+k])
        out+=en
    return bytes(out)
def de(n11,attr,clust,sz):
    e=bytearray(32);e[0:11]=n11;e[11]=attr
    struct.pack_into('<H',e,26,clust&0xFFFF);struct.pack_into('<I',e,28,sz);return e
def mk(src,out,mb=32):
    ts=mb*1024*1024//BPS;rds=(ROOTENT*32+BPS-1)//BPS
    # FATSEC (sectors per FAT copy) must scale with disk size: it was a fixed 128 sectors (32,766-entry
    # capacity, ~896MB max at SPC=64) -- a 2000MB disk needs ~64,000 clusters, DOUBLE that capacity, and the
    # FAT-table write below (struct.pack_into over the full `fat` array) has no bounds check against FATSEC's
    # own reserved space, so exceeding it silently overflows into the root directory / data region instead of
    # raising an error -- produces a corrupted, unbootable image with NO error message (confirmed the hard way:
    # a naive `mk(...,2000)` produced a 2000MB image that Python reported as "created" successfully, but OVMF's
    # own BdsDxe reported "failed to load Boot0001 ... Not Found" on boot). Compute FATSEC generously up front
    # (ignoring FATSEC's own small, self-referential contribution to dss/tc -- negligible: a few hundred sectors
    # against millions) so cluster count always fits, with a safety margin, rather than hardcoding a value only
    # verified for one specific disk size.
    approx_tc=ts//SPC
    FATSEC=max(128,((approx_tc+64)*2+BPS-1)//BPS)
    dss=RESERVED+NFATS*FATSEC+rds;tc=(ts-dss)//SPC
    with open(out,'wb') as _zf: _zf.truncate(ts*BPS)
    import mmap
    _mf=open(out,'r+b'); img=mmap.mmap(_mf.fileno(),ts*BPS); fat=[0]*(tc+2);fat[0]=0xFFF8;fat[1]=0xFFFF;nf=[2]
    def alloc():
        c=nf[0];nf[0]+=1
        if c>=tc+2:raise RuntimeError('image full')
        return c
    def coff(c):return (dss+(c-2)*SPC)*BPS
    def wfile(data):
        if not data:return 0
        n=(len(data)+CS-1)//CS;cl=[alloc() for _ in range(n)]
        for i,c in enumerate(cl):
            fat[c]=cl[i+1] if i<n-1 else 0xFFFF
            o=coff(c);ch=data[i*CS:(i+1)*CS];img[o:o+len(ch)]=ch
        return cl[0]
    def wdir(path,parent,is_root):
        self_c=0 if is_root else alloc()
        ent=bytearray() if is_root else de(b'.          ',0x10,self_c,0)+de(b'..         ',0x10,parent,0)
        used=set()
        for ch in sorted(os.listdir(path)):
            if ch=='NvVars':continue
            cp=os.path.join(path,ch)
            isd=os.path.isdir(cp)
            bn,ex=(ch,'') if (isd or '.' not in ch or ch.startswith('.')) else ch.rsplit('.',1)
            fits=(len(bn)<=8 and len(ex)<=3 and '.' not in bn and all((c.isalnum() or c in '_-') for c in ch))
            n11=gen83(ch,isd,used);lfn=b'' if fits else lfn_block(ch,n11)
            if isd:ent=ent+lfn+de(n11,0x10,wdir(cp,self_c,False),0)
            else:
                d=open(cp,'rb').read();ent=ent+lfn+de(n11,0x20,wfile(d),len(d))
        if is_root:
            ro=(RESERVED+NFATS*FATSEC)*BPS
            if len(ent)>ROOTENT*32:raise RuntimeError('root dir overflow')
            img[ro:ro+len(ent)]=ent
        else:
            need=max(1,(len(ent)+CS-1)//CS);cl=[self_c]+[alloc() for _ in range(need-1)]
            for i,c in enumerate(cl):
                fat[c]=cl[i+1] if i<need-1 else 0xFFFF
                o=coff(c);ck=ent[i*CS:(i+1)*CS];img[o:o+len(ck)]=ck
        return self_c
    bs=bytearray(BPS);bs[0:3]=b'\xEB\x3C\x90';bs[3:11]=b'AMNICORE'
    struct.pack_into('<H',bs,11,BPS);bs[13]=SPC
    struct.pack_into('<H',bs,14,RESERVED);bs[16]=NFATS
    struct.pack_into('<H',bs,17,ROOTENT);struct.pack_into('<H',bs,19,0)
    bs[21]=0xF8;struct.pack_into('<H',bs,22,FATSEC)
    struct.pack_into('<H',bs,24,32);struct.pack_into('<H',bs,26,64)
    struct.pack_into('<I',bs,28,0);struct.pack_into('<I',bs,32,ts)
    bs[36]=0x80;bs[38]=0x29;struct.pack_into('<I',bs,39,random.randint(0,0xFFFFFFFF))
    bs[43:54]=b'AMNI-CORE  ';bs[54:62]=b'FAT16   ';bs[510]=0x55;bs[511]=0xAA;img[0:BPS]=bs
    wdir(src,0,True)
    f1=RESERVED*BPS;f2=(RESERVED+FATSEC)*BPS
    for i,v in enumerate(fat):
        struct.pack_into('<H',img,f1+i*2,v);struct.pack_into('<H',img,f2+i*2,v)
    img.flush(); img.close(); _mf.close()
    print(f"Created {out}: {mb}MB FAT16, {nf[0]-2} clusters used, mirrored {src}")
if __name__=='__main__':
    root=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    stage=os.path.join(root,'build','efi_boot')
    out=sys.argv[1] if len(sys.argv)>1 else os.path.join(root,'build','amni_efi.img')
    boot_dst=os.path.join(stage,'EFI','BOOT','BOOTX64.EFI')
    os.makedirs(os.path.dirname(boot_dst),exist_ok=True)
    boot_src=os.path.join(root,'build','BOOTX64.EFI')
    os.path.exists(boot_src) and shutil.copy(boot_src,boot_dst)
    prog=os.path.join(stage,'EFI','amni','programs');os.makedirs(prog,exist_ok=True)
    hello=os.path.join(root,'build','hello.elf')
    os.path.exists(hello) and shutil.copy(hello,os.path.join(prog,'hello.elf'))
    hwin=os.path.join(root,'build','hellowin.exe')
    os.path.exists(hwin) and shutil.copy(hwin,os.path.join(prog,'hellowin.exe'))
    mk(stage,out,2000)
