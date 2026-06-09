# Guardian Council — v3.05.0 Request correctness (Content-Type dedup) + SSE streaming consume

**Task:** (A) Stop `https_run_to` from emitting a second `Content-Type` when the caller already supplied one (so POST bodies parse cleanly server-side); (B) consume the SSE (`text/event-stream`) wire format real Claude conversations use, verified against a local SSE server; (C) a `claudeStream()` helper.

## Architect
The clean fix is at the kernel emitter: `https_run_to` scans `xhdr` (case-insensitive `content-type:`) and only adds its own when absent — `Content-Length` is always auto-added (it's computed, never in xhdr). One source of truth, back-compatible with the raw `amnis://#body` path (empty xhdr → kernel adds it). **Approve.**

## Sentinel
Verify the fix where headers are observable: postman-echo's `data` must go from `{}` to the real object (`data.n === 17`). That's a positive, server-side confirmation the body+headers are now well-formed — not just "we changed code". **Approve.**

## Scholar
SSE format: events separated by blank lines, `data:` lines carry the payload. `parseSSE` splits on `\n\n`, concatenates `data:` lines per block, JSON.parses each. The local `/stream` mimics Claude's real event types (message_start, content_block_delta×5, message_stop) so the parser is exercised on the true shape. **Approve.**

## Engineer
`hdr_has` is a tiny pure helper (case-insensitive substring) — host logic is trivial and the suite still builds. Buffered-then-parse fits the read-whole-file fd model; the server sends all events then closes (HTTP/1.0 Connection: close, no Content-Length) so our recv loop reads to close. ThreadingHTTPServer already in place. **Approve.**

## Pathfinder
Streaming is the format real Claude conversations ride (`stream:true`). Proving Amni-Core consumes it — plus correct request framing — makes the client production-shaped, ready the instant a key/OAuth lands. True incremental (byte-as-arrives) streaming is the next rung, scoped honestly. **Approve.**

## Verdict
**5/5 APPROVE.** Proceed: Content-Type dedup in https_run_to (hdr_has), parseSSE + claudeStream in fetch.js, local /stream server, jsstream.js verifying [A] postman-echo data populated + [B] >=5 SSE events parsed.
