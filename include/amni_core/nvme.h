#ifndef AMNI_CORE_NVME_H
#define AMNI_CORE_NVME_H
#include <stdint.h>

#define AMNI_NVME_MAX_NAMESPACES 8u
#define AMNI_NVME_SQ_DEPTH       64u
#define AMNI_NVME_CQ_DEPTH       64u
#define AMNI_NVME_SECTOR_SIZE    512u

/* NVMe opcodes */
#define AMNI_NVME_OP_READ        0x02u
#define AMNI_NVME_OP_WRITE       0x01u
#define AMNI_NVME_OP_IDENTIFY    0x06u
#define AMNI_NVME_OP_FLUSH       0x00u

/* Submission queue entry */
typedef struct {
    uint8_t  opcode;
    uint8_t  flags;
    uint16_t cid;        /* command ID */
    uint32_t nsid;       /* namespace ID */
    uint64_t slba;       /* starting LBA */
    uint32_t nlb;        /* number of logical blocks (0-based) */
    uint32_t prp1;       /* physical region page 1 (VRAM offset) */
    uint8_t  status;     /* 0=pending, 1=completed, 2=error */
} amni_nvme_sqe_t;

/* Completion queue entry */
typedef struct {
    uint16_t cid;
    uint16_t status;     /* 0=success, nonzero=error code */
    uint32_t result;     /* command-specific result */
} amni_nvme_cqe_t;

/* NVMe namespace */
typedef struct {
    uint32_t nsid;
    uint64_t size_sectors;
    uint32_t sector_size;
    uint8_t  active;
} amni_nvme_namespace_t;

/* NVMe controller */
typedef struct {
    amni_nvme_namespace_t namespaces[AMNI_NVME_MAX_NAMESPACES];
    uint32_t ns_count;

    /* Submission queue */
    amni_nvme_sqe_t sq[AMNI_NVME_SQ_DEPTH];
    uint32_t sq_head;
    uint32_t sq_tail;
    uint32_t sq_count;

    /* Completion queue */
    amni_nvme_cqe_t cq[AMNI_NVME_CQ_DEPTH];
    uint32_t cq_head;
    uint32_t cq_tail;
    uint32_t cq_count;

    uint16_t next_cid;
    uint64_t total_reads;
    uint64_t total_writes;
} amni_nvme_ctrl_t;

void amni_nvme_init(amni_nvme_ctrl_t* ctrl);
int amni_nvme_add_namespace(amni_nvme_ctrl_t* ctrl, uint32_t nsid,
                            uint64_t size_sectors, uint32_t sector_size);
uint16_t amni_nvme_submit(amni_nvme_ctrl_t* ctrl, uint8_t opcode, uint32_t nsid,
                          uint64_t slba, uint32_t nlb, uint32_t prp1);
int amni_nvme_process(amni_nvme_ctrl_t* ctrl);
int amni_nvme_poll_completion(amni_nvme_ctrl_t* ctrl, amni_nvme_cqe_t* out);
uint32_t amni_nvme_pending_count(const amni_nvme_ctrl_t* ctrl);

#endif
