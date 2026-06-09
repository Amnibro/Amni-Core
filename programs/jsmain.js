import { add17, PRIME, isPrime } from "./mathmod.js";
print("jsmain: imported a module from the OS filesystem");
print("jsmain: add17(136) = " + add17(136));
print("jsmain: PRIME = " + PRIME + ", isPrime(PRIME) = " + isPrime(PRIME));
var s = 0; for (var i = 1; i <= 17; i++) s += i;
print("jsmain: multi-file JS module import WORKS on Amni-Core (sum 1..17 = " + s + ")");
