# Guardian Council — v3.07.0 A real in-OS Claude client (key-drop away from a live answer)

**Task:** `programs/jsclaudecli.js` — a real Claude chat client on Amni-Core: reads a prompt from argv, reads an API key from a file, calls `claudeReq` over fail-closed `amnisv://`, and renders the assistant text (200) or a clean key-config message (401/no-key). Verify both the no-key and key-read+send paths live.

## Architect
Builds entirely on the proven transport (claudeReq) + the proven file read/write (std.open w/r → \EFI\amni\programs\). A `setkey` subcommand writes the key file so one VM boot proves: no-key path → write key → read+send path. Zero kernel change. **Approve.**

## Sentinel
HONEST framing is mandatory: a real 200 needs a real key/OAuth. The dummy key MUST yield a 401 `invalid x-api-key` — we never fake a 200. The 401 + a real `request_id` over a TRUSTED chain is the proof the pipeline (file→key→header→trusted transport→parsed response) is sound and key-ready. **Approve.**

## Scholar
Claude 200 shape is `{content:[{type:"text",text:"..."}]}` — extract defensively (loop content blocks, collect text). 401 shape is `{error:{type,message}}`. Both parsed. anthropic-version 2023-06-01, x-api-key header (set-key path), all via the existing claudeReq. **Approve.**

## Engineer
No quotes needed: the `linux` shell splits args on spaces and jsclaudecli rejoins (`args.join(" ")`), so multi-word prompts work unquoted. setkey writes via std.open("w") → flush to the fat:rw image; the next command reads it back (proven by jsfile/muslwrite round-trip). One boot, three commands. **Approve.**

## Pathfinder
This is the bridge between "transport proven" and "Claude answering": a real program where dropping a key (or wiring OAuth) makes Claude respond inside the OS. It makes the unlock trivial for the maintainer — the ask-the maintainer moment becomes "drop a key file". **Approve.**

## Verdict
**5/5 APPROVE.** Proceed: jsclaudecli.js (prompt + key-file + claudeReq + render) + setkey mode; qclaudecli_js.ps1 verifies no-key 401 + key-write + key-read+send 401, all over TRUSTED api.anthropic.com. Real 200 awaits a real key (surface to the maintainer).
