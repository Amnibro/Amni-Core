import { fetch } from "./fetch.js";
print("jsfetchapi: GET http://example.com/ by NAME via fetch()...");
var r = fetch("http://example.com/");
var ok1 = r && r.body.indexOf("Example Domain") >= 0;
if (r) {
    print("jsfetchapi: status " + r.status + ", " + r.body.length + " body bytes, server=" + (r.headers.server || "?"));
    print("jsfetchapi: example.com by name -- " + (ok1 ? "GOT 'Example Domain'" : "no marker"));
} else { print("jsfetchapi: GET failed (see [dns]/[fetch] trace)"); }
print("jsfetchapi: POST {q:17,who:'Rikku'} to https://10.0.2.2:8443/echo via fetch()...");
var r2 = fetch("https://10.0.2.2:8443/echo", { method: "POST", body: { q: 17, who: "Rikku" } });
var ok2 = r2 && r2.body.indexOf('"q":17') >= 0;
if (r2) {
    print("jsfetchapi: status " + r2.status + " body " + r2.body.substring(0, 120));
    print("jsfetchapi: POST echo -- " + (ok2 ? "BODY ROUND-TRIPPED via fetch()" : "no echo"));
} else { print("jsfetchapi: POST failed (TLS echo server up? see [https] trace)"); }
print("jsfetchapi: a real fetch() API over the Amni-Core net stack -- " + (ok1 && ok2 ? "ALL OK (17 is prime)" : "partial -- see above"));
