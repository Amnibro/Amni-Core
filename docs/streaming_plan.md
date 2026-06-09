# True Incremental SSE Streaming — scoped plan

## Where we are (v3.05.0)
Amni-Core CONSUMES the SSE (`text/event-stream`) wire format real Claude conversations use: `parseSSE()` parses `data:` events (verified live, 7 events incl `message_start`/`content_block_delta`/`message_stop`). But it's **buffered-then-parse**: the `amnis://`/`amnisv://` scheme is served by the kernel as a *read-whole-file* fd — the full response is buffered (up to EFI_WCAP=256KB), the connection closes, then JS reads + parses the complete body.

## What "true incremental" needs
Surface each SSE event to JS **as bytes arrive**, before the connection closes — so a long Claude generation renders token-by-token instead of all-at-once.

## Why it's a separate rung
The fd model returns a finished buffer. Incremental streaming needs a *streaming fd*:
1. A new scheme/fd kind (e.g. `amnistream://`) whose `read()` returns whatever decrypted app-data has arrived so far (non-blocking-ish), rather than the whole response.
2. `https_run_to` (efi_main.c) would need a callback/yield form: instead of accumulating into `out` then returning, hand each decrypted TLS app-data record to a sink the fd drains incrementally. The cooperative `linux`-guest model (interrupts masked during the guest) means the net pump already runs inline in the recv loop — so a generator-style "pump one record, return to JS, resume" requires either (a) buffering records in a ring the fd `read()` drains, or (b) a JS callback invoked per-record from kernel context (harder across the syscall boundary).
3. JS side: a `fetchStream(url, onChunk)` that loops `read()` on the streaming fd, feeding bytes to an incremental `parseSSE` state machine that emits events as `\n\n` boundaries arrive.

## Recommended approach
Option (a) — a ring-buffered streaming fd. The kernel recv loop appends decrypted app-data to a per-fd ring; JS `read(fd)` returns available bytes (0 if none yet, -1/EOF on close). `fetchStream` polls read + runs an incremental SSE splitter + `onChunk(event)`. Keeps the kernel/JS boundary simple (still just read()), no cross-boundary callbacks.

## Verify
Local `/stream` server that `flush()`es each event with a small delay; assert JS receives + emits events progressively (timestamps per event increasing across the read loop, not all at once).

## Priority
Medium. The buffered path already proves Claude conversation responses parse correctly. Incremental is a UX/latency refinement — most valuable once a real key produces long streamed generations.
