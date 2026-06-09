import { fetch, apiPost, parseSSE } from "./fetch.js";
print("=== jsstream: request-correctness (Content-Type) + SSE streaming consume ===");
print("[A] apiPost postman-echo -> data must be populated (proves duplicate Content-Type FIXED)");
var p = apiPost("https://postman-echo.com/post", "amni-tok-17", { event: "probe", n: 17, ok: true });
var aOk = false, data = null;
if (p) { try { data = p.json().data; aOk = !!data && data.n === 17; } catch (e) {} print("  -> status " + p.status + " data=" + JSON.stringify(data) + " body-parsed=" + aOk); }
else print("  -> FAILED (no response)");
print("[B] SSE: fetch local /stream (text/event-stream) and parse the events");
var s = fetch("https://10.0.2.2:8443/stream", { retries: 2 });
var bN = 0, last = null, types = "";
if (s) { var ev = parseSSE(s.body); bN = ev.length; last = bN ? ev[bN - 1] : null; types = ev.map(function (e) { return e.type; }).join(","); print("  -> status " + s.status + " events=" + bN + " types=" + types + " last=" + JSON.stringify(last)); }
else print("  -> SSE FAILED");
print("jsstream: verdict content-type-fixed=" + aOk + " sse-events=" + bN + " sse-ok=" + (bN >= 5));
