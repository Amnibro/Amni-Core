print("Rao! Real JavaScript running on Amni-Core via QuickJS");
var s=0; for(var i=1;i<=17;i++) s+=i;
print("sum 1..17 = "+s);
print("17 is prime: "+(function(n){for(var d=2;d*d<=n;d++)if(n%d==0)return false;return n>1;})(17));
print("JS Math.sqrt(289) = "+Math.sqrt(289));
