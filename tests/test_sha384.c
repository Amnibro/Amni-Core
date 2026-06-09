#include <stdio.h>
#include <string.h>
#include "amni_core/sha512.h"
static int fails=0;
static void ck(int c,const char*m){if(!c){printf("  FAIL: %s\n",m);fails++;}}
static int eqhex(const unsigned char*d,const char*h){for(int i=0;h[i*2];i++){int hi=h[i*2]<='9'?h[i*2]-'0':(h[i*2]|32)-'a'+10;int lo=h[i*2+1]<='9'?h[i*2+1]-'0':(h[i*2+1]|32)-'a'+10;if(d[i]!=((hi<<4)|lo))return 0;}return 1;}
int main(void){
unsigned char o[48];
amni_sha384((const unsigned char*)"abc",3,o);
ck(eqhex(o,"cb00753f45a35e8bb5a03d699ac65007272c32ab0eded1631a8b605a43ff5bed8086072ba1e7cc2358baeca134c825a7"),"SHA-384(abc) KAT");
amni_sha384((const unsigned char*)"",0,o);
ck(eqhex(o,"38b060a751ac96384cd9327eb1b1e36a21fdb71114be07434c0cc7bf63f6e1da274edebfe76f65fbd51ad2f14898b95b"),"SHA-384(empty) KAT");
if(fails==0)printf("test_sha384: ALL PASS\n");else printf("test_sha384: %d FAILED\n",fails);
return fails?1:0;}
