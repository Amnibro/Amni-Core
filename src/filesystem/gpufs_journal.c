#include <string.h>
#include "amni_core/gpufs_journal.h"

void amni_journal_init(amni_journal_t* j) {
    memset(j, 0, sizeof(*j));
    j->next_seq = 1;
}

int amni_journal_append(amni_journal_t* j, amni_jrnl_op_t op, uint32_t node_id,
                        uint32_t parent_id, uint64_t offset, uint32_t size,
                        const uint8_t* data, uint32_t data_len, uint64_t timestamp) {
    if (!j || j->count >= AMNI_JOURNAL_MAX_ENTRIES) return 0;

    amni_jrnl_entry_t* e = &j->entries[j->tail];
    memset(e, 0, sizeof(*e));
    e->seq_num = j->next_seq++;
    e->op = op;
    e->node_id = node_id;
    e->parent_id = parent_id;
    e->offset = offset;
    e->size = size;
    e->timestamp = timestamp;
    e->committed = 0;

    if (data && data_len > 0) {
        if (data_len > AMNI_JOURNAL_DATA_SIZE) data_len = AMNI_JOURNAL_DATA_SIZE;
        memcpy(e->data, data, data_len);
    }

    j->tail = (j->tail + 1) % AMNI_JOURNAL_MAX_ENTRIES;
    j->count++;
    j->total_ops++;
    return (int)e->seq_num;
}

int amni_journal_commit(amni_journal_t* j, uint32_t seq_num) {
    if (!j) return 0;
    for (uint32_t i = 0; i < j->count; i++) {
        uint32_t idx = (j->head + i) % AMNI_JOURNAL_MAX_ENTRIES;
        if (j->entries[idx].seq_num == seq_num) {
            j->entries[idx].committed = 1;
            return 1;
        }
    }
    return 0;
}

int amni_journal_checkpoint(amni_journal_t* j, uint64_t timestamp) {
    if (!j) return 0;
    /* Remove all committed entries up to this point */
    uint32_t removed = 0;
    while (j->count > 0) {
        amni_jrnl_entry_t* e = &j->entries[j->head];
        if (!e->committed) break;
        j->checkpoint_seq = e->seq_num;
        j->head = (j->head + 1) % AMNI_JOURNAL_MAX_ENTRIES;
        j->count--;
        removed++;
    }
    /* Add a checkpoint marker */
    if (removed > 0) {
        amni_journal_append(j, AMNI_JRNL_CHECKPOINT, 0, 0, 0, 0, 0, 0, timestamp);
        /* Auto-commit the checkpoint entry */
        uint32_t last = (j->tail == 0) ? AMNI_JOURNAL_MAX_ENTRIES - 1 : j->tail - 1;
        j->entries[last].committed = 1;
    }
    return (int)removed;
}

int amni_journal_replay(amni_journal_t* j, amni_jrnl_entry_t* out, uint32_t from_seq) {
    if (!j || !out) return 0;
    for (uint32_t i = 0; i < j->count; i++) {
        uint32_t idx = (j->head + i) % AMNI_JOURNAL_MAX_ENTRIES;
        if (j->entries[idx].seq_num >= from_seq && !j->entries[idx].committed) {
            *out = j->entries[idx];
            return 1;
        }
    }
    return 0;
}

uint32_t amni_journal_pending_count(const amni_journal_t* j) {
    if (!j) return 0;
    uint32_t count = 0;
    for (uint32_t i = 0; i < j->count; i++) {
        uint32_t idx = (j->head + i) % AMNI_JOURNAL_MAX_ENTRIES;
        if (!j->entries[idx].committed) count++;
    }
    return count;
}

uint32_t amni_journal_committed_count(const amni_journal_t* j) {
    if (!j) return 0;
    uint32_t count = 0;
    for (uint32_t i = 0; i < j->count; i++) {
        uint32_t idx = (j->head + i) % AMNI_JOURNAL_MAX_ENTRIES;
        if (j->entries[idx].committed) count++;
    }
    return count;
}
