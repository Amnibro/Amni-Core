# Guardian Council: r261 pipe generation (UAF / reply-pipe drain)

## Problem
After gen6 hellowin open_mapping()=0, process 0048 is killed and thread 0034 receive_fd (`STR fd=27 pi=13`) drains the 0x40 reply as 8-byte chunks (`*fd* 4 <- -1`). Hypothesis: recycled pipe indices / stale fds let the wrong reader consume the reply channel.

## Proposals
1. **Architect** — Add per-pipe generation counter; stamp on fd at alloc; validate on every read/write. Reject stale with EBADF + serial marker. Majority lean: structural correctness.
2. **Sentinel** — Only harden receive_fd path with ownership checks (process-id tag on pipe). Narrower blast radius but incomplete.
3. **Scholar** — Match Linux inode generation / pipefd lifetime; also carry gen through SCM_RIGHTS so passed fds stay valid.
4. **Engineer** — Implement Architect+Scholar: gen on g_pipes, pipe_gen/pipe_gen2 on efi_file_t, SCM via unused scm_data/scm_size for non-memfd kinds.
5. **Pathfinder** — Ship gen tags first; if reply still stolen, next investigate msg_fd vs reply_fd aliasing and fdtab_fork residual dual-ends.

## Vote
Majority (Architect, Scholar, Engineer, Pathfinder): **pipe gen tags + SCM carry + live checks**. Sentinel minority deferred as follow-up if needed.

## Decision
Implement r261 pipe-generation tags as above; VBOX test is the gate.
