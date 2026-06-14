#include <string.h>
#include "amni_core/loader.h"

/* ELF64 header offsets */
#define ELF_EI_CLASS      4u
#define ELF_EI_DATA       5u
#define ELF_E_TYPE        16u
#define ELF_E_MACHINE     18u
#define ELF_E_ENTRY       24u
#define ELF_E_PHOFF       32u
#define ELF_E_SHOFF       40u
#define ELF_E_PHENTSIZE   54u
#define ELF_E_PHNUM       56u
#define ELF_E_SHENTSIZE   58u
#define ELF_E_SHNUM       60u
#define ELF_E_SHSTRNDX    62u
#define ELF_HDR_SIZE      64u

/* ELF class */
#define ELFCLASS32 1u
#define ELFCLASS64 2u

/* ELF types */
#define ET_EXEC 2u
#define ET_DYN  3u

/* Machine types */
#define EM_386    3u
#define EM_X86_64 62u
#define EM_AARCH64 183u

/* Program header types */
#define PT_NULL    0u
#define PT_LOAD    1u
#define PT_DYNAMIC 2u
#define PT_INTERP  3u
#define PT_GNU_STACK 0x6474E551u

/* Program header flags */
#define PF_X 1u
#define PF_W 2u
#define PF_R 4u

/* ELF64 program header offsets */
#define PHDR64_TYPE    0u
#define PHDR64_FLAGS   4u
#define PHDR64_OFFSET  8u
#define PHDR64_VADDR   16u
#define PHDR64_FILESZ  32u
#define PHDR64_MEMSZ   40u
#define PHDR64_SIZE    56u

/* ELF32 program header offsets */
#define PHDR32_TYPE    0u
#define PHDR32_OFFSET  4u
#define PHDR32_VADDR   8u
#define PHDR32_FILESZ  16u
#define PHDR32_MEMSZ   20u
#define PHDR32_FLAGS   24u
#define PHDR32_SIZE    32u

static uint16_t read16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t read32(const uint8_t* p) { return (uint32_t)(p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24)); }
static uint64_t read64(const uint8_t* p) { return (uint64_t)read32(p) | ((uint64_t)read32(p + 4) << 32); }

int amni_loader_parse_elf(const uint8_t* data, uint32_t size, amni_loaded_binary_t* out) {
    if (!data || !out || size < ELF_HDR_SIZE) return 0;
    memset(out, 0, sizeof(*out));

    /* Verify ELF magic: 0x7f 'E' 'L' 'F' */
    if (data[0] != 0x7Fu || data[1] != 'E' || data[2] != 'L' || data[3] != 'F')
        return 0;

    uint8_t elf_class = data[ELF_EI_CLASS];
    int is_64 = (elf_class == ELFCLASS64);
    out->is_64bit = is_64 ? 1 : 0;
    out->format = AMNI_FORMAT_ELF;

    uint16_t e_type = read16(data + ELF_E_TYPE);
    out->machine = read16(data + ELF_E_MACHINE);
    out->is_pie = (e_type == ET_DYN) ? 1 : 0;

    if (is_64) {
        out->entry_point = read64(data + ELF_E_ENTRY);
        uint64_t ph_off = read64(data + ELF_E_PHOFF);
        uint16_t ph_size = read16(data + ELF_E_PHENTSIZE);
        uint16_t ph_num = read16(data + ELF_E_PHNUM);

        uint64_t min_vaddr = ~0ull, max_vaddr = 0;

        for (uint16_t i = 0; i < ph_num; i++) {
            uint64_t off = ph_off + (uint64_t)i * ph_size;
            if (off + PHDR64_SIZE > size) break;

            const uint8_t* ph = data + off;
            uint32_t p_type = read32(ph + PHDR64_TYPE);

            if (p_type == PT_LOAD) {
                uint64_t p_vaddr = read64(ph + PHDR64_VADDR);
                uint64_t p_filesz = read64(ph + PHDR64_FILESZ);
                uint64_t p_memsz = read64(ph + PHDR64_MEMSZ);
                uint64_t p_offset = read64(ph + PHDR64_OFFSET);
                uint32_t p_flags = read32(ph + PHDR64_FLAGS);

                if (out->section_count < AMNI_LOADER_MAX_SECTIONS) {
                    amni_section_t* s = &out->sections[out->section_count++];
                    s->name[0] = '\0'; /* ELF segments don't have names like sections */
                    s->vaddr = p_vaddr;
                    s->file_offset = p_offset;
                    s->size = (uint32_t)p_memsz;
                    s->file_size = (uint32_t)p_filesz;
                    s->flags = 0;
                    if (p_flags & PF_R) s->flags |= AMNI_SEC_READ;
                    if (p_flags & PF_W) s->flags |= AMNI_SEC_WRITE;
                    if (p_flags & PF_X) s->flags |= AMNI_SEC_EXEC;
                    if (p_filesz < p_memsz) s->flags |= AMNI_SEC_BSS;
                }

                if (p_vaddr < min_vaddr) min_vaddr = p_vaddr;
                if (p_vaddr + p_memsz > max_vaddr) max_vaddr = p_vaddr + p_memsz;
            } else if (p_type == PT_GNU_STACK) {
                uint64_t p_memsz = read64(ph + PHDR64_MEMSZ);
                out->stack_size = (uint32_t)p_memsz;
            } else if (p_type == PT_INTERP) {
                uint64_t p_offset = read64(ph + PHDR64_OFFSET);
                uint64_t p_filesz = read64(ph + PHDR64_FILESZ);
                if (p_offset < size && p_filesz > 0 && p_filesz < sizeof(out->interp)) {
                    uint64_t n = (p_offset + p_filesz <= size) ? p_filesz : (size - p_offset);
                    for (uint64_t k = 0; k < n && k < sizeof(out->interp) - 1; k++) out->interp[k] = (char)data[p_offset + k];
                    out->interp[(n < sizeof(out->interp) - 1) ? n : sizeof(out->interp) - 1] = '\0';
                    out->has_interp = 1;
                }
            }
        }

        if (min_vaddr != ~0ull) {
            out->image_base = min_vaddr;
            out->image_size = (uint32_t)(max_vaddr - min_vaddr);
        }
    } else {
        /* 32-bit ELF */
        out->entry_point = read32(data + 24);
        uint32_t ph_off = read32(data + 28);
        uint16_t ph_size = read16(data + 42);
        uint16_t ph_num = read16(data + 44);

        uint32_t min_vaddr = 0xFFFFFFFFu, max_vaddr = 0;

        for (uint16_t i = 0; i < ph_num; i++) {
            uint32_t off = ph_off + (uint32_t)i * ph_size;
            if (off + PHDR32_SIZE > size) break;

            const uint8_t* ph = data + off;
            uint32_t p_type = read32(ph + PHDR32_TYPE);

            if (p_type == PT_LOAD) {
                uint32_t p_vaddr = read32(ph + PHDR32_VADDR);
                uint32_t p_filesz = read32(ph + PHDR32_FILESZ);
                uint32_t p_memsz = read32(ph + PHDR32_MEMSZ);
                uint32_t p_offset = read32(ph + PHDR32_OFFSET);
                uint32_t p_flags = read32(ph + PHDR32_FLAGS);

                if (out->section_count < AMNI_LOADER_MAX_SECTIONS) {
                    amni_section_t* s = &out->sections[out->section_count++];
                    s->name[0] = '\0';
                    s->vaddr = p_vaddr;
                    s->file_offset = p_offset;
                    s->size = p_memsz;
                    s->file_size = p_filesz;
                    s->flags = 0;
                    if (p_flags & PF_R) s->flags |= AMNI_SEC_READ;
                    if (p_flags & PF_W) s->flags |= AMNI_SEC_WRITE;
                    if (p_flags & PF_X) s->flags |= AMNI_SEC_EXEC;
                    if (p_filesz < p_memsz) s->flags |= AMNI_SEC_BSS;
                }

                if (p_vaddr < min_vaddr) min_vaddr = p_vaddr;
                if (p_vaddr + p_memsz > max_vaddr) max_vaddr = p_vaddr + p_memsz;
            } else if (p_type == PT_GNU_STACK) {
                out->stack_size = read32(ph + 20);
            } else if (p_type == PT_INTERP) {
                uint32_t p_offset = read32(ph + 4); uint32_t p_filesz = read32(ph + 16);
                if (p_offset < size && p_filesz > 0 && p_filesz < sizeof(out->interp)) {
                    uint32_t n = (p_offset + p_filesz <= size) ? p_filesz : (size - p_offset);
                    for (uint32_t k = 0; k < n && k < sizeof(out->interp) - 1; k++) out->interp[k] = (char)data[p_offset + k];
                    out->interp[(n < sizeof(out->interp) - 1) ? n : sizeof(out->interp) - 1] = '\0';
                    out->has_interp = 1;
                }
            }
        }

        if (min_vaddr != 0xFFFFFFFFu) {
            out->image_base = min_vaddr;
            out->image_size = max_vaddr - min_vaddr;
        }
    }

    return 1;
}

/* --- Real ELF loading: allocate memory, copy segments, relocate --- */

/* Dynamic section tag types */
#define DT_NULL    0
#define DT_RELA    7
#define DT_RELASZ  8
#define DT_RELAENT 9

/* Relocation types */
#define R_X86_64_RELATIVE 8u

/* ELF64 section header offsets */
#define SHDR64_TYPE   4u
#define SHDR64_OFFSET 24u
#define SHDR64_SIZE   32u
#define SHDR64_SIZE_TOTAL 64u
#define SHT_DYNAMIC   6u
#define SHT_RELA      4u

/* Elf64_Rela layout */
#define RELA64_OFFSET 0u
#define RELA64_INFO   8u
#define RELA64_ADDEND 16u
#define RELA64_SIZE   24u

#define PAGE_SIZE 4096u
#define ALIGN_UP(x, a) (((x) + (a) - 1) & ~((a) - 1))
#define DEFAULT_STACK_SIZE (64u * 1024u)

static void* (*g_fixed_alloc)(uint64_t addr, uint64_t size) = 0;
void amni_elf_set_fixed_alloc(void* (*f)(uint64_t, uint64_t)) { g_fixed_alloc = f; }
static uint64_t (*g_win_alloc)(uint64_t vstart, uint64_t span) = 0;
void amni_elf_set_window_alloc(uint64_t (*f)(uint64_t, uint64_t)) { g_win_alloc = f; }
#define DT_REL_386 17u
#define DT_RELSZ_386 18u
#define DT_RELENT_386 19u
#define R_386_RELATIVE 8u
static amni_alloc_fn g_low_alloc = 0;
void amni_elf_set_low_alloc(amni_alloc_fn f) { g_low_alloc = f; }
static int load_elf32(const uint8_t* data, uint32_t size, amni_alloc_fn alloc, amni_loaded_image_t* out) {
    alloc = g_low_alloc ? g_low_alloc : alloc;
    uint32_t ph_off = read32(data + 28); uint16_t ph_size = read16(data + 42); uint16_t ph_num = read16(data + 44);
    uint32_t min_vaddr = 0xFFFFFFFFu, max_vaddr = 0;
    for (uint16_t i = 0; i < ph_num; i++) { uint32_t off = ph_off + (uint32_t)i * ph_size; if (off + PHDR32_SIZE > size) break; const uint8_t* ph = data + off; if (read32(ph + PHDR32_TYPE) != PT_LOAD) continue; uint32_t v = read32(ph + 8), m = read32(ph + 20); if (v < min_vaddr) min_vaddr = v; if (v + m > max_vaddr) max_vaddr = v + m; }
    if (min_vaddr >= max_vaddr) return 0;
    uint32_t total_size = ALIGN_UP(max_vaddr - min_vaddr, PAGE_SIZE);
    uint8_t* mem = (uint8_t*)alloc(total_size); if (!mem) return 0; memset(mem, 0, total_size);
    uint64_t load_base = (uint64_t)(uintptr_t)mem; uint32_t base_offset = min_vaddr;
    for (uint16_t i = 0; i < ph_num; i++) { uint32_t off = ph_off + (uint32_t)i * ph_size; if (off + PHDR32_SIZE > size) break; const uint8_t* ph = data + off; if (read32(ph + PHDR32_TYPE) != PT_LOAD) continue; uint32_t p_offset = read32(ph + 4), p_vaddr = read32(ph + 8), p_filesz = read32(ph + 16); uint8_t* dest = mem + (p_vaddr - base_offset); (p_filesz > 0 && p_offset + p_filesz <= size) ? (memcpy(dest, data + p_offset, (size_t)p_filesz), 0) : 0; }
    if (out->info.is_pie) {
        for (uint16_t i = 0; i < ph_num; i++) { uint32_t off = ph_off + (uint32_t)i * ph_size; if (off + PHDR32_SIZE > size) break; const uint8_t* ph = data + off; if (read32(ph + PHDR32_TYPE) != PT_DYNAMIC) continue; uint32_t dyn_vaddr = read32(ph + 8), dyn_memsz = read32(ph + 20); uint8_t* dyn = mem + (dyn_vaddr - base_offset); uint32_t rel_off = 0, rel_sz = 0, rel_ent = 8; for (uint32_t d = 0; d + 8 <= dyn_memsz; d += 8) { uint32_t tag = read32(dyn + d), val = read32(dyn + d + 4); if (tag == DT_NULL) break; (tag == DT_REL_386) ? (rel_off = val) : ((tag == DT_RELSZ_386) ? (rel_sz = val) : ((tag == DT_RELENT_386) ? (rel_ent = val) : 0)); } if (rel_off && rel_sz && rel_ent >= 8) { uint8_t* rb = mem + (rel_off - base_offset); uint32_t delta = (uint32_t)(load_base - base_offset); for (uint32_t r = 0; r < rel_sz; r += rel_ent) { uint32_t r_offset = read32(rb + r), r_info = read32(rb + r + 4); if ((r_info & 0xFFu) == R_386_RELATIVE) { uint8_t* tgt = mem + (r_offset - base_offset); uint32_t cur = read32(tgt); uint32_t nv = cur + delta; tgt[0] = (uint8_t)nv; tgt[1] = (uint8_t)(nv >> 8); tgt[2] = (uint8_t)(nv >> 16); tgt[3] = (uint8_t)(nv >> 24); } } } break; }
    }
    uint64_t stack_sz = out->info.stack_size ? out->info.stack_size : DEFAULT_STACK_SIZE; stack_sz = ALIGN_UP(stack_sz, PAGE_SIZE);
    uint8_t* stack = (uint8_t*)alloc(stack_sz); if (!stack) return 0; memset(stack, 0, stack_sz);
    out->memory_base = mem; out->memory_size = total_size; out->load_base = load_base; out->entry_addr = load_base + (out->info.entry_point - base_offset); out->stack_base = stack; out->stack_size = stack_sz;
    return 1;
}
int amni_elf_load(const uint8_t* data, uint32_t size, amni_alloc_fn alloc, amni_loaded_image_t* out) {
    if (!data || !out || !alloc || size < ELF_HDR_SIZE) return 0;
    memset(out, 0, sizeof(*out));

    /* Parse metadata first */
    if (!amni_loader_parse_elf(data, size, &out->info)) return 0;
    if (!out->info.is_64bit) return (out->info.machine == EM_386) ? load_elf32(data, size, alloc, out) : 0;
    if (out->info.machine != EM_X86_64) return 0;

    uint64_t ph_off = read64(data + ELF_E_PHOFF);
    uint16_t ph_size = read16(data + ELF_E_PHENTSIZE);
    uint16_t ph_num = read16(data + ELF_E_PHNUM);

    /* Find min/max vaddr across PT_LOAD segments */
    uint64_t min_vaddr = ~0ull, max_vaddr = 0;
    for (uint16_t i = 0; i < ph_num; i++) {
        uint64_t off = ph_off + (uint64_t)i * ph_size;
        if (off + PHDR64_SIZE > size) break;
        const uint8_t* ph = data + off;
        if (read32(ph + PHDR64_TYPE) != PT_LOAD) continue;
        uint64_t vaddr = read64(ph + PHDR64_VADDR);
        uint64_t memsz = read64(ph + PHDR64_MEMSZ);
        if (vaddr < min_vaddr) min_vaddr = vaddr;
        if (vaddr + memsz > max_vaddr) max_vaddr = vaddr + memsz;
    }
    if (min_vaddr >= max_vaddr) return 0;

    /* Allocate memory for all segments */
    uint8_t* mem; uint64_t total_size;
    if (!out->info.is_pie) {
        uint64_t vstart = min_vaddr & ~0x1FFFFFull;
        uint64_t vend = (max_vaddr + 0x1FFFFFull) & ~0x1FFFFFull;
        total_size = vend - vstart;
        if (!g_win_alloc) return 0;
        uint64_t phys = g_win_alloc(vstart, total_size);
        if (!phys) return 0;
        mem = (uint8_t*)(uintptr_t)phys;
        memset(mem, 0, total_size);
        min_vaddr = vstart;
        out->win_exec = 1;
    } else {
        total_size = ALIGN_UP(max_vaddr - min_vaddr, PAGE_SIZE);
        mem = (uint8_t*)alloc(total_size);
        if (!mem) return 0;
        memset(mem, 0, total_size);
    }

    uint64_t load_base = (uint64_t)mem;
    uint64_t base_offset = min_vaddr; /* subtract this from vaddrs */

    /* Copy PT_LOAD segments into allocated memory */
    for (uint16_t i = 0; i < ph_num; i++) {
        uint64_t off = ph_off + (uint64_t)i * ph_size;
        if (off + PHDR64_SIZE > size) break;
        const uint8_t* ph = data + off;
        if (read32(ph + PHDR64_TYPE) != PT_LOAD) continue;

        uint64_t p_offset = read64(ph + PHDR64_OFFSET);
        uint64_t p_vaddr  = read64(ph + PHDR64_VADDR);
        uint64_t p_filesz = read64(ph + PHDR64_FILESZ);
        (void)read64(ph + PHDR64_MEMSZ); /* p_memsz used for zeroed BSS */

        uint8_t* dest = mem + (p_vaddr - base_offset);
        if (p_filesz > 0 && p_offset + p_filesz <= size) {
            memcpy(dest, data + p_offset, (size_t)p_filesz);
        }
        /* BSS is already zeroed by memset above */
    }

    /* Apply relocations for PIE (ET_DYN) binaries */
    if (out->info.is_pie) {
        /* Find PT_DYNAMIC segment */
        for (uint16_t i = 0; i < ph_num; i++) {
            uint64_t off = ph_off + (uint64_t)i * ph_size;
            if (off + PHDR64_SIZE > size) break;
            const uint8_t* ph = data + off;
            if (read32(ph + PHDR64_TYPE) != PT_DYNAMIC) continue;

            uint64_t dyn_vaddr = read64(ph + PHDR64_VADDR);
            uint64_t dyn_memsz = read64(ph + PHDR64_MEMSZ);
            uint8_t* dyn = mem + (dyn_vaddr - base_offset);

            /* Parse dynamic entries to find DT_RELA and DT_RELASZ */
            uint64_t rela_off = 0, rela_sz = 0, rela_ent = RELA64_SIZE;
            for (uint64_t d = 0; d + 16 <= dyn_memsz; d += 16) {
                uint64_t tag = read64(dyn + d);
                uint64_t val = read64(dyn + d + 8);
                if (tag == DT_NULL) break;
                if (tag == DT_RELA) rela_off = val;
                else if (tag == DT_RELASZ) rela_sz = val;
                else if (tag == DT_RELAENT) rela_ent = val;
            }

            /* Apply RELA relocations */
            if (rela_off && rela_sz && rela_ent >= RELA64_SIZE) {
                uint8_t* rela_base = mem + (rela_off - base_offset);
                for (uint64_t r = 0; r < rela_sz; r += rela_ent) {
                    uint64_t r_offset = read64(rela_base + r + RELA64_OFFSET);
                    uint64_t r_info   = read64(rela_base + r + RELA64_INFO);
                    int64_t  r_addend = (int64_t)read64(rela_base + r + RELA64_ADDEND);
                    uint32_t r_type = (uint32_t)(r_info & 0xFFFFFFFF);

                    if (r_type == R_X86_64_RELATIVE) {
                        uint8_t* target = mem + (r_offset - base_offset);
                        uint64_t val = load_base + (uint64_t)r_addend - base_offset;
                        /* Write 64-bit LE */
                        target[0] = (uint8_t)(val);
                        target[1] = (uint8_t)(val >> 8);
                        target[2] = (uint8_t)(val >> 16);
                        target[3] = (uint8_t)(val >> 24);
                        target[4] = (uint8_t)(val >> 32);
                        target[5] = (uint8_t)(val >> 40);
                        target[6] = (uint8_t)(val >> 48);
                        target[7] = (uint8_t)(val >> 56);
                    }
                    /* Other reloc types: skip for now */
                }
            }
            break;
        }
    }

    /* Allocate stack */
    uint64_t stack_sz = out->info.stack_size ? out->info.stack_size : DEFAULT_STACK_SIZE;
    stack_sz = ALIGN_UP(stack_sz, PAGE_SIZE);
    uint8_t* stack;
    if (out->win_exec) {
        stack_sz = stack_sz > 0x200000u ? 0x200000u : stack_sz;
        uint8_t* raw = (uint8_t*)alloc(stack_sz + 0x200000u);
        if (!raw) return 0;
        stack = (uint8_t*)(uintptr_t)(((uint64_t)(uintptr_t)raw + 0x1FFFFFull) & ~0x1FFFFFull);
    } else {
        stack = (uint8_t*)alloc(stack_sz);
        if (!stack) return 0;
    }
    memset(stack, 0, stack_sz);

    /* Fill output */
    out->memory_base = mem;
    out->memory_size = total_size;
    out->load_base = load_base;
    out->entry_addr = out->win_exec ? out->info.entry_point : (load_base + (out->info.entry_point - base_offset));
    out->stack_base = stack;
    out->stack_size = stack_sz;

    return 1;
}
