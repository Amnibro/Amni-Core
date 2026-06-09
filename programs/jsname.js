import * as std from "std";
print("jsname: fetching amni://example.com/ BY NAME (DNS over the OS net stack)...");
var f = std.open("amni://example.com/", "r");
if (!f) { print("jsname: open failed -- DNS or TCP (see [dns] serial trace for resolution)"); } else {
    var body = f.readAsString();
    f.close();
    print("jsname: fetched " + body.length + " bytes from example.com by NAME:");
    print(body.substring(0, 200).replace(/\r/g, ""));
    var ok = body.indexOf("Example Domain") >= 0;
    print("jsname: DNS-by-name on Amni-Core -- " + (ok ? "GOT 'Example Domain' over real internet (17 is prime)" : "fetched but no marker"));
}
