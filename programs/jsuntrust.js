import { fetch } from "./fetch.js";
var H = "10.0.2.2:8443";
print("=== jsuntrust: deterministic fail-closed negative + large-response (256KB cap) ===");
print("[1] amnisv:// (requireTrust) to a LOCAL server with a SELF-SIGNED untrusted cert -> expect REJECTED (cert received, chain UNVERIFIED)");
var a = fetch("https://" + H + "/", { requireTrust: true, retries: 1 });
print("  -> " + (a ? "SUCCESS status " + a.status + " (UNEXPECTED -- should have been rejected)" : "REJECTED (open failed) -- DETERMINISTIC FAIL-CLOSED WORKS!"));
print("[2] amnis:// (no requireTrust, SAME untrusted host) -> expect SUCCESS (accept-with-warning, cert received)");
var b = fetch("https://" + H + "/", { retries: 2 });
print("  -> " + (b ? "SUCCESS status " + b.status + " body=" + b.body.length + " (cert received + accepted UNVERIFIED -- proves [1] reject was trust-policy, not connectivity)" : "FAILED"));
print("[3] amnis:// /big -> large response (100000 bytes > old 64KB cap) -> expect body.length==100000 (256KB EFI_WCAP)");
var c = fetch("https://" + H + "/big", { retries: 2 });
if (c) { var ok = c.body.length === 100000; var sz = -1; try { sz = c.json().size; } catch (e) {} print("  -> status " + c.status + " body.length=" + c.body.length + " expected=100000 complete=" + ok + " json.size=" + sz); }
else print("  -> FAILED");
print("jsuntrust: verdict negative-rejected=" + (!a) + " default-accept=" + (!!b) + " large-complete=" + (!!c && c.body.length === 100000));
