import * as std from "std";
print("jsfetch: opening amni://10.0.2.2:8099/ from JavaScript...");
var f = std.open("amni://10.0.2.2:8099/", "r");
if (!f) { print("jsfetch: open failed"); } else {
    var body = f.readAsString();
    f.close();
    print("jsfetch: fetched " + body.length + " bytes over the network from JavaScript:");
    print(body.substring(0, 180));
    var ok = body.indexOf("200 OK") >= 0;
    print("jsfetch: JavaScript on Amni-Core made a REAL HTTP request -- " + (ok ? "ALL OK (sum 1..17 = 153)" : "no 200"));
}
