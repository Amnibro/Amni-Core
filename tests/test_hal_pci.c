#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint32_t g_nvme_mmio[16];
static uint32_t g_ahci_mmio[16];
static uint32_t g_xhci_mmio[16];
static char g_diag_last[160] = {0};

void amni_diag_log(int32_t lvl, uint64_t tag, uint64_t msg) {
    (void)lvl; (void)tag;
    if (msg) snprintf(g_diag_last, sizeof(g_diag_last), "%s", (const char *)(uintptr_t)msg);
}

uint32_t amni_pci_cfg_read(uint8_t bus, uint8_t dev, uint8_t func, uint8_t reg) {
    if (bus != 0 || func != 0) return 0xFFFFFFFFu;
    if (dev == 1) {
        if (reg == 0x00) return 0x74801002u;
        if (reg == 0x08) return 0x03000000u;
        if (reg == 0x0C) return 0x00000000u;
        if (reg == 0x10) return 0xE0000000u;
    }
    if (dev == 2) {
        uint64_t p = (uint64_t)(uintptr_t)g_nvme_mmio;
        if (reg == 0x00) return 0xA80A144Du;
        if (reg == 0x08) return 0x01080200u;
        if (reg == 0x0C) return 0x00000000u;
        if (reg == 0x10) return (uint32_t)((p & 0xFFFFFFF0u) | 0x4u);
        if (reg == 0x14) return (uint32_t)(p >> 32);
    }
    if (dev == 3) {
        uint64_t p = (uint64_t)(uintptr_t)g_xhci_mmio;
        if (reg == 0x00) return 0x7AE08086u;
        if (reg == 0x08) return 0x0C033000u;
        if (reg == 0x0C) return 0x00000000u;
        if (reg == 0x10) return (uint32_t)((p & 0xFFFFFFF0u) | 0x4u);
        if (reg == 0x14) return (uint32_t)(p >> 32);
    }
    if (dev == 4) {
        uint64_t p = (uint64_t)(uintptr_t)g_ahci_mmio;
        if (reg == 0x00) return 0x29228086u;
        if (reg == 0x08) return 0x01060100u;
        if (reg == 0x0C) return 0x00000000u;
        if (reg == 0x24) return (uint32_t)((p & 0xFFFFFFF0u) | 0x4u);
        if (reg == 0x28) return (uint32_t)(p >> 32);
    }
    if (dev == 5) {
        if (reg == 0x00) return 0x816810ECu;
        if (reg == 0x08) return 0x02000000u;
        if (reg == 0x0C) return 0x00000000u;
    }
    if (dev == 6) {
        if (reg == 0x00) return 0x26688086u;
        if (reg == 0x08) return 0x04030000u;
        if (reg == 0x0C) return 0x00000000u;
    }
    return 0xFFFFFFFFu;
}

extern uint64_t amni_hw_vendor_name(uint32_t ven);
extern int32_t amni_hw_class_kind(uint32_t cls_reg);
extern int32_t amni_hw_parse_nvme(uint32_t cap_lo, uint32_t cap_hi, uint32_t vs, uint32_t csts, uint64_t out_mqes, uint64_t out_ver, uint64_t out_rdy);
extern int32_t amni_hw_parse_xhci(uint32_t cap_reg0, uint32_t hcsparams1, uint64_t out_ver, uint64_t out_slots, uint64_t out_ports);
extern int32_t amni_hw_parse_ahci(uint32_t cap, uint32_t pi, uint32_t vs, uint64_t out_ports, uint64_t out_slots, uint64_t out_ver);
extern int32_t amni_pci_scan_all(void);
extern int32_t amni_pci_dev_count(void);
extern int32_t amni_hw_summary(uint64_t out, int32_t cap);

static int fails = 0, passes = 0;
static int has_sub(const char *h, const char *n) {
    size_t nl = strlen(n);
    for (size_t i = 0; h[i]; i++) if (strncmp(h + i, n, nl) == 0) return 1;
    return 0;
}
static void check(int cond, const char *name) {
    if (cond) passes++;
    else { fprintf(stderr, "FAIL: %s\n", name); fails++; }
}

int main(void) {
    memset(g_nvme_mmio, 0, sizeof(g_nvme_mmio));
    memset(g_ahci_mmio, 0, sizeof(g_ahci_mmio));
    memset(g_xhci_mmio, 0, sizeof(g_xhci_mmio));
    g_nvme_mmio[0] = 0x000003FFu;
    g_nvme_mmio[1] = 0x00000000u;
    g_nvme_mmio[2] = 0x00010400u;
    g_nvme_mmio[7] = 0x00000001u;
    g_xhci_mmio[0] = 0x01100020u;
    g_xhci_mmio[1] = 0x10000040u;
    g_ahci_mmio[0] = 0x00001F05u;
    g_ahci_mmio[3] = 0x0000000Fu;
    g_ahci_mmio[4] = 0x00010301u;

    check(strcmp((const char *)(uintptr_t)amni_hw_vendor_name(0x1002u), "AMD") == 0, "vendor AMD");
    check(strcmp((const char *)(uintptr_t)amni_hw_vendor_name(0x10DEu), "NVIDIA") == 0, "vendor NVIDIA");
    check(strcmp((const char *)(uintptr_t)amni_hw_vendor_name(0x10ECu), "Realtek") == 0, "vendor Realtek");
    check(amni_hw_class_kind(0x03000000u) == 1, "PCI class GPU");
    check(amni_hw_class_kind(0x01080200u) == 2, "PCI class NVMe");
    check(amni_hw_class_kind(0x01060100u) == 3, "PCI class AHCI");
    check(amni_hw_class_kind(0x0C033000u) == 4, "PCI class xHCI");
    check(amni_hw_class_kind(0x02000000u) == 5, "PCI class Ethernet");

    uint32_t mqes = 0, nver = 0, nrdy = 0;
    amni_hw_parse_nvme(g_nvme_mmio[0], g_nvme_mmio[1], g_nvme_mmio[2], g_nvme_mmio[7],
                       (uint64_t)(uintptr_t)&mqes, (uint64_t)(uintptr_t)&nver, (uint64_t)(uintptr_t)&nrdy);
    check(mqes == 1024 && nver == 0x104u && nrdy == 1, "NVMe CAP/VS/CSTS parse (v1.4, 1024q, ready)");

    uint32_t xver = 0, xslots = 0, xports = 0;
    int32_t xcl = amni_hw_parse_xhci(g_xhci_mmio[0], g_xhci_mmio[1],
                                     (uint64_t)(uintptr_t)&xver, (uint64_t)(uintptr_t)&xslots, (uint64_t)(uintptr_t)&xports);
    check(xcl == 0x20 && xver == 0x0110u && xslots == 64 && xports == 16, "xHCI CAP/HCSPARAMS1 parse (v1.10, 64 slots, 16 ports)");

    uint32_t aports = 0, aslots = 0, aver = 0;
    amni_hw_parse_ahci(g_ahci_mmio[0], g_ahci_mmio[3], g_ahci_mmio[4],
                       (uint64_t)(uintptr_t)&aports, (uint64_t)(uintptr_t)&aslots, (uint64_t)(uintptr_t)&aver);
    check(aports == 4 && aslots == 32 && aver == 0x00010301u, "AHCI CAP/PI/VS parse (4 ports, 32 slots)");

    int32_t cnt = amni_pci_scan_all();
    check(cnt == 6 && amni_pci_dev_count() == 6, "PCI bus scan discovered all 6 controllers");

    char sum[160] = {0};
    amni_hw_summary((uint64_t)(uintptr_t)sum, sizeof(sum));
    check(has_sub(sum, "PCI:6") && has_sub(sum, "GPU:AMD") && has_sub(sum, "NVMe:1") &&
          has_sub(sum, "AHCI:4p") && has_sub(sum, "xHCI:16p") && has_sub(sum, "NIC:Realtek") &&
          has_sub(sum, "HDA:1"), "hardware summary reports GPU/NVMe/AHCI/xHCI/NIC/HDA");
    check(strcmp(sum, g_diag_last) == 0, "hardware summary logged to he_diag");

    printf("test_hal_pci: %d passed, %d failed (%s)\n", passes, fails, sum);
    return fails ? 1 : 0;
}
