export function clamp(x, lo, hi) { return x < lo ? lo : x > hi ? hi : x; }
export function range(n) { var a = []; for (var i = 1; i <= n; i++) a.push(i); return a; }
export function sum(arr) { return arr.reduce(function (s, x) { return s + x; }, 0); }
