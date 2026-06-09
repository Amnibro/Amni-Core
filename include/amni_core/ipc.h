#ifndef AMNI_CORE_IPC_H
#define AMNI_CORE_IPC_H
#include <stdint.h>

#define AMNI_IPC_MAX_PIPES      128u
#define AMNI_IPC_PIPE_BUF       4096u
#define AMNI_IPC_MAX_SHM        64u
#define AMNI_IPC_MAX_MSGQ       64u
#define AMNI_IPC_MSG_MAX_SIZE   256u
#define AMNI_IPC_MSGQ_DEPTH     64u
#define AMNI_IPC_SHM_NAME_LEN   32u
#define AMNI_IPC_INVALID_ID     0xFFFFFFFFu

/* Pipe: unidirectional byte stream */
typedef struct {
    uint32_t id;
    uint8_t buf[AMNI_IPC_PIPE_BUF];
    uint32_t read_pos;
    uint32_t write_pos;
    uint32_t count;
    uint32_t reader_pid;
    uint32_t writer_pid;
    uint8_t open_read;
    uint8_t open_write;
} amni_pipe_t;

/* Shared memory region */
typedef struct {
    uint32_t id;
    uint32_t vram_offset;
    uint32_t size;
    uint32_t ref_count;
    uint32_t owner_pid;
    char name[AMNI_IPC_SHM_NAME_LEN];
    uint8_t active;
} amni_shm_region_t;

/* Message */
typedef struct {
    uint32_t src_pid;
    uint32_t msg_type;
    uint8_t data[AMNI_IPC_MSG_MAX_SIZE];
    uint32_t data_len;
    uint64_t timestamp;
} amni_msg_t;

/* Message queue */
typedef struct {
    uint32_t id;
    amni_msg_t msgs[AMNI_IPC_MSGQ_DEPTH];
    uint32_t head;
    uint32_t tail;
    uint32_t count;
    uint32_t owner_pid;
    uint8_t active;
} amni_msgq_t;

/* IPC context */
typedef struct {
    amni_pipe_t pipes[AMNI_IPC_MAX_PIPES];
    amni_shm_region_t shm_regions[AMNI_IPC_MAX_SHM];
    amni_msgq_t msgqs[AMNI_IPC_MAX_MSGQ];
    uint32_t pipe_count;
    uint32_t shm_count;
    uint32_t msgq_count;
    uint32_t next_pipe_id;
    uint32_t next_shm_id;
    uint32_t next_msgq_id;
} amni_ipc_ctx_t;

void amni_ipc_init(amni_ipc_ctx_t* ctx);

/* Pipes */
uint32_t amni_pipe_create(amni_ipc_ctx_t* ctx, uint32_t reader_pid, uint32_t writer_pid);
int amni_pipe_write(amni_ipc_ctx_t* ctx, uint32_t pipe_id, const uint8_t* data, uint32_t len);
int amni_pipe_read(amni_ipc_ctx_t* ctx, uint32_t pipe_id, uint8_t* buf, uint32_t len);
void amni_pipe_close(amni_ipc_ctx_t* ctx, uint32_t pipe_id, uint8_t close_read, uint8_t close_write);

/* Shared Memory */
uint32_t amni_shm_create(amni_ipc_ctx_t* ctx, const char* name, uint32_t size,
                         uint32_t owner_pid, uint32_t vram_offset);
int amni_shm_attach(amni_ipc_ctx_t* ctx, uint32_t shm_id);
int amni_shm_detach(amni_ipc_ctx_t* ctx, uint32_t shm_id);
amni_shm_region_t* amni_shm_find(amni_ipc_ctx_t* ctx, const char* name);
uint32_t amni_shm_ref_count(amni_ipc_ctx_t* ctx, uint32_t shm_id);

/* Message Queues */
uint32_t amni_msgq_create(amni_ipc_ctx_t* ctx, uint32_t owner_pid);
int amni_msgq_send(amni_ipc_ctx_t* ctx, uint32_t msgq_id, uint32_t src_pid,
                   uint32_t msg_type, const uint8_t* data, uint32_t len, uint64_t timestamp);
int amni_msgq_recv(amni_ipc_ctx_t* ctx, uint32_t msgq_id, amni_msg_t* out_msg);
uint32_t amni_msgq_pending(const amni_ipc_ctx_t* ctx, uint32_t msgq_id);
int amni_msgq_destroy(amni_ipc_ctx_t* ctx, uint32_t msgq_id);

#endif
