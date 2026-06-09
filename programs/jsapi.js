import { fetch } from "./fetch.js";
function tryGet(url, marker) {
    print("jsapi: GET " + url + " over real TLS by name...");
    var r = fetch(url);
    if (!r) { print("  -> FAILED (TLS handshake or DNS did not complete -- see [https]/[dns]/[tls] trace)"); return null; }
    print("  -> status " + r.status + ", " + r.body.length + " bytes, server=" + (r.headers.server || "?"));
    print("  -> " + r.body.substring(0, 150).replace(/\s+/g, " "));
    if (marker) print("  -> marker '" + marker + "': " + (r.body.indexOf(marker) >= 0 ? "FOUND" : "absent"));
    return r;
}
print("=== jsapi: real public HTTPS calls from JavaScript on Amni-Core ===");
var a = tryGet("https://example.com/", "Example Domain");
var b = tryGet("https://jsonplaceholder.typicode.com/todos/1", '"id"');
var c = tryGet("https://api.github.com/zen", null);
print("jsapi: results -- example.com=" + (!!a) + " jsonplaceholder=" + (!!b) + " github=" + (!!c));
if (b) {
    try { var j = b.json(); print("jsapi: parsed JSON from a real API -> id=" + j.id + " completed=" + j.completed + " title=" + JSON.stringify(j.title)); } catch (e) { print("jsapi: JSON parse note: " + e); }
}
print("jsapi: " + ((a || b || c) ? "JavaScript on Amni-Core reached a REAL public HTTPS API BY NAME over its own TLS stack!" : "no public host negotiated -- TLS gap (documented as next rung)"));
