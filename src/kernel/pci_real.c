#include <stdio.h>
#include "amni_core/pci.h"
#ifdef _WIN32
static uint32_t cf8_read_dword(uint8_t bus,uint8_t slot,uint8_t func,uint8_t offset){(void)bus;(void)slot;(void)func;(void)offset;return 0xFFFFFFFFu;}
#else
#include <sys/io.h>
static uint32_t cf8_read_dword(uint8_t bus,uint8_t slot,uint8_t func,uint8_t offset){
    uint32_t addr=0x80000000u|((uint32_t)bus<<16)|((uint32_t)slot<<11)|((uint32_t)func<<8)|((uint32_t)offset&0xFCu);
    outl(addr,0xCF8u);
    return inl(0xCFCu);
}
#endif
int pci_find_amd_gpu_real(pci_device_t* out_gpu) {
    (void)out_gpu;
    fprintf(stderr, "[REAL][PCI] Not implemented yet. Set AMNI_BACKEND=sim for host validation.\n");
    return 0;
}
int pci_enumerate_gpus_real(pci_device_t* out,int max_count){
    if(!out||max_count<=0)return 0;
    int n=0;
    for(uint16_t bus=0;bus<256u&&n<max_count;bus++){
        for(uint8_t slot=0;slot<32u&&n<max_count;slot++){
            for(uint8_t func=0;func<8u&&n<max_count;func++){
                uint32_t id=cf8_read_dword((uint8_t)bus,slot,func,0x00u);
                if(id==0xFFFFFFFFu||id==0u)continue;
                uint32_t cls=cf8_read_dword((uint8_t)bus,slot,func,0x08u);
                uint8_t class_code=(uint8_t)((cls>>24)&0xFFu);
                if(class_code!=AMNI_PCI_CLASS_DISPLAY)continue;
                pci_device_t*d=&out[n++];
                d->vendor_id=(uint16_t)(id&0xFFFFu);
                d->device_id=(uint16_t)((id>>16)&0xFFFFu);
                d->bus=(uint8_t)bus;d->device=slot;d->function=func;
                d->class_code=class_code;
                d->subclass=(uint8_t)((cls>>16)&0xFFu);
                d->prog_if=(uint8_t)((cls>>8)&0xFFu);
                d->bar0=cf8_read_dword((uint8_t)bus,slot,func,0x10u)&0xFFFFFFF0u;
                d->bar2=cf8_read_dword((uint8_t)bus,slot,func,0x18u)&0xFFFFFFF0u;
            }
        }
    }
    return n;
}
