#include <string.h>
#include "amni_core/loader.h"

static uint16_t read16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t read32(const uint8_t* p) { return (uint32_t)(p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24)); }

amni_binary_format_t amni_loader_detect(const uint8_t* data, uint32_t size) {
    if (!data || size < 4) return AMNI_FORMAT_UNKNOWN;

    /* Check PE (DOS stub: 'MZ') */
    if (read16(data) == AMNI_LOADER_MAGIC_PE && size >= 64) {
        uint32_t pe_off = read32(data + 0x3C);
        if (pe_off + 4 <= size && read32(data + pe_off) == 0x00004550u)
            return AMNI_FORMAT_PE;
    }

    /* Check ELF: 0x7f 'E' 'L' 'F' */
    if (data[0] == 0x7Fu && data[1] == 'E' && data[2] == 'L' && data[3] == 'F')
        return AMNI_FORMAT_ELF;

    /* Check Mach-O 64-bit */
    uint32_t magic = read32(data);
    if (magic == AMNI_LOADER_MAGIC_MACHO || magic == 0xFEEDFACEu)
        return AMNI_FORMAT_MACHO;

    return AMNI_FORMAT_UNKNOWN;
}

int amni_loader_exec(const uint8_t* data, uint32_t size, amni_loaded_binary_t* out) {
    if (!data || !out) return 0;

    amni_binary_format_t fmt = amni_loader_detect(data, size);
    switch (fmt) {
        case AMNI_FORMAT_PE:    return amni_loader_parse_pe(data, size, out);
        case AMNI_FORMAT_ELF:   return amni_loader_parse_elf(data, size, out);
        case AMNI_FORMAT_MACHO: return amni_loader_parse_macho(data, size, out);
        default: return 0;
    }
}
