#ifndef AMNI_CORE_GPUFS_H
#define AMNI_CORE_GPUFS_H
#include <stdint.h>
#define GPUFS_MAX_FILES 256u
#define GPUFS_MAX_DIRS 64u
#define GPUFS_NAME_LEN 64u
#define GPUFS_INVALID_FD ((uint32_t)0xFFFFFFFFu)
#define GPUFS_MAX_OPEN 32u
typedef enum {
    GPUFS_NODE_FREE = 0,
    GPUFS_NODE_FILE,
    GPUFS_NODE_DIR
} gpufs_node_type_t;
typedef struct {
    uint32_t id;
    gpufs_node_type_t type;
    uint32_t parent_id;
    uint32_t vram_offset;
    uint32_t size;
    uint64_t mtime_tick;
    char name[GPUFS_NAME_LEN];
} gpufs_node_t;
typedef struct {
    uint32_t node_id;
    uint32_t cursor;
    uint8_t writable;
    uint8_t open;
} gpufs_fd_t;
typedef struct {
    gpufs_node_t nodes[GPUFS_MAX_FILES + GPUFS_MAX_DIRS];
    uint32_t node_count;
    uint32_t next_id;
    uint8_t* vram_base;
    uint32_t vram_size;
    uint32_t vram_cursor;
    gpufs_fd_t fds[GPUFS_MAX_OPEN];
    uint64_t tick;
} gpufs_t;
void gpufs_init(gpufs_t* fs, uint8_t* vram_base, uint32_t vram_size);
uint32_t gpufs_mkdir(gpufs_t* fs, uint32_t parent_id, const char* name);
uint32_t gpufs_create(gpufs_t* fs, uint32_t parent_id, const char* name);
uint32_t gpufs_open(gpufs_t* fs, uint32_t node_id, uint8_t writable);
int gpufs_write(gpufs_t* fs, uint32_t fd, const uint8_t* data, uint32_t len);
int gpufs_read(gpufs_t* fs, uint32_t fd, uint8_t* buf, uint32_t len);
int gpufs_seek(gpufs_t* fs, uint32_t fd, uint32_t pos);
void gpufs_close(gpufs_t* fs, uint32_t fd);
int gpufs_delete(gpufs_t* fs, uint32_t node_id);
gpufs_node_t* gpufs_find(gpufs_t* fs, uint32_t parent_id, const char* name);
gpufs_node_t* gpufs_node_by_id(gpufs_t* fs, uint32_t id);
uint32_t gpufs_file_count(const gpufs_t* fs);
#endif
