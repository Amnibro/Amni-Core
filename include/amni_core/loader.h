#ifndef AMNI_CORE_LOADER_H
#define AMNI_CORE_LOADER_H
#include <stdint.h>

/* Binary format detection magic numbers */
#define AMNI_LOADER_MAGIC_PE     0x5A4Du      /* 'MZ' */
#define AMNI_LOADER_MAGIC_ELF    0x464C457Fu  /* '\x7fELF' */
#define AMNI_LOADER_MAGIC_MACHO  0xFEEDFACFu  /* Mach-O 64-bit */

#define AMNI_LOADER_MAX_SECTIONS  32u
#define AMNI_LOADER_MAX_IMPORTS   64u
#define AMNI_LOADER_SECTION_NAME  16u

typedef enum {
    AMNI_FORMAT_UNKNOWN = 0,
    AMNI_FORMAT_PE,
    AMNI_FORMAT_ELF,
    AMNI_FORMAT_MACHO
} amni_binary_format_t;

/* Section flags */
#define AMNI_SEC_READ    0x01u
#define AMNI_SEC_WRITE   0x02u
#define AMNI_SEC_EXEC    0x04u
#define AMNI_SEC_BSS     0x08u

/* Section descriptor */
typedef struct {
    char name[AMNI_LOADER_SECTION_NAME];
    uint64_t vaddr;           /* virtual address */
    uint64_t file_offset;     /* offset in binary */
    uint32_t size;            /* size in memory */
    uint32_t file_size;       /* size on disk (may be < size for BSS) */
    uint32_t flags;           /* AMNI_SEC_* */
} amni_section_t;

/* Import descriptor */
typedef struct {
    char lib_name[AMNI_LOADER_SECTION_NAME];
    char sym_name[AMNI_LOADER_SECTION_NAME];
    uint64_t iat_offset;      /* offset into IAT/GOT */
} amni_import_t;

/* Loaded binary info */
typedef struct {
    amni_binary_format_t format;
    uint64_t entry_point;
    uint64_t image_base;
    uint32_t image_size;
    uint32_t stack_size;

    amni_section_t sections[AMNI_LOADER_MAX_SECTIONS];
    uint32_t section_count;

    amni_import_t imports[AMNI_LOADER_MAX_IMPORTS];
    uint32_t import_count;

    uint8_t is_pie;           /* position-independent */
    uint8_t is_64bit;
    uint16_t machine;         /* architecture identifier */
    uint8_t has_interp;       /* ELF has a PT_INTERP -> dynamically linked */
    char interp[64];          /* PT_INTERP path (e.g. /lib/ld-musl-x86_64.so.1) */
} amni_loaded_binary_t;

/* Format detection */
amni_binary_format_t amni_loader_detect(const uint8_t* data, uint32_t size);

/* Format-specific parsers */
int amni_loader_parse_pe(const uint8_t* data, uint32_t size, amni_loaded_binary_t* out);
int amni_loader_parse_elf(const uint8_t* data, uint32_t size, amni_loaded_binary_t* out);
int amni_loader_parse_macho(const uint8_t* data, uint32_t size, amni_loaded_binary_t* out);

/* Unified loader — detect + parse */
int amni_loader_exec(const uint8_t* data, uint32_t size, amni_loaded_binary_t* out);

/* Loaded image — binary loaded into memory ready for execution */
typedef struct {
    amni_loaded_binary_t info;      /* parsed metadata */
    uint8_t* memory_base;           /* allocated memory for segments */
    uint64_t memory_size;           /* total allocated bytes */
    uint64_t load_base;             /* actual load address */
    uint64_t entry_addr;            /* adjusted entry point */
    uint8_t* stack_base;            /* allocated stack */
    uint64_t stack_size;            /* stack size in bytes */
    uint8_t win_exec;               /* ET_EXEC loaded via paging-window (entry_addr is the linked vaddr) */
} amni_loaded_image_t;

/* Load ELF into memory: allocate pages, copy segments, apply relocations.
   alloc_fn: allocate N bytes of memory (e.g. wrapper around gBS->allocate_pages).
   Returns 1 on success. */
typedef void* (*amni_alloc_fn)(uint64_t size);
int amni_elf_load(const uint8_t* data, uint32_t size, amni_alloc_fn alloc, amni_loaded_image_t* out);
void amni_elf_set_fixed_alloc(void* (*f)(uint64_t, uint64_t));
void amni_elf_set_window_alloc(uint64_t (*f)(uint64_t vstart, uint64_t span));
void amni_elf_set_low_alloc(amni_alloc_fn f);
int amni_pe_load(const uint8_t* data, uint32_t size, amni_alloc_fn alloc, amni_loaded_image_t* out);
int amni_macho_load(const uint8_t* data, uint32_t size, amni_alloc_fn alloc, amni_loaded_image_t* out);

/* Resolve a PE's imports: walk the import directory, and for each (dll, func)
   write the address returned by `resolve` into the corresponding IAT slot.
   Returns 1 on success; sets out->info.import_count to the number bound. */
typedef uint64_t (*amni_pe_resolver_fn)(const char* dll, const char* func);
int amni_pe_resolve_imports(amni_loaded_image_t* img, const uint8_t* data, uint32_t size, amni_pe_resolver_fn resolve);
uint64_t amni_pe_get_export(amni_loaded_image_t* img, const char* name);
uint32_t amni_pe_export_count(amni_loaded_image_t* img, const char** first_name);
int amni_pe_import_dlls(const uint8_t* data, uint32_t size, char names[][80], int maxn);

#endif
