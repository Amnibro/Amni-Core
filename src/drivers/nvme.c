#include <string.h>
#include "amni_core/nvme.h"

void amni_nvme_init(amni_nvme_ctrl_t* ctrl) {
    memset(ctrl, 0, sizeof(*ctrl));
    ctrl->next_cid = 1;
}

int amni_nvme_add_namespace(amni_nvme_ctrl_t* ctrl, uint32_t nsid,
                            uint64_t size_sectors, uint32_t sector_size) {
    if (!ctrl || ctrl->ns_count >= AMNI_NVME_MAX_NAMESPACES) return 0;
    amni_nvme_namespace_t* ns = &ctrl->namespaces[ctrl->ns_count++];
    ns->nsid = nsid;
    ns->size_sectors = size_sectors;
    ns->sector_size = sector_size ? sector_size : AMNI_NVME_SECTOR_SIZE;
    ns->active = 1;
    return 1;
}

static amni_nvme_namespace_t* nvme_get_ns(amni_nvme_ctrl_t* ctrl, uint32_t nsid) {
    for (uint32_t i = 0; i < ctrl->ns_count; i++) {
        if (ctrl->namespaces[i].nsid == nsid && ctrl->namespaces[i].active)
            return &ctrl->namespaces[i];
    }
    return 0;
}

uint16_t amni_nvme_submit(amni_nvme_ctrl_t* ctrl, uint8_t opcode, uint32_t nsid,
                          uint64_t slba, uint32_t nlb, uint32_t prp1) {
    if (!ctrl || ctrl->sq_count >= AMNI_NVME_SQ_DEPTH) return 0;

    amni_nvme_sqe_t* sqe = &ctrl->sq[ctrl->sq_tail];
    memset(sqe, 0, sizeof(*sqe));
    sqe->opcode = opcode;
    sqe->cid = ctrl->next_cid++;
    sqe->nsid = nsid;
    sqe->slba = slba;
    sqe->nlb = nlb;
    sqe->prp1 = prp1;
    sqe->status = 0; /* pending */

    ctrl->sq_tail = (ctrl->sq_tail + 1) % AMNI_NVME_SQ_DEPTH;
    ctrl->sq_count++;
    return sqe->cid;
}

int amni_nvme_process(amni_nvme_ctrl_t* ctrl) {
    if (!ctrl || ctrl->sq_count == 0) return 0;

    /* Process one command from the submission queue */
    amni_nvme_sqe_t* sqe = &ctrl->sq[ctrl->sq_head];
    uint16_t status = 0; /* success */

    /* Validate namespace */
    if (sqe->opcode == AMNI_NVME_OP_READ || sqe->opcode == AMNI_NVME_OP_WRITE) {
        amni_nvme_namespace_t* ns = nvme_get_ns(ctrl, sqe->nsid);
        if (!ns) {
            status = 0x000B; /* Invalid namespace */
        } else if (sqe->slba + sqe->nlb + 1 > ns->size_sectors) {
            status = 0x0002; /* LBA out of range */
        } else {
            if (sqe->opcode == AMNI_NVME_OP_READ) ctrl->total_reads++;
            else ctrl->total_writes++;
        }
    }

    sqe->status = 1; /* completed */

    /* Post completion */
    if (ctrl->cq_count < AMNI_NVME_CQ_DEPTH) {
        amni_nvme_cqe_t* cqe = &ctrl->cq[ctrl->cq_tail];
        cqe->cid = sqe->cid;
        cqe->status = status;
        cqe->result = 0;
        ctrl->cq_tail = (ctrl->cq_tail + 1) % AMNI_NVME_CQ_DEPTH;
        ctrl->cq_count++;
    }

    ctrl->sq_head = (ctrl->sq_head + 1) % AMNI_NVME_SQ_DEPTH;
    ctrl->sq_count--;
    return 1;
}

int amni_nvme_poll_completion(amni_nvme_ctrl_t* ctrl, amni_nvme_cqe_t* out) {
    if (!ctrl || !out || ctrl->cq_count == 0) return 0;
    *out = ctrl->cq[ctrl->cq_head];
    ctrl->cq_head = (ctrl->cq_head + 1) % AMNI_NVME_CQ_DEPTH;
    ctrl->cq_count--;
    return 1;
}

uint32_t amni_nvme_pending_count(const amni_nvme_ctrl_t* ctrl) {
    return ctrl ? ctrl->sq_count : 0;
}
