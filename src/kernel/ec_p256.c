#include <string.h>
#include "amni_core/ec_p256.h"
typedef struct{uint32_t v[8];}fe;
typedef struct{fe X,Y,Z;}jac;
static const fe P256P={{0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF,0x00000000,0x00000000,0x00000000,0x00000001,0xFFFFFFFF}};
static const fe P256N={{0xFC632551,0xF3B9CAC2,0xA7179E84,0xBCE6FAAD,0xFFFFFFFF,0xFFFFFFFF,0x00000000,0xFFFFFFFF}};
static const fe P256GX={{0xD898C296,0xF4A13945,0x2DEB33A0,0x77037D81,0x63A440F2,0xF8BCE6E5,0xE12C4247,0x6B17D1F2}};
static const fe P256GY={{0x37BF51F5,0xCBB64068,0x6B315ECE,0x2BCE3357,0x7C0F9E16,0x8EE7EB4A,0xFE1A7F9B,0x4FE342E2}};
static int fe_iszero(const fe*a){uint32_t x=0;for(int i=0;i<8;i++)x|=a->v[i];return x==0;}
static int fe_cmp(const fe*a,const fe*b){for(int i=7;i>=0;i--){if(a->v[i]!=b->v[i])return a->v[i]>b->v[i]?1:-1;}return 0;}
static uint32_t add8(const fe*a,const fe*b,fe*o){uint64_t c=0;for(int i=0;i<8;i++){uint64_t t=(uint64_t)a->v[i]+b->v[i]+c;o->v[i]=(uint32_t)t;c=t>>32;}return(uint32_t)c;}
static uint32_t sub8(const fe*a,const fe*b,fe*o){uint64_t br=0;for(int i=0;i<8;i++){uint64_t t=(uint64_t)a->v[i]-(uint64_t)b->v[i]-br;o->v[i]=(uint32_t)t;br=(t>>63)&1;}return(uint32_t)br;}
static void addmod(const fe*a,const fe*b,const fe*m,fe*o){fe t;uint32_t c=add8(a,b,&t);if(c||fe_cmp(&t,m)>=0)sub8(&t,m,o);else *o=t;}
static void submod(const fe*a,const fe*b,const fe*m,fe*o){fe t;uint32_t br=sub8(a,b,&t);if(br)add8(&t,m,o);else *o=t;}
static void mulmod(const fe*a,const fe*b,const fe*m,fe*o){
uint32_t p[16];for(int i=0;i<16;i++)p[i]=0;
for(int i=0;i<8;i++){uint64_t c=0;for(int j=0;j<8;j++){uint64_t t=(uint64_t)a->v[i]*(uint64_t)b->v[j]+(uint64_t)p[i+j]+c;p[i+j]=(uint32_t)t;c=t>>32;}p[i+8]=(uint32_t)c;}
uint32_t r[9];for(int i=0;i<9;i++)r[i]=0;
for(int bit=511;bit>=0;bit--){
uint32_t carry=0;for(int i=0;i<9;i++){uint32_t nv=(r[i]<<1)|carry;carry=r[i]>>31;r[i]=nv;}
r[0]|=(p[bit>>5]>>(bit&31))&1u;
int ge;if(r[8])ge=1;else{ge=1;for(int i=7;i>=0;i--){if(r[i]!=m->v[i]){ge=r[i]>m->v[i];break;}}}
if(ge){uint64_t br=0;for(int i=0;i<8;i++){uint64_t t=(uint64_t)r[i]-(uint64_t)m->v[i]-br;r[i]=(uint32_t)t;br=(t>>63)&1;}r[8]-=(uint32_t)br;}}
for(int i=0;i<8;i++)o->v[i]=r[i];}
static void sqrmod(const fe*a,const fe*m,fe*o){mulmod(a,a,m,o);}
static void modexp(const fe*a,const fe*e,const fe*m,fe*o){fe r;for(int i=0;i<8;i++)r.v[i]=0;r.v[0]=1;
for(int bit=255;bit>=0;bit--){fe t;mulmod(&r,&r,m,&t);r=t;if((e->v[bit>>5]>>(bit&31))&1){mulmod(&r,a,m,&t);r=t;}}*o=r;}
static void invmod(const fe*a,const fe*m,fe*o){fe e,two={{2,0,0,0,0,0,0,0}};sub8(m,&two,&e);modexp(a,&e,m,o);}
static void jdbl(const jac*Pt,jac*R){
if(fe_iszero(&Pt->Z)){*R=*Pt;return;}
fe d,g,b,xmd,xpd,pr,a,a2,asq,b2,b4,b8,X3,ypz,ypz2,t,Z3,fbx,am,gsq,g2,g4,g8,Y3;
sqrmod(&Pt->Z,&P256P,&d);sqrmod(&Pt->Y,&P256P,&g);mulmod(&Pt->X,&g,&P256P,&b);
submod(&Pt->X,&d,&P256P,&xmd);addmod(&Pt->X,&d,&P256P,&xpd);mulmod(&xmd,&xpd,&P256P,&pr);
addmod(&pr,&pr,&P256P,&a2);addmod(&a2,&pr,&P256P,&a);
sqrmod(&a,&P256P,&asq);addmod(&b,&b,&P256P,&b2);addmod(&b2,&b2,&P256P,&b4);addmod(&b4,&b4,&P256P,&b8);
submod(&asq,&b8,&P256P,&X3);
addmod(&Pt->Y,&Pt->Z,&P256P,&ypz);sqrmod(&ypz,&P256P,&ypz2);submod(&ypz2,&g,&P256P,&t);submod(&t,&d,&P256P,&Z3);
submod(&b4,&X3,&P256P,&fbx);mulmod(&a,&fbx,&P256P,&am);
sqrmod(&g,&P256P,&gsq);addmod(&gsq,&gsq,&P256P,&g2);addmod(&g2,&g2,&P256P,&g4);addmod(&g4,&g4,&P256P,&g8);
submod(&am,&g8,&P256P,&Y3);
R->X=X3;R->Y=Y3;R->Z=Z3;}
static void jadd(const jac*Pt,const jac*Q,jac*R){
if(fe_iszero(&Pt->Z)){*R=*Q;return;}
if(fe_iszero(&Q->Z)){*R=*Pt;return;}
fe z1z1,z2z2,u1,u2,s1,s2,t;
sqrmod(&Pt->Z,&P256P,&z1z1);sqrmod(&Q->Z,&P256P,&z2z2);
mulmod(&Pt->X,&z2z2,&P256P,&u1);mulmod(&Q->X,&z1z1,&P256P,&u2);
mulmod(&Q->Z,&z2z2,&P256P,&t);mulmod(&Pt->Y,&t,&P256P,&s1);
mulmod(&Pt->Z,&z1z1,&P256P,&t);mulmod(&Q->Y,&t,&P256P,&s2);
if(fe_cmp(&u1,&u2)==0){if(fe_cmp(&s1,&s2)==0){jdbl(Pt,R);return;}memset(R,0,sizeof(*R));return;}
fe h,twoh,i,j,r2,s2ms1,v,rsq,twov,X3,vmx,s1j,s1j2,Y3,zs,zs2,Z3;
submod(&u2,&u1,&P256P,&h);addmod(&h,&h,&P256P,&twoh);sqrmod(&twoh,&P256P,&i);mulmod(&h,&i,&P256P,&j);
submod(&s2,&s1,&P256P,&s2ms1);addmod(&s2ms1,&s2ms1,&P256P,&r2);mulmod(&u1,&i,&P256P,&v);
sqrmod(&r2,&P256P,&rsq);addmod(&v,&v,&P256P,&twov);submod(&rsq,&j,&P256P,&t);submod(&t,&twov,&P256P,&X3);
submod(&v,&X3,&P256P,&vmx);mulmod(&r2,&vmx,&P256P,&t);mulmod(&s1,&j,&P256P,&s1j);addmod(&s1j,&s1j,&P256P,&s1j2);submod(&t,&s1j2,&P256P,&Y3);
addmod(&Pt->Z,&Q->Z,&P256P,&zs);sqrmod(&zs,&P256P,&zs2);submod(&zs2,&z1z1,&P256P,&t);submod(&t,&z2z2,&P256P,&zs);mulmod(&zs,&h,&P256P,&Z3);
R->X=X3;R->Y=Y3;R->Z=Z3;}
static void scalarmul(const fe*bx,const fe*by,const fe*k,jac*R){
jac base,acc,t;base.X=*bx;base.Y=*by;for(int i=0;i<8;i++)base.Z.v[i]=0;base.Z.v[0]=1;memset(&acc,0,sizeof(acc));
for(int bit=255;bit>=0;bit--){jdbl(&acc,&t);acc=t;if((k->v[bit>>5]>>(bit&31))&1){jac t2;jadd(&acc,&base,&t2);acc=t2;}}*R=acc;}
static void be_to_fe(const uint8_t*b,fe*o){for(int i=0;i<8;i++){int j=(7-i)*4;o->v[i]=((uint32_t)b[j]<<24)|((uint32_t)b[j+1]<<16)|((uint32_t)b[j+2]<<8)|(uint32_t)b[j+3];}}
int amni_ecdsa_p256_verify(const uint8_t Qx[32],const uint8_t Qy[32],const uint8_t hash[32],const uint8_t r[32],const uint8_t s[32]){
fe qx,qy,z,fr,fs;be_to_fe(Qx,&qx);be_to_fe(Qy,&qy);be_to_fe(hash,&z);be_to_fe(r,&fr);be_to_fe(s,&fs);
if(fe_iszero(&fr)||fe_iszero(&fs))return 0;
if(fe_cmp(&fr,&P256N)>=0||fe_cmp(&fs,&P256N)>=0)return 0;
fe w,u1,u2;invmod(&fs,&P256N,&w);mulmod(&z,&w,&P256N,&u1);mulmod(&fr,&w,&P256N,&u2);
jac T1,T2,R;scalarmul(&P256GX,&P256GY,&u1,&T1);scalarmul(&qx,&qy,&u2,&T2);jadd(&T1,&T2,&R);
if(fe_iszero(&R.Z))return 0;
fe z2,z2i,x;sqrmod(&R.Z,&P256P,&z2);invmod(&z2,&P256P,&z2i);mulmod(&R.X,&z2i,&P256P,&x);
if(fe_cmp(&x,&P256N)>=0){fe t;sub8(&x,&P256N,&t);x=t;}
return fe_cmp(&x,&fr)==0?1:0;}
