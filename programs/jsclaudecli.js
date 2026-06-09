import { claudeReq } from "./fetch.js";
import * as std from "std";
var KEYPATH = "claude.key";
function readKey() { var f = std.open(KEYPATH, "r"); if (!f) return ""; var k = f.readAsString(); f.close(); return k.replace(/^\s+|\s+$/g, ""); }
function writeKey(v) { var f = std.open(KEYPATH, "w"); if (!f) return false; f.puts(v); f.close(); return true; }
var args = scriptArgs ? scriptArgs.slice(1) : [];
if (args[0] === "setkey") {
    var v = args.slice(1).join(" ");
    print("claude: " + (writeKey(v) ? "key written to " + KEYPATH + " (" + v.length + " chars)" : "FAILED to write " + KEYPATH));
} else {
    var prompt = args.length ? args.join(" ") : "Say hi from Amni-Core in one short sentence.";
    var key = readKey();
    print("=== claude: in-OS Claude client (Amni-Core) ===");
    print("prompt: " + prompt);
    print("key: " + (key ? "loaded from " + KEYPATH + " (" + key.length + " chars)" : "NONE (no " + KEYPATH + " file)"));
    var r = claudeReq("claude-opus-4-8", [{ role: "user", content: prompt }], key, 256);
    if (!r) print("claude: NO RESPONSE -- transport failed or chain REJECTED (see [tls]/[dns] trace above)");
    else if (r.status === 200) {
        var text = "";
        try { var j = r.json(); if (j.content && j.content.length) for (var i = 0; i < j.content.length; i++) if (j.content[i].type === "text") text += j.content[i].text; } catch (e) {}
        print("claude (200): " + (text || r.body.substring(0, 300)));
        print("claude: CLAUDE ANSWERED INSIDE AMNI-CORE over its own from-scratch trusted TLS stack!");
    } else {
        var msg = "";
        try { var e2 = r.json().error; msg = e2 ? (e2.type + ": " + e2.message) : r.body.substring(0, 200); } catch (e) { msg = r.body.substring(0, 200); }
        print("claude (" + r.status + "): " + msg);
        print("claude: transport OK -- reached api.anthropic.com over TRUSTED fail-closed TLS. " + (key ? "Key was read from " + KEYPATH + " + sent but rejected (use a real key)." : "Drop a real key: 'qjs -m jsclaudecli.js setkey sk-ant-...' (or wire subscription OAuth) to make Claude answer here."));
    }
}
