import { fetch } from "./fetch.js";
print("jstel: authenticated HTTPS POST to postman-echo.com/post (Bearer header + JSON body) over TRUSTED TLS...");
var r = fetch("https://postman-echo.com/post", {
    method: "POST",
    headers: { "Authorization": "Bearer amni-secret-17", "X-Amni-Client": "Amni-Core" },
    body: { event: "boot", prime: 17, ok: true }
});
if (!r) { print("jstel: FAILED (see [tls]/[dns] trace for chain-trust + handshake)"); } else {
    print("jstel: status " + r.status + ", " + r.body.length + " bytes, server=" + (r.headers.server || "?"));
    var sawAuth = r.body.indexOf("amni-secret-17") >= 0;
    var sawBody = r.body.indexOf('"prime"') >= 0;
    print("jstel: server echoed Authorization=" + (sawAuth ? "YES" : "no") + " body=" + (sawBody ? "YES" : "no"));
    print("jstel: " + ((r.status === 200 && sawAuth && sawBody) ? "REAL authenticated JSON POST round-trip over TRUSTED TLS -- the exact API-client shape, ALL OK (17 is prime)" : "partial -- see above"));
}
