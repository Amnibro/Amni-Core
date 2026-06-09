# Guardian Council — v3.03.0 Reach the REAL Claude endpoint + AWS broadening + claudeReq client

**Task:** Verify Amni-Core reaches the REAL `api.anthropic.com/v1/messages` over a chain-verified + opt-in fail-closed (`amnisv://`) connection; embed Amazon Root CA 1 + Starfield Services Root G2 (AWS broadening); add a `claudeReq()` JS client; keep fail-closed proven by moving the negative test to a permanently-untrusted host.

## Architect
api.anthropic.com chains `leaf -> Google WE1 -> GTS Root R4` (top sent cert signed by GlobalSign Root CA, which we ALREADY embed) — so it verifies TRUSTED with the existing store; NO new root is required for Claude. Report that honestly. The AWS roots are a separate, genuine broadening. **Approve.**

## Sentinel
Moving the fail-closed negative test from s3 (now-embedded) to `untrusted-root.badssl.com` (a self-signed root that will NEVER be in any store) keeps the proof permanent and unambiguous: same-host control (default vs requireTrust) must show cert received in both, only the flag flipping accept->REJECT. Don't claim fail-closed verified if no `[tls] cert` line prints (connection failure = inconclusive). **Approve.**

## Scholar
Top-sent-cert-signed-by-embedded-root is the trust rule (`certverify.c:31`). s3 sends `[leaf, Amazon RSA 2048 M04, Amazon Root CA 1]`; Amazon Root CA 1's issuer is Starfield Services Root G2 — so embed Starfield G2 to verify the cross-signed Amazon Root CA 1. Also embed Amazon Root CA 1 for chains that top at an Amazon intermediate. **Approve.**

## Engineer
Pure data + JS changes (2 roots in trust_roots.h, claudeReq in fetch.js, jsclaude.js, jstrust.js, qclaude_js.ps1, build_all.sh list) — zero kernel logic change, so suite stays 5399/0, boot_smoke green. jsclaude.js uses retries:1 so a 401 is fast. **Approve.**

## Pathfinder
This is THE north-star transport rung: Amni-Core's 100%-from-scratch crypto stack securely reaches the actual Claude API and parses its JSON. A 401 (no key) is the honest outcome — the WIN is the trusted + fail-closed transport to the real endpoint, ready for a real subscription/key path. **Approve.**

## Verdict
**5/5 APPROVE.** Proceed: embed Amazon CA1 + Starfield G2 (11 roots); jsclaude.js to api.anthropic.com TRUSTED + 401; claudeReq client; jstrust.js negative -> badssl, plus s3 broadening proof (REJECTED in v3.02 -> TRUSTED now).
