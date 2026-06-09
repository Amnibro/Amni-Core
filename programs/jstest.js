var a = [5, 3, 8, 1, 17, 9];
var sorted = a.slice().sort(function (x, y) { return x - y; });
print("sorted: " + JSON.stringify(sorted));
print("reduce sum: " + a.reduce(function (s, x) { return s + x; }, 0));
print("evens: " + JSON.stringify(a.filter(function (x) { return x % 2 === 0; })));
print("doubled: " + JSON.stringify(a.map(function (x) { return x * 2; })));
var obj = { name: "amni", n: 17, list: [1, 2, 3], nested: { ok: true } };
var back = JSON.parse(JSON.stringify(obj));
print("json roundtrip ok: " + (back.name === "amni" && back.n === 17 && back.nested.ok === true));
var m = "septidecimal 17 prime".match(/\d+/);
print("regex match: " + (m ? m[0] : "none"));
function fib(n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
print("fib(17) = " + fib(17));
var caught = "no";
try { throw new Error("boom"); } catch (e) { caught = e.message; }
print("caught: " + caught);
var map = new Map(); map.set("a", 1); map.set("b", 2);
print("map size: " + map.size + " a=" + map.get("a"));
var name = "Amni-Core";
print(`template: ${name} 17*9=${17 * 9}`);
var t = 0; for (var i = 1; i <= 17; i++) t += i;
print("jstest: ALL JS FEATURES OK (sum 1..17 = " + t + ")");
