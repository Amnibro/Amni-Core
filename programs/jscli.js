import * as std from "std";
var args = scriptArgs;
print("jscli: scriptArgs = " + JSON.stringify(args));
var cmd = args[1];
if (cmd === "add") {
    var s = 0; for (var i = 2; i < args.length; i++) s += parseInt(args[i], 10);
    print("jscli: add(" + args.slice(2).join(",") + ") => " + s);
} else if (cmd === "mul") {
    var p = 1; for (var i = 2; i < args.length; i++) p *= parseInt(args[i], 10);
    print("jscli: mul(" + args.slice(2).join(",") + ") => " + p);
} else if (cmd === "wc") {
    var f = std.open(args[2], "r");
    if (f) { var t = f.readAsString(); f.close(); var w = t.split(/\s+/).filter(function (x) { return x.length > 0; }).length; print("jscli: wc " + args[2] + " => " + w + " words, " + t.length + " bytes"); }
    else print("jscli: wc could not open " + args[2]);
} else {
    print("jscli: usage: jscli.js <add|mul|wc> <args...>");
}
print("jscli: a JS CLI acting on real command-line args works on Amni-Core");
