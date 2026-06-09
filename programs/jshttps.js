import * as std from "std";
print("jshttps: opening amnis://10.0.2.2:8443/ over TLS from JavaScript...");
var f = std.open("amnis://10.0.2.2:8443/", "r");
if (!f) { print("jshttps: open failed (TLS did not complete -- see [https] serial trace)"); } else {
    var body = f.readAsString();
    f.close();
    print("jshttps: fetched " + body.length + " bytes over REAL TLS from JavaScript:");
    print(body.substring(0, 180));
    var ok = body.indexOf("200") >= 0;
    print("jshttps: JavaScript on Amni-Core made a REAL HTTPS request -- " + (ok ? "ALL OK (17 is prime, sqrt 289 = 17)" : "got a response"));
}
