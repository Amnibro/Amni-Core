#include "amni_core/amniscript.h"
#include <stdio.h>
#include <string.h>
static int fails=0;
static void check(const char*name,const char*src,const char*want){
char out[4096];
amni_script_run(src,(int)strlen(src),out,sizeof(out));
if(strcmp(out,want)==0){printf("  PASS  %s\n",name);}
else{printf("  FAIL  %s\n   want=[%s]\n   got =[%s]\n",name,want,out);fails++;}
}
int main(void){
check("arith","print 2 + 3 * 4","14\n");
check("paren","print (2 + 3) * 4","20\n");
check("vars","let x = 10\nlet y = 5\nprint x - y","5\n");
check("assign","let a = 1\na = a + 41\nprint a","42\n");
check("string","print \"hello world\"","hello world\n");
check("concat","let n = 7\nprint \"n = \", n","n = 7\n");
check("if","let x = 5\nif (x > 3) { print \"big\" } else { print \"small\" }","big\n");
check("ifelse","let x = 2\nif (x > 3) { print \"big\" } else { print \"small\" }","small\n");
check("while","let i = 1\nlet s = 0\nwhile (i <= 5) { s = s + i  i = i + 1 }\nprint s","15\n");
check("factorial","let n = 6\nlet f = 1\nlet i = 1\nwhile (i <= n) { f = f * i  i = i + 1 }\nprint f","720\n");
check("for","let s = 0\nfor (i = 1; i <= 4; i = i + 1) { s = s + i }\nprint s","10\n");
check("fizzbuzz","for (i = 1; i <= 5; i = i + 1) { if (i % 15 == 0) { print \"FizzBuzz\" } else { if (i % 3 == 0) { print \"Fizz\" } else { if (i % 5 == 0) { print \"Buzz\" } else { print i } } } }","1\n2\nFizz\n4\nBuzz\n");
check("nested","let t = 0\nfor (a = 1; a <= 3; a = a + 1) { for (b = 1; b <= 3; b = b + 1) { t = t + a * b } }\nprint t","36\n");
check("mod","print 17 % 5","2\n");
check("comment","let x = 9 // this is a comment\nprint x","9\n");
if(fails==0)printf("ALL AMNISCRIPT TESTS PASSED\n");
else printf("%d FAILED\n",fails);
return fails?1:0;
}
