#ifndef AMNI_CORE_PCI_H
#define AMNI_CORE_PCI_H
#include <stdint.h>
#define AMNI_PCI_CLASS_DISPLAY 0x03u
typedef struct {
    uint16_t vendor_id;
    uint16_t device_id;
    uint8_t bus;
    uint8_t device;
    uint8_t function;
    uint8_t class_code;
    uint8_t subclass;
    uint8_t prog_if;
    uint32_t bar0;
    uint32_t bar2;
} pci_device_t;
uint32_t sim_pci_read_dword(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset);
int pci_find_amd_gpu(pci_device_t* out_gpu);
int pci_enumerate_gpus(pci_device_t* out, int max_count);
#endif
