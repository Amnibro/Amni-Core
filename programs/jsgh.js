import { fetch } from "./fetch.js";
print("jsgh: GET https://api.github.com/zen over real TLS (AES-GCM) by name, JS path...");
var r = fetch("https://api.github.com/zen");
if (!r) { print("jsgh: FAILED (see [https]/[tls] serial trace)"); } else {
    print("jsgh: status " + r.status + ", " + r.body.length + " bytes, server=" + (r.headers.server || "?"));
    print("jsgh: zen = " + r.body.substring(0, 120));
    print("jsgh: " + (r.status === 200 ? "JavaScript on Amni-Core called a REAL NON-Cloudflare API (GitHub) -- ALL OK" : "got status " + r.status));
}
