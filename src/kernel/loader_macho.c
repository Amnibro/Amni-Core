#include <string.h>
#include "amni_core/loader.h"

/* Mach-O magic */
#define MH_MAGIC_64    0xFEEDFACFu
#define MH_MAGIC_32    0xFEEDFACEu

/* Mach header sizes */
#define MH64_SIZE      32u
#define MH32_SIZE      28u

/* File types */
#define MH_EXECUTE  2u
#define MH_DYLIB    6u
#define MH_BUNDLE   8u

/* CPU types */
#define CPU_TYPE_X86_64  0x01000007u
#define CPU_TYPE_ARM64   0x0100000Cu
#define CPU_TYPE_X86     7u

/* Load command types */
#define LC_SEGMENT_64    0x19u
#define LC_SEGMENT       0x01u
#define LC_MAIN          0x80000028u
#define LC_LOAD_DYLIB    0x0Cu
#define LC_UNIXTHREAD    0x05u

/* Segment command 64 offsets */
#define SEG64_CMD        0u
#define SEG64_CMDSIZE    4u
#define SEG64_SEGNAME    8u
#define SEG64_VMADDR     24u
#define SEG64_VMSIZE     32u
#define SEG64_FILEOFF    40u
#define SEG64_FILESIZE   48u
#define SEG64_MAXPROT    56u
#define SEG64_INITPROT   60u
#define SEG64_NSECTS     64u
#define SEG64_SIZE       72u

/* Protection flags */
#define VM_PROT_READ    1u
#define VM_PROT_WRITE   2u
#define VM_PROT_EXECUTE 4u

/* LC_MAIN offsets */
#define MAIN_ENTRYOFF  8u

/* LC_LOAD_DYLIB offsets */
#define DYLIB_NAME_OFF 8u  /* offset within load command to string offset */

static uint32_t read32(const uint8_t* p) { return (uint32_t)(p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24)); }
static uint64_t read64(const uint8_t* p) { return (uint64_t)read32(p) | ((uint64_t)read32(p + 4) << 32); }

int amni_loader_parse_macho(const uint8_t* data, uint32_t size, amni_loaded_binary_t* out) {
    if (!data || !out || size < MH64_SIZE) return 0;
    memset(out, 0, sizeof(*out));

    uint32_t magic = read32(data);
    int is_64 = 0;
    uint32_t hdr_size;

    if (magic == MH_MAGIC_64) {
        is_64 = 1;
        hdr_size = MH64_SIZE;
    } else if (magic == MH_MAGIC_32) {
        hdr_size = MH32_SIZE;
    } else {
        return 0;
    }

    out->format = AMNI_FORMAT_MACHO;
    out->is_64bit = is_64 ? 1 : 0;

    uint32_t cputype = read32(data + 4);
    /* uint32_t cpusubtype = read32(data + 8); */
    uint32_t filetype = read32(data + 12);
    uint32_t ncmds = read32(data + 16);
    uint32_t sizeofcmds = read32(data + 20);
    /* uint32_t flags = read32(data + 24); */
    (void)filetype;
    (void)sizeofcmds;

    out->machine = (uint16_t)(cputype & 0xFFFF);
    out->is_pie = 1; /* modern Mach-O is typically PIE */

    uint64_t min_vaddr = ~0ull, max_vaddr = 0;
    uint64_t text_vmaddr = 0; /* base for LC_MAIN entryoff */

    uint32_t pos = hdr_size;
    for (uint32_t i = 0; i < ncmds && pos + 8 <= size; i++) {
        uint32_t cmd = read32(data + pos);
        uint32_t cmdsize = read32(data + pos + 4);
        if (cmdsize < 8 || pos + cmdsize > size) break;

        if (cmd == LC_SEGMENT_64 && is_64 && pos + SEG64_SIZE <= size) {
            uint64_t vmaddr = read64(data + pos + SEG64_VMADDR);
            uint64_t vmsize = read64(data + pos + SEG64_VMSIZE);
            uint64_t fileoff = read64(data + pos + SEG64_FILEOFF);
            uint64_t filesize = read64(data + pos + SEG64_FILESIZE);
            uint32_t initprot = read32(data + pos + SEG64_INITPROT);

            /* Check for __TEXT segment */
            if (memcmp(data + pos + SEG64_SEGNAME, "__TEXT", 6) == 0) {
                text_vmaddr = vmaddr;
            }

            if (vmsize > 0 && out->section_count < AMNI_LOADER_MAX_SECTIONS) {
                amni_section_t* s = &out->sections[out->section_count++];
                memcpy(s->name, data + pos + SEG64_SEGNAME, 16);
                s->name[AMNI_LOADER_SECTION_NAME - 1] = '\0';
                s->vaddr = vmaddr;
                s->file_offset = fileoff;
                s->size = (uint32_t)vmsize;
                s->file_size = (uint32_t)filesize;
                s->flags = 0;
                if (initprot & VM_PROT_READ) s->flags |= AMNI_SEC_READ;
                if (initprot & VM_PROT_WRITE) s->flags |= AMNI_SEC_WRITE;
                if (initprot & VM_PROT_EXECUTE) s->flags |= AMNI_SEC_EXEC;
                if (filesize < vmsize) s->flags |= AMNI_SEC_BSS;
            }

            if (vmsize > 0) {
                if (vmaddr < min_vaddr) min_vaddr = vmaddr;
                if (vmaddr + vmsize > max_vaddr) max_vaddr = vmaddr + vmsize;
            }
        } else if (cmd == LC_MAIN && pos + 16 <= size) {
            uint64_t entryoff = read64(data + pos + MAIN_ENTRYOFF);
            out->entry_point = text_vmaddr + entryoff;
        } else if (cmd == LC_LOAD_DYLIB && out->import_count < AMNI_LOADER_MAX_IMPORTS) {
            uint32_t name_off = read32(data + pos + DYLIB_NAME_OFF);
            if (pos + name_off < size) {
                amni_import_t* imp = &out->imports[out->import_count++];
                uint32_t avail = size - (pos + name_off);
                if (avail > AMNI_LOADER_SECTION_NAME - 1)
                    avail = AMNI_LOADER_SECTION_NAME - 1;
                memcpy(imp->lib_name, data + pos + name_off, avail);
                imp->lib_name[avail] = '\0';
                imp->sym_name[0] = '\0';
                imp->iat_offset = 0;
            }
        }

        pos += cmdsize;
    }

    if (min_vaddr != ~0ull) {
        out->image_base = min_vaddr;
        out->image_size = (uint32_t)(max_vaddr - min_vaddr);
    }

    return 1;
}

#define MACHO_PAGE_SIZE 4096u
#define MACHO_ALIGN_UP(x, a) (((x) + (a) - 1) & ~((uint64_t)(a) - 1))
#define MACHO_DEFAULT_STACK (64u * 1024u)

static int macho_is_pagezero(const uint8_t* segname) {
    return memcmp(segname, "__PAGEZERO", 10) == 0;
}

int amni_macho_load(const uint8_t* data, uint32_t size, amni_alloc_fn alloc, amni_loaded_image_t* out) {
    if (!data || !out || !alloc || size < MH64_SIZE) return 0;
    memset(out, 0, sizeof(*out));
    if (!amni_loader_parse_macho(data, size, &out->info)) return 0;
    if (!out->info.is_64bit) return 0;
    if (out->info.machine != (uint16_t)(CPU_TYPE_X86_64 & 0xFFFFu)) return 0;
    if (read32(data) != MH_MAGIC_64) return 0;
    uint32_t ncmds = read32(data + 16);
    uint64_t min_vaddr = ~0ull, max_vaddr = 0;
    uint32_t pos = MH64_SIZE;
    for (uint32_t i = 0; i < ncmds && pos + 8 <= size; i++) {
        uint32_t cmd = read32(data + pos);
        uint32_t cmdsize = read32(data + pos + 4);
        if (cmdsize < 8 || pos + cmdsize > size) break;
        if (cmd == LC_SEGMENT_64 && pos + SEG64_SIZE <= size && !macho_is_pagezero(data + pos + SEG64_SEGNAME)) {
            uint64_t vmaddr = read64(data + pos + SEG64_VMADDR);
            uint64_t vmsize = read64(data + pos + SEG64_VMSIZE);
            if (vmsize > 0) {
                if (vmaddr < min_vaddr) min_vaddr = vmaddr;
                if (vmaddr + vmsize > max_vaddr) max_vaddr = vmaddr + vmsize;
            }
        }
        pos += cmdsize;
    }
    if (min_vaddr == ~0ull || min_vaddr >= max_vaddr) return 0;
    uint64_t total_size = MACHO_ALIGN_UP(max_vaddr - min_vaddr, MACHO_PAGE_SIZE);
    uint8_t* mem = (uint8_t*)alloc(total_size);
    if (!mem) return 0;
    memset(mem, 0, total_size);
    uint64_t load_base = (uint64_t)mem;
    uint64_t base_offset = min_vaddr;
    pos = MH64_SIZE;
    for (uint32_t i = 0; i < ncmds && pos + 8 <= size; i++) {
        uint32_t cmd = read32(data + pos);
        uint32_t cmdsize = read32(data + pos + 4);
        if (cmdsize < 8 || pos + cmdsize > size) break;
        if (cmd == LC_SEGMENT_64 && pos + SEG64_SIZE <= size && !macho_is_pagezero(data + pos + SEG64_SEGNAME)) {
            uint64_t vmaddr = read64(data + pos + SEG64_VMADDR);
            uint64_t fileoff = read64(data + pos + SEG64_FILEOFF);
            uint64_t filesize = read64(data + pos + SEG64_FILESIZE);
            if (filesize > 0 && fileoff + filesize <= size && vmaddr >= base_offset && (vmaddr - base_offset) + filesize <= total_size) {
                memcpy(mem + (vmaddr - base_offset), data + fileoff, (size_t)filesize);
            }
        }
        pos += cmdsize;
    }
    uint64_t stack_sz = MACHO_ALIGN_UP(MACHO_DEFAULT_STACK, MACHO_PAGE_SIZE);
    uint8_t* stack = (uint8_t*)alloc(stack_sz);
    if (!stack) return 0;
    memset(stack, 0, stack_sz);
    out->memory_base = mem;
    out->memory_size = total_size;
    out->load_base = load_base;
    out->entry_addr = load_base + (out->info.entry_point - base_offset);
    out->stack_base = stack;
    out->stack_size = stack_sz;
    return 1;
}
