import { claudeReq } from "./fetch.js";
print("=== jsclaude: reach the REAL Claude API over fail-closed trusted TLS ===");
print("POST https://api.anthropic.com/v1/messages (requireTrust=true, no real key -> expect 401; the WIN is the TRUSTED + FAIL-CLOSED transport to the actual endpoint)");
var r = claudeReq("claude-opus-4-8", [{ role: "user", content: "Rao! hi from Amni-Core" }], "sk-amni-placeholder-no-key", 32);
if (!r) { print("  -> NO RESPONSE (open failed -- requireTrust REJECTED the chain OR a connection error -- see [tls]/[dns] trace above)"); }
else {
    print("  -> status " + r.status + " (" + r.body.length + " bytes)");
    print("  -> raw: " + r.body.substring(0, 200).replace(/\s+/g, " "));
    try { var j = r.json(); var t = j.error ? (j.error.type + ": " + j.error.message) : JSON.stringify(j).substring(0, 180); print("  -> parsed JSON from the REAL Claude API: " + t); } catch (e) { print("  -> JSON parse note: " + e); }
}
print("jsclaude: " + (r ? "Amni-Core's from-scratch stack reached api.anthropic.com over a CHAIN-VERIFIED + FAIL-CLOSED TRUSTED connection and got a structured reply from the REAL Claude API!" : "no response -- documented honestly"));
