#ifndef AMNI_CORE_ACPI_TABLES_H
#define AMNI_CORE_ACPI_TABLES_H
#include <stdint.h>
#define AMNI_ACPI_MAX_CPUS 64u
#define AMNI_ACPI_MAX_IOAPICS 8u
#define AMNI_ACPI_MADT_LAPIC  0u
#define AMNI_ACPI_MADT_IOAPIC 1u
#define AMNI_ACPI_MADT_ISO    2u
#define AMNI_ACPI_MADT_NMI    3u
#define AMNI_ACPI_MADT_LAPIC_NMI 4u
typedef struct __attribute__((packed)){
    char sig[8];
    uint8_t checksum;
    char oem_id[6];
    uint8_t revision;
    uint32_t rsdt_addr;
    uint32_t length;
    uint64_t xsdt_addr;
    uint8_t ext_checksum;
    uint8_t reserved[3];
}amni_acpi_rsdp_t;
typedef struct __attribute__((packed)){
    char sig[4];
    uint32_t length;
    uint8_t revision;
    uint8_t checksum;
    char oem_id[6];
    char oem_table_id[8];
    uint32_t oem_revision;
    uint32_t creator_id;
    uint32_t creator_revision;
}amni_acpi_sdt_t;
typedef struct{
    uint8_t apic_id;
    uint8_t processor_id;
    uint32_t flags;
}amni_acpi_cpu_t;
typedef struct{
    uint8_t ioapic_id;
    uint32_t address;
    uint32_t gsi_base;
}amni_acpi_ioapic_t;
typedef struct{
    const amni_acpi_rsdp_t* rsdp;
    const amni_acpi_sdt_t* xsdt;
    const amni_acpi_sdt_t* rsdt;
    const amni_acpi_sdt_t* madt;
    const amni_acpi_sdt_t* fadt_table;
    uint32_t lapic_base;
    amni_acpi_cpu_t cpus[AMNI_ACPI_MAX_CPUS];
    uint32_t cpu_count;
    amni_acpi_ioapic_t ioapics[AMNI_ACPI_MAX_IOAPICS];
    uint32_t ioapic_count;
    uint32_t sdt_count;
}amni_acpi_tables_t;
int amni_acpi_checksum(const void* data, uint32_t len);
int amni_acpi_rsdp_valid(const amni_acpi_rsdp_t* r);
int amni_acpi_sdt_valid(const amni_acpi_sdt_t* s);
int amni_acpi_tables_init(amni_acpi_tables_t* t, const amni_acpi_rsdp_t* rsdp);
int amni_acpi_tables_find(amni_acpi_tables_t* t, const char sig[4], const amni_acpi_sdt_t** out);
int amni_acpi_tables_parse_madt(amni_acpi_tables_t* t);
#endif
