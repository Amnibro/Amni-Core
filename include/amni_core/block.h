#ifndef AMNI_CORE_BLOCK_H
#define AMNI_CORE_BLOCK_H
#include <stdint.h>
#define AMNI_BLOCK_SECTOR_SIZE 4096u
#define AMNI_BLOCK_MAX_DEVS 16u
typedef struct amni_block_dev amni_block_dev_t;
typedef int(*amni_block_read_fn)(amni_block_dev_t* d, uint64_t lba, uint32_t count, void* buf);
typedef int(*amni_block_write_fn)(amni_block_dev_t* d, uint64_t lba, uint32_t count, const void* buf);
typedef int(*amni_block_flush_fn)(amni_block_dev_t* d);
struct amni_block_dev{
    char name[32];
    uint32_t id;
    uint64_t sector_count;
    uint32_t sector_size;
    amni_block_read_fn read;
    amni_block_write_fn write;
    amni_block_flush_fn flush;
    void* priv;
    uint64_t reads;
    uint64_t writes;
    uint64_t errors;
    uint8_t readonly;
};
typedef struct{
    amni_block_dev_t devs[AMNI_BLOCK_MAX_DEVS];
    uint32_t dev_count;
    uint32_t next_id;
}amni_block_registry_t;
void amni_block_registry_init(amni_block_registry_t* r);
uint32_t amni_block_register(amni_block_registry_t* r, const char* name, uint64_t sector_count, uint32_t sector_size, amni_block_read_fn rd, amni_block_write_fn wr, amni_block_flush_fn fl, void* priv, uint8_t readonly);
amni_block_dev_t* amni_block_find(amni_block_registry_t* r, uint32_t id);
amni_block_dev_t* amni_block_find_name(amni_block_registry_t* r, const char* name);
int amni_block_read(amni_block_dev_t* d, uint64_t lba, uint32_t count, void* buf);
int amni_block_write(amni_block_dev_t* d, uint64_t lba, uint32_t count, const void* buf);
int amni_block_flush(amni_block_dev_t* d);
#endif
