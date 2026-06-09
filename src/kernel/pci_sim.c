#include "amni_core/pci.h"
#include "amni_core/constants.h"
typedef struct{uint8_t bus;uint8_t slot;uint8_t func;uint16_t vid;uint16_t did;uint8_t class_code;uint8_t subclass;uint32_t bar0;uint32_t bar2;}sim_pci_entry_t;
static const sim_pci_entry_t SIM_PCI_TABLE[]={
{1u,0u,0u,AMD_VENDOR_ID,(uint16_t)AMD_DEVICE_ID_SAMPLE,0x03u,0x00u,0xE0000000u,0xF0000000u},
{2u,0u,0u,0x1002u,0x7448u,0x03u,0x00u,0xD0000000u,0xDE000000u},
{3u,0u,0u,0x10DEu,0x2204u,0x03u,0x00u,0xC0000000u,0xCE000000u},
{4u,0u,0u,0x8086u,0x56A0u,0x03u,0x00u,0xB0000000u,0xBE000000u},
};
enum{SIM_PCI_TABLE_LEN=(int)(sizeof(SIM_PCI_TABLE)/sizeof(SIM_PCI_TABLE[0]))};
static const sim_pci_entry_t* sim_lookup(uint8_t bus,uint8_t slot,uint8_t func){
    for(int i=0;i<SIM_PCI_TABLE_LEN;i++){
        const sim_pci_entry_t*e=&SIM_PCI_TABLE[i];
        if(e->bus==bus&&e->slot==slot&&e->func==func)return e;
    }
    return 0;
}
uint32_t sim_pci_read_dword(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset){
    const sim_pci_entry_t*e=sim_lookup(bus,slot,func);
    if(!e)return 0xFFFFFFFFu;
    if(offset==0x00u)return ((uint32_t)e->did<<16)|(uint32_t)e->vid;
    if(offset==0x08u)return ((uint32_t)e->class_code<<24)|((uint32_t)e->subclass<<16);
    if(offset==0x10u)return e->bar0;
    if(offset==0x18u)return e->bar2;
    return 0x00000000u;
}
int pci_find_amd_gpu(pci_device_t* out_gpu){
    for (uint16_t bus = 0; bus < 256u; bus++) {
        for (uint8_t slot = 0; slot < 32u; slot++) {
            for (uint8_t func = 0; func < 8u; func++) {
                uint32_t id_reg = sim_pci_read_dword((uint8_t)bus, slot, func, 0x00u);
                uint16_t vendor = (uint16_t)(id_reg & 0xFFFFu);
                uint16_t device = (uint16_t)((id_reg >> 16) & 0xFFFFu);
                if (vendor == AMD_VENDOR_ID) {
                    out_gpu->vendor_id = vendor;
                    out_gpu->device_id = device;
                    out_gpu->bus = (uint8_t)bus;
                    out_gpu->device = slot;
                    out_gpu->function = func;
                    out_gpu->bar0 = sim_pci_read_dword((uint8_t)bus, slot, func, 0x10u) & PCI_BAR_MEM_MASK;
                    out_gpu->bar2 = sim_pci_read_dword((uint8_t)bus, slot, func, 0x18u) & PCI_BAR_MEM_MASK;
                    uint32_t cls=sim_pci_read_dword((uint8_t)bus,slot,func,0x08u);
                    out_gpu->class_code=(uint8_t)((cls>>24)&0xFFu);
                    out_gpu->subclass=(uint8_t)((cls>>16)&0xFFu);
                    out_gpu->prog_if=(uint8_t)((cls>>8)&0xFFu);
                    return 1;
                }
            }
        }
    }
    return 0;
}
int pci_enumerate_gpus(pci_device_t* out,int max_count){
    if(!out||max_count<=0)return 0;
    int n=0;
    for(uint16_t bus=0;bus<256u&&n<max_count;bus++){
        for(uint8_t slot=0;slot<32u&&n<max_count;slot++){
            for(uint8_t func=0;func<8u&&n<max_count;func++){
                uint32_t id_reg=sim_pci_read_dword((uint8_t)bus,slot,func,0x00u);
                if(id_reg==0xFFFFFFFFu||id_reg==0u)continue;
                uint32_t cls=sim_pci_read_dword((uint8_t)bus,slot,func,0x08u);
                uint8_t class_code=(uint8_t)((cls>>24)&0xFFu);
                if(class_code!=AMNI_PCI_CLASS_DISPLAY)continue;
                pci_device_t*d=&out[n++];
                d->vendor_id=(uint16_t)(id_reg&0xFFFFu);
                d->device_id=(uint16_t)((id_reg>>16)&0xFFFFu);
                d->bus=(uint8_t)bus;d->device=slot;d->function=func;
                d->class_code=class_code;
                d->subclass=(uint8_t)((cls>>16)&0xFFu);
                d->prog_if=(uint8_t)((cls>>8)&0xFFu);
                d->bar0=sim_pci_read_dword((uint8_t)bus,slot,func,0x10u)&PCI_BAR_MEM_MASK;
                d->bar2=sim_pci_read_dword((uint8_t)bus,slot,func,0x18u)&PCI_BAR_MEM_MASK;
            }
        }
    }
    return n;
}
