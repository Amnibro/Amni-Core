#ifndef AMNI_CORE_GPUFS_JOURNAL_H
#define AMNI_CORE_GPUFS_JOURNAL_H
#include <stdint.h>

#define AMNI_JOURNAL_MAX_ENTRIES 256u
#define AMNI_JOURNAL_DATA_SIZE   64u
#define AMNI_JOURNAL_MAGIC       0x4A524E4Cu  /* 'JRNL' */

/* Journal operation types */
typedef enum {
    AMNI_JRNL_NOP = 0,
    AMNI_JRNL_CREATE,
    AMNI_JRNL_DELETE,
    AMNI_JRNL_WRITE,
    AMNI_JRNL_MKDIR,
    AMNI_JRNL_RENAME,
    AMNI_JRNL_CHECKPOINT
} amni_jrnl_op_t;

/* Journal entry */
typedef struct {
    uint32_t seq_num;
    amni_jrnl_op_t op;
    uint32_t node_id;
    uint32_t parent_id;
    uint64_t offset;
    uint32_t size;
    uint8_t  data[AMNI_JOURNAL_DATA_SIZE]; /* inline data for small ops */
    uint64_t timestamp;
    uint8_t  committed;
} amni_jrnl_entry_t;

/* Journal state */
typedef struct {
    amni_jrnl_entry_t entries[AMNI_JOURNAL_MAX_ENTRIES];
    uint32_t head;
    uint32_t tail;
    uint32_t count;
    uint32_t next_seq;
    uint32_t checkpoint_seq;  /* last checkpoint sequence number */
    uint64_t total_ops;
} amni_journal_t;

void amni_journal_init(amni_journal_t* j);
int amni_journal_append(amni_journal_t* j, amni_jrnl_op_t op, uint32_t node_id,
                        uint32_t parent_id, uint64_t offset, uint32_t size,
                        const uint8_t* data, uint32_t data_len, uint64_t timestamp);
int amni_journal_commit(amni_journal_t* j, uint32_t seq_num);
int amni_journal_checkpoint(amni_journal_t* j, uint64_t timestamp);
int amni_journal_replay(amni_journal_t* j, amni_jrnl_entry_t* out, uint32_t from_seq);
uint32_t amni_journal_pending_count(const amni_journal_t* j);
uint32_t amni_journal_committed_count(const amni_journal_t* j);

#endif
