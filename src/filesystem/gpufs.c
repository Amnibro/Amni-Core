#include <string.h>
#include "amni_core/gpufs.h"
void gpufs_init(gpufs_t* fs, uint8_t* vram_base, uint32_t vram_size) {
    memset(fs, 0, sizeof(*fs));
    fs->vram_base = vram_base;
    fs->vram_size = vram_size;
    fs->next_id = 1u;
    gpufs_node_t* root = &fs->nodes[fs->node_count++];
    root->id = 0u;
    root->type = GPUFS_NODE_DIR;
    root->parent_id = 0u;
    strncpy(root->name, "/", GPUFS_NAME_LEN - 1);
}
static gpufs_node_t* alloc_node(gpufs_t* fs) {
    return (fs->node_count < GPUFS_MAX_FILES + GPUFS_MAX_DIRS) ? &fs->nodes[fs->node_count++] : 0;
}
uint32_t gpufs_mkdir(gpufs_t* fs, uint32_t parent_id, const char* name) {
    gpufs_node_t* n = alloc_node(fs);
    if (!n) return GPUFS_INVALID_FD;
    n->id = fs->next_id++;
    n->type = GPUFS_NODE_DIR;
    n->parent_id = parent_id;
    strncpy(n->name, name, GPUFS_NAME_LEN - 1);
    n->mtime_tick = fs->tick;
    return n->id;
}
uint32_t gpufs_create(gpufs_t* fs, uint32_t parent_id, const char* name) {
    gpufs_node_t* n = alloc_node(fs);
    if (!n) return GPUFS_INVALID_FD;
    n->id = fs->next_id++;
    n->type = GPUFS_NODE_FILE;
    n->parent_id = parent_id;
    n->vram_offset = fs->vram_cursor;
    n->size = 0;
    strncpy(n->name, name, GPUFS_NAME_LEN - 1);
    n->mtime_tick = fs->tick;
    return n->id;
}
uint32_t gpufs_open(gpufs_t* fs, uint32_t node_id, uint8_t writable) {
    for (uint32_t i = 0; i < GPUFS_MAX_OPEN; i++) {
        gpufs_fd_t* fd = &fs->fds[i];
        if (fd->open) continue;
        fd->node_id = node_id;
        fd->cursor = 0;
        fd->writable = writable;
        fd->open = 1;
        return i;
    }
    return GPUFS_INVALID_FD;
}
int gpufs_write(gpufs_t* fs, uint32_t fd, const uint8_t* data, uint32_t len) {
    if (fd >= GPUFS_MAX_OPEN || !fs->fds[fd].open || !fs->fds[fd].writable) return 0;
    gpufs_node_t* n = gpufs_node_by_id(fs, fs->fds[fd].node_id);
    if (!n || n->type != GPUFS_NODE_FILE) return 0;
    if (fs->vram_cursor + len > fs->vram_size) return 0;
    memcpy(fs->vram_base + n->vram_offset + fs->fds[fd].cursor, data, len);
    fs->fds[fd].cursor += len;
    n->size = fs->fds[fd].cursor > n->size ? fs->fds[fd].cursor : n->size;
    fs->vram_cursor += (n->vram_offset + len > fs->vram_cursor) ? len : 0;
    n->mtime_tick = fs->tick;
    return (int)len;
}
int gpufs_read(gpufs_t* fs, uint32_t fd, uint8_t* buf, uint32_t len) {
    if (fd >= GPUFS_MAX_OPEN || !fs->fds[fd].open) return 0;
    gpufs_node_t* n = gpufs_node_by_id(fs, fs->fds[fd].node_id);
    if (!n || n->type != GPUFS_NODE_FILE) return 0;
    uint32_t avail = n->size > fs->fds[fd].cursor ? n->size - fs->fds[fd].cursor : 0;
    uint32_t take = len < avail ? len : avail;
    memcpy(buf, fs->vram_base + n->vram_offset + fs->fds[fd].cursor, take);
    fs->fds[fd].cursor += take;
    return (int)take;
}
int gpufs_seek(gpufs_t* fs, uint32_t fd, uint32_t pos) {
    if (fd >= GPUFS_MAX_OPEN || !fs->fds[fd].open) return 0;
    gpufs_node_t* n = gpufs_node_by_id(fs, fs->fds[fd].node_id);
    if (!n) return 0;
    fs->fds[fd].cursor = pos < n->size ? pos : n->size;
    return 1;
}
void gpufs_close(gpufs_t* fs, uint32_t fd) {
    if (fd < GPUFS_MAX_OPEN) fs->fds[fd].open = 0;
}
int gpufs_delete(gpufs_t* fs, uint32_t node_id) {
    for (uint32_t i = 0; i < fs->node_count; i++) {
        if (fs->nodes[i].id != node_id) continue;
        fs->nodes[i].type = GPUFS_NODE_FREE;
        return 1;
    }
    return 0;
}
gpufs_node_t* gpufs_find(gpufs_t* fs, uint32_t parent_id, const char* name) {
    for (uint32_t i = 0; i < fs->node_count; i++) {
        gpufs_node_t* n = &fs->nodes[i];
        if (n->type == GPUFS_NODE_FREE || n->parent_id != parent_id) continue;
        if (strncmp(n->name, name, GPUFS_NAME_LEN) == 0) return n;
    }
    return 0;
}
gpufs_node_t* gpufs_node_by_id(gpufs_t* fs, uint32_t id) {
    for (uint32_t i = 0; i < fs->node_count; i++) {
        if (fs->nodes[i].id == id && fs->nodes[i].type != GPUFS_NODE_FREE) return &fs->nodes[i];
    }
    return 0;
}
uint32_t gpufs_file_count(const gpufs_t* fs) { return fs->node_count; }
