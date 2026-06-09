import { apiPost } from "./fetch.js";
print("=== jsheartbeat: continuous telemetry over fail-closed trusted TLS ===");
var node = "amni-core-17";
var n = 0;
for (var seq = 1; seq <= 3; seq++) {
    var ts = 0; try { ts = Date.now(); } catch (e) {}
    var r = apiPost("https://postman-echo.com/post", "amni-telemetry-token-17", { event: "heartbeat", seq: seq, node: node, ts: ts, v: "3.04.0" });
    if (r) { n++; var got = ""; try { got = JSON.stringify(r.json().data); } catch (e) {} print("  beat " + seq + " -> status " + r.status + " echoed=" + got); }
    else print("  beat " + seq + " -> REJECTED/failed");
}
print("jsheartbeat: " + n + "/3 telemetry beats delivered over fail-closed TRUSTED TLS (continuous WITH-TELEMETRY shape)" + (n === 3 ? " -- ALL OK" : ""));
