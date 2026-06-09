import { fetch } from "./fetch.js";
print("jsisrg: GET https://valid-isrgrootx1.letsencrypt.org/ -- chains to embedded ISRG Root X1...");
var r = fetch("https://valid-isrgrootx1.letsencrypt.org/");
if (!r) { print("jsisrg: FAILED (see [tls]/[dns] trace)"); } else {
    print("jsisrg: status " + r.status + ", " + r.body.length + " bytes, server=" + (r.headers.server || "?"));
    print("jsisrg: a REAL public host fetched -- see the [tls] line above for chain-trust verdict");
}
