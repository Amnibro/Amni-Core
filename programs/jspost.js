import * as std from "std";
var body = '{"q":17,"msg":"Rao from Amni-Core"}';
var url = "amnis://10.0.2.2:8443/echo#" + body;
print("jspost: POSTing " + body + " to amnis://10.0.2.2:8443/echo over TLS...");
var f = std.open(url, "r");
if (!f) { print("jspost: open failed (TLS/POST did not complete -- see [https] serial trace)"); } else {
    var resp = f.readAsString();
    f.close();
    print("jspost: got " + resp.length + " bytes back over REAL TLS:");
    print(resp.substring(0, 240));
    var echoed = resp.indexOf('"q":17') >= 0;
    print("jspost: JavaScript on Amni-Core made a REAL HTTPS POST -- " + (echoed ? "BODY ROUND-TRIPPED, ALL OK (17 is prime)" : "got a response (check echo above)"));
}
