export function add17(x) { return x + 17; }
export const PRIME = 17;
export function isPrime(n) { for (var d = 2; d * d <= n; d++) if (n % d === 0) return false; return n > 1; }
