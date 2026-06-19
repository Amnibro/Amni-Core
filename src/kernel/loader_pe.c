#include <string.h>
#include "amni_core/loader.h"

/* PE/COFF structure offsets (minimal parsing) */
#define PE_DOS_MAGIC       0x5A4Du
#define PE_LFANEW_OFFSET   0x3Cu  /* offset to PE signature offset */
#define PE_SIGNATURE       0x00004550u  /* 'PE\0\0' */

/* COFF header fields (relative to PE signature + 4) */
#define COFF_MACHINE_OFF    0u
#define COFF_NUM_SECTIONS   2u
#define COFF_OPT_HDR_SIZE   16u

/* Optional header fields (relative to optional header start) */
#define PE_OPT_MAGIC_OFF    0u
#define PE_OPT_ENTRY_OFF    16u
#define PE_OPT_IMAGEBASE32  28u
#define PE_OPT_IMAGEBASE64  24u
#define PE_OPT_IMAGESIZE32  56u
#define PE_OPT_IMAGESIZE64  56u
#define PE_OPT_STACKSIZE32  72u
#define PE_OPT_STACKSIZE64  72u
#define PE_OPT_NUM_RVA32    92u
#define PE_OPT_NUM_RVA64    108u
#define PE_OPT_DATA_DIR32   96u
#define PE_OPT_DATA_DIR64   112u

#define PE32_MAGIC  0x10Bu
#define PE32P_MAGIC 0x20Bu  /* PE32+ (64-bit) */

/* Machine types */
#define PE_MACHINE_I386   0x014Cu
#define PE_MACHINE_AMD64  0x8664u

/* Section header size */
#define PE_SECTION_HDR_SIZE 40u

static uint16_t read16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t read32(const uint8_t* p) { return (uint32_t)(p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24)); }
static uint64_t read64(const uint8_t* p) { return (uint64_t)read32(p) | ((uint64_t)read32(p + 4) << 32); }

int amni_loader_parse_pe(const uint8_t* data, uint32_t size, amni_loaded_binary_t* out) {
    if (!data || !out || size < 64) return 0;
    memset(out, 0, sizeof(*out));

    /* Verify DOS header */
    if (read16(data) != PE_DOS_MAGIC) return 0;

    /* Get PE header offset */
    uint32_t pe_off = read32(data + PE_LFANEW_OFFSET);
    if (pe_off + 24 > size) return 0;

    /* Verify PE signature */
    if (read32(data + pe_off) != PE_SIGNATURE) return 0;

    /* COFF header */
    const uint8_t* coff = data + pe_off + 4;
    uint16_t machine = read16(coff + COFF_MACHINE_OFF);
    uint16_t num_sections = read16(coff + COFF_NUM_SECTIONS);
    uint16_t opt_hdr_size = read16(coff + COFF_OPT_HDR_SIZE);

    if (num_sections > AMNI_LOADER_MAX_SECTIONS) num_sections = AMNI_LOADER_MAX_SECTIONS;

    out->format = AMNI_FORMAT_PE;
    out->machine = machine;

    /* Optional header */
    const uint8_t* opt = coff + 20;
    if ((uint32_t)(opt - data) + opt_hdr_size > size) return 0;

    uint16_t opt_magic = read16(opt + PE_OPT_MAGIC_OFF);
    int is_pe32p = (opt_magic == PE32P_MAGIC);
    out->is_64bit = is_pe32p ? 1 : 0;

    out->entry_point = read32(opt + PE_OPT_ENTRY_OFF);

    if (is_pe32p) {
        out->image_base = read64(opt + PE_OPT_IMAGEBASE64);
        out->image_size = read32(opt + PE_OPT_IMAGESIZE64);
        out->stack_size = (uint32_t)read64(opt + PE_OPT_STACKSIZE64);
    } else {
        out->image_base = read32(opt + PE_OPT_IMAGEBASE32);
        out->image_size = read32(opt + PE_OPT_IMAGESIZE32);
        out->stack_size = read32(opt + PE_OPT_STACKSIZE32);
    }

    /* Entry point is RVA — add image base */
    out->entry_point += out->image_base;

    /* Parse import data directory (RVA at data_dir[1]) */
    uint32_t data_dir_off = is_pe32p ? PE_OPT_DATA_DIR64 : PE_OPT_DATA_DIR32;
    uint32_t num_rva = read32(opt + (is_pe32p ? PE_OPT_NUM_RVA64 : PE_OPT_NUM_RVA32));
    if (num_rva > 1) {
        uint32_t import_rva = read32(opt + data_dir_off + 8); /* dir entry[1] */
        uint32_t import_size = read32(opt + data_dir_off + 12);
        (void)import_rva;
        (void)import_size;
        /* Full IAT parsing would walk the import directory table here */
    }

    /* Section headers */
    const uint8_t* sec_start = opt + opt_hdr_size;
    for (uint16_t i = 0; i < num_sections; i++) {
        const uint8_t* sh = sec_start + (i * PE_SECTION_HDR_SIZE);
        if ((uint32_t)(sh - data) + PE_SECTION_HDR_SIZE > size) break;

        amni_section_t* s = &out->sections[out->section_count++];
        memcpy(s->name, sh, 8);
        s->name[8] = '\0';
        s->size = read32(sh + 8);       /* VirtualSize */
        s->vaddr = read32(sh + 12) + out->image_base; /* VirtualAddress + base */
        s->file_size = read32(sh + 16); /* SizeOfRawData */
        s->file_offset = read32(sh + 20); /* PointerToRawData */

        uint32_t characteristics = read32(sh + 36);
        s->flags = 0;
        if (characteristics & 0x00000020u) s->flags |= AMNI_SEC_EXEC;  /* IMAGE_SCN_CNT_CODE */
        if (characteristics & 0x40000000u) s->flags |= AMNI_SEC_READ;
        if (characteristics & 0x80000000u) s->flags |= AMNI_SEC_WRITE;
        if (characteristics & 0x00000080u) s->flags |= AMNI_SEC_BSS;   /* IMAGE_SCN_CNT_UNINITIALIZED_DATA */
    }

    return 1;
}

#define PAGE_SIZE 4096u
#define ALIGN_UP(x, a) (((x) + (a) - 1) & ~((a) - 1))
#define DEFAULT_STACK_SIZE (1024u * 1024u)

int amni_pe_load(const uint8_t* data, uint32_t size, amni_alloc_fn alloc, amni_loaded_image_t* out) {
    if (!data || !out || !alloc || size < 64) return 0;
    memset(out, 0, sizeof(*out));

    if (!amni_loader_parse_pe(data, size, &out->info)) return 0;

    /* Find memory bounds */
    uint64_t min_vaddr = ~0ull;
    uint64_t max_vaddr = 0;
    
    for (uint32_t i = 0; i < out->info.section_count; i++) {
        amni_section_t* s = &out->info.sections[i];
        if (s->vaddr < min_vaddr) min_vaddr = s->vaddr;
        if (s->vaddr + s->size > max_vaddr) max_vaddr = s->vaddr + s->size;
    }

    if (min_vaddr == ~0ull) return 0;

    /* Base is often image_base, but we calculate size from sections */
    uint64_t base_offset = out->info.image_base;
    uint64_t total_size = ALIGN_UP(max_vaddr - base_offset, PAGE_SIZE);

    uint8_t* mem = (uint8_t*)alloc(total_size);
    if (!mem) return 0;
    memset(mem, 0, total_size);

    uint64_t load_base = (uint64_t)mem;

    /* Copy PE headers (often required by programs reading their own headers) */
    /* sizeOfHeaders is usually bounded. We can just copy the first PAGE_SIZE safely if size permits */
    uint32_t hdr_copy = size < PAGE_SIZE ? size : PAGE_SIZE;
    memcpy(mem, data, hdr_copy);

    /* Copy sections */
    for (uint32_t i = 0; i < out->info.section_count; i++) {
        amni_section_t* s = &out->info.sections[i];
        uint64_t dest_off = s->vaddr - base_offset;
        if (s->file_size > 0 && s->file_offset + s->file_size <= size && dest_off < total_size) {
            uint64_t avail = total_size - dest_off; /* clamp to the allocated image: a malicious SizeOfRawData > VirtualSize must not overflow mem */
            uint32_t cpy = (uint64_t)s->file_size > avail ? (uint32_t)avail : s->file_size;
            memcpy(mem + dest_off, data + s->file_offset, cpy);
        }
    }

    /* Base relocations: IMAGE_DIRECTORY_ENTRY_BASERELOC (index 5). Apply DIR64 fixups
       so a PE loaded at load_base != image_base (AllocateAnyPages) runs correctly. */
    {
        uint32_t pe_off_r = read32(data + PE_LFANEW_OFFSET);
        const uint8_t* opt_r = data + pe_off_r + 4 + 20;
        int pe32p_r = (read16(opt_r + PE_OPT_MAGIC_OFF) == PE32P_MAGIC);
        uint32_t ddoff_r = pe32p_r ? PE_OPT_DATA_DIR64 : PE_OPT_DATA_DIR32;
        uint32_t nrva_r = read32(opt_r + (pe32p_r ? PE_OPT_NUM_RVA64 : PE_OPT_NUM_RVA32));
        int64_t delta = (int64_t)load_base - (int64_t)out->info.image_base;
        if (nrva_r > 5 && delta) {
            uint32_t rva = read32(opt_r + ddoff_r + 40);
            uint32_t rsz = read32(opt_r + ddoff_r + 44);
            for (uint32_t o = 0; rva && o + 8 <= rsz && (uint64_t)rva + o + 8 <= total_size; ) {
                uint32_t prva = read32(mem + rva + o);
                uint32_t bsz = read32(mem + rva + o + 4);
                if (bsz < 8 || o + bsz > rsz) break;
                for (uint32_t k = 0; k < (bsz - 8) / 2; k++) {
                    uint16_t ent = read16(mem + rva + o + 8 + k * 2);
                    if ((ent >> 12) == 10) {
                        uint64_t to = (uint64_t)prva + (ent & 0xFFF);
                        if (to + 8 > total_size) continue;
                        uint8_t* tgt = mem + to;
                        uint64_t v = read64(tgt) + (uint64_t)delta;
                        for (int b = 0; b < 8; b++) tgt[b] = (uint8_t)(v >> (b * 8));
                    } else if ((ent >> 12) == 3) {
                        uint64_t to = (uint64_t)prva + (ent & 0xFFF);
                        if (to + 4 > total_size) continue;
                        uint8_t* tgt = mem + to;
                        uint32_t v = read32(tgt) + (uint32_t)delta;
                        for (int b = 0; b < 4; b++) tgt[b] = (uint8_t)(v >> (b * 8));
                    }
                }
                o += bsz;
            }
        }
    }

    uint64_t stack_sz = out->info.stack_size ? out->info.stack_size : DEFAULT_STACK_SIZE;
    stack_sz = ALIGN_UP(stack_sz, PAGE_SIZE);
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

#define PE_IMPORT_BY_ORDINAL 0x8000000000000000ull
#define IMPORT_DESC_SIZE 20u

int amni_pe_resolve_imports(amni_loaded_image_t* img, const uint8_t* data, uint32_t size, amni_pe_resolver_fn resolve) {
    if (!img || !data || !resolve || !img->memory_base || size < 64) return 0;
    uint8_t* mem = img->memory_base;
    uint64_t total = img->memory_size;

    uint32_t pe_off = read32(data + PE_LFANEW_OFFSET);
    if ((uint64_t)pe_off + 24 > size) return 0;
    const uint8_t* opt = data + pe_off + 4 + 20;
    int pe32p = (read16(opt + PE_OPT_MAGIC_OFF) == PE32P_MAGIC);
    uint32_t ddoff = pe32p ? PE_OPT_DATA_DIR64 : PE_OPT_DATA_DIR32;
    uint32_t nrva = read32(opt + (pe32p ? PE_OPT_NUM_RVA64 : PE_OPT_NUM_RVA32));
    if (nrva < 2) { img->info.import_count = 0; return 1; }

    uint32_t imp_rva = read32(opt + ddoff + 8);
    uint32_t imp_sz = read32(opt + ddoff + 12);
    if (!imp_rva || !imp_sz) { img->info.import_count = 0; return 1; }

    uint32_t ptrsz = pe32p ? 8u : 4u;
    uint64_t ordf = pe32p ? PE_IMPORT_BY_ORDINAL : 0x80000000ull;
    uint32_t bound = 0;
    for (uint32_t di = 0; di < AMNI_LOADER_MAX_IMPORTS && (uint64_t)imp_rva + di * IMPORT_DESC_SIZE + IMPORT_DESC_SIZE <= total; di++) {
        const uint8_t* desc = mem + imp_rva + di * IMPORT_DESC_SIZE;
        uint32_t ilt = read32(desc + 0);
        uint32_t name_rva = read32(desc + 12);
        uint32_t iat = read32(desc + 16);
        if (!ilt && !name_rva && !iat) break;
        if ((uint64_t)name_rva >= total || !iat) continue;
        const char* dll = (const char*)(mem + name_rva);
        uint32_t lookup = ilt ? ilt : iat;
        for (uint32_t k = 0; k < 4096; k++) {
            if ((uint64_t)lookup + (uint64_t)k * ptrsz + ptrsz > total) break;
            if ((uint64_t)iat + (uint64_t)k * ptrsz + ptrsz > total) break;
            uint64_t thunk = pe32p ? read64(mem + lookup + k * ptrsz) : (uint64_t)read32(mem + lookup + k * ptrsz);
            if (!thunk) break;
            uint64_t addr;
            if (thunk & ordf) {
                addr = resolve(dll, "");
            } else {
                uint32_t hint_rva = (uint32_t)(thunk & 0x7FFFFFFFu);
                if ((uint64_t)hint_rva + 3 > total) { addr = 0; }
                else addr = resolve(dll, (const char*)(mem + hint_rva + 2));
            }
            uint8_t* slot = mem + iat + k * ptrsz;
            for (uint32_t b = 0; b < ptrsz; b++) slot[b] = (uint8_t)(addr >> (b * 8));
            bound++;
        }
    }
    if (nrva > 13) {
        uint32_t dly_rva = read32(opt + ddoff + 13 * 8);
        uint32_t dly_sz = read32(opt + ddoff + 13 * 8 + 4);
        if (dly_rva && dly_sz) {
            for (uint32_t di = 0; di < AMNI_LOADER_MAX_IMPORTS && (uint64_t)dly_rva + (uint64_t)di * 32 + 32 <= total; di++) {
                const uint8_t* desc = mem + dly_rva + di * 32;
                uint32_t dname_rva = read32(desc + 4);
                uint32_t diat = read32(desc + 12);
                uint32_t dint = read32(desc + 16);
                if (!dname_rva) break;
                if ((uint64_t)dname_rva >= total || !diat || !dint) continue;
                const char* ddll = (const char*)(mem + dname_rva);
                for (uint32_t k = 0; k < 4096; k++) {
                    if ((uint64_t)dint + (uint64_t)k * ptrsz + ptrsz > total) break;
                    if ((uint64_t)diat + (uint64_t)k * ptrsz + ptrsz > total) break;
                    uint64_t thunk = pe32p ? read64(mem + dint + k * ptrsz) : (uint64_t)read32(mem + dint + k * ptrsz);
                    if (!thunk) break;
                    uint64_t addr;
                    if (thunk & ordf) { addr = resolve(ddll, ""); }
                    else {
                        uint32_t hint_rva = (uint32_t)(thunk & 0x7FFFFFFFu);
                        if ((uint64_t)hint_rva + 3 > total) { addr = 0; }
                        else addr = resolve(ddll, (const char*)(mem + hint_rva + 2));
                    }
                    uint8_t* slot = mem + diat + k * ptrsz;
                    for (uint32_t b = 0; b < ptrsz; b++) slot[b] = (uint8_t)(addr >> (b * 8));
                    bound++;
                }
            }
        }
    }
    img->info.import_count = bound;
    return 1;
}

static int amni_streq_l(const char* a, const char* b) { uint32_t i = 0; for (; a[i] && b[i]; i++) if (a[i] != b[i]) return 0; return a[i] == b[i]; }
/* Parse a loaded PE's export directory; return the address of the named export, or 0. */
uint64_t amni_pe_get_export(amni_loaded_image_t* img, const char* name) {
    if (!img || !img->memory_base || !name) return 0;
    uint8_t* mem = img->memory_base; uint64_t total = img->memory_size;
    if (total < 64 || read16(mem) != PE_DOS_MAGIC) return 0;
    uint32_t pe_off = read32(mem + PE_LFANEW_OFFSET);
    if ((uint64_t)pe_off + 24 > total) return 0;
    const uint8_t* opt = mem + pe_off + 4 + 20;
    int pe32p = (read16(opt + PE_OPT_MAGIC_OFF) == PE32P_MAGIC);
    uint32_t ddoff = pe32p ? PE_OPT_DATA_DIR64 : PE_OPT_DATA_DIR32;
    uint32_t exp_rva = read32(opt + ddoff + 0);
    if (!exp_rva || (uint64_t)exp_rva + 40 > total) return 0;
    const uint8_t* ed = mem + exp_rva;
    uint32_t base = read32(ed + 0x10);
    uint32_t nfuncs = read32(ed + 0x14);
    uint32_t nnames = read32(ed + 0x18);
    uint32_t funcs_rva = read32(ed + 0x1C);
    uint32_t names_rva = read32(ed + 0x20);
    uint32_t ords_rva = read32(ed + 0x24);
    if ((uint64_t)funcs_rva + (uint64_t)nfuncs * 4 > total) return 0;
    if ((uint64_t)names_rva + (uint64_t)nnames * 4 > total) return 0;
    for (uint32_t i = 0; i < nnames; i++) {
        uint32_t nm_rva = read32(mem + names_rva + i * 4);
        if ((uint64_t)nm_rva >= total) continue;
        const char* en = (const char*)(mem + nm_rva);
        if (amni_streq_l(en, name)) {
            uint16_t ord = read16(mem + ords_rva + i * 2);
            (void)base;
            if ((uint64_t)ord >= nfuncs) return 0;
            uint32_t frva = read32(mem + funcs_rva + ord * 4);
            if (!frva || (uint64_t)frva >= total) return 0;
            return (uint64_t)(uintptr_t)(mem + frva);
        }
    }
    return 0;
}
/* Count of named exports + write the i-th export name pointer (for diagnostics). */
uint32_t amni_pe_export_count(amni_loaded_image_t* img, const char** first_name) {
    if (!img || !img->memory_base) return 0;
    uint8_t* mem = img->memory_base; uint64_t total = img->memory_size;
    if (total < 64 || read16(mem) != PE_DOS_MAGIC) return 0;
    uint32_t pe_off = read32(mem + PE_LFANEW_OFFSET);
    if ((uint64_t)pe_off + 24 > total) return 0;
    const uint8_t* opt = mem + pe_off + 4 + 20;
    int pe32p = (read16(opt + PE_OPT_MAGIC_OFF) == PE32P_MAGIC);
    uint32_t ddoff = pe32p ? PE_OPT_DATA_DIR64 : PE_OPT_DATA_DIR32;
    uint32_t exp_rva = read32(opt + ddoff + 0);
    if (!exp_rva || (uint64_t)exp_rva + 40 > total) return 0;
    const uint8_t* ed = mem + exp_rva;
    uint32_t nnames = read32(ed + 0x18);
    uint32_t names_rva = read32(ed + 0x20);
    if (first_name && nnames && (uint64_t)names_rva + 4 <= total) {
        uint32_t nm_rva = read32(mem + names_rva);
        if ((uint64_t)nm_rva < total) *first_name = (const char*)(mem + nm_rva);
    }
    return nnames;
}
static uint32_t pe_rva2off(const uint8_t* data, uint32_t pe_off, uint32_t rva) {
    uint16_t nsec = read16(data + pe_off + 4 + 2);
    uint16_t optsz = read16(data + pe_off + 4 + 16);
    const uint8_t* sh = data + pe_off + 4 + 20 + optsz;
    for (int i = 0; i < nsec; i++) {
        uint32_t va = read32(sh + i * 40 + 12), rs = read32(sh + i * 40 + 16), pr = read32(sh + i * 40 + 20);
        if (rva >= va && rva < va + rs) return pr + (rva - va);
    }
    return 0;
}
/* Parse import DLL names from a RAW (unloaded) PE file. Fills names[][80], returns count. */
int amni_pe_import_dlls(const uint8_t* data, uint32_t size, char names[][80], int maxn) {
    if (!data || size < 64 || read16(data) != PE_DOS_MAGIC) return 0;
    uint32_t pe_off = read32(data + PE_LFANEW_OFFSET);
    if ((uint64_t)pe_off + 24 > size) return 0;
    const uint8_t* opt = data + pe_off + 4 + 20;
    int pe32p = (read16(opt + PE_OPT_MAGIC_OFF) == PE32P_MAGIC);
    uint32_t ddoff = pe32p ? PE_OPT_DATA_DIR64 : PE_OPT_DATA_DIR32;
    uint32_t imp_rva = read32(opt + ddoff + 8);
    if (!imp_rva) return 0;
    uint32_t io = pe_rva2off(data, pe_off, imp_rva);
    if (!io) return 0;
    int cnt = 0;
    for (int di = 0; di < 512 && cnt < maxn; di++) {
        if ((uint64_t)io + di * 20 + 20 > size) break;
        const uint8_t* desc = data + io + di * 20;
        uint32_t ilt = read32(desc + 0), name_rva = read32(desc + 12), iat = read32(desc + 16);
        if (!ilt && !name_rva && !iat) break;
        if (!name_rva) continue;
        uint32_t no = pe_rva2off(data, pe_off, name_rva);
        if (!no || no >= size) continue;
        const char* nm = (const char*)(data + no);
        int j = 0; for (; nm[j] && j < 79 && (uint64_t)no + j < size; j++) names[cnt][j] = nm[j];
        names[cnt][j] = 0; cnt++;
    }
    return cnt;
}
