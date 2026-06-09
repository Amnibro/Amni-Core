#include <string.h>
#include "amni_core/ec_p384.h"
#define NL 12
typedef struct{uint32_t v[NL];}fe;
typedef struct{fe X,Y,Z;}jac;
static const fe P384P={{0xFFFFFFFF,0x00000000,0x00000000,0xFFFFFFFF,0xFFFFFFFE,0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF}};
static const fe P384N={{0xCCC52973,0xECEC196A,0x48B0A77A,0x581A0DB2,0xF4372DDF,0xC7634D81,0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF}};
static const fe P384GX={{0x72760AB7,0x3A545E38,0xBF55296C,0x5502F25D,0x82542A38,0x59F741E0,0x8BA79B98,0x6E1D3B62,0xF320AD74,0x8EB1C71E,0xBE8B0537,0xAA87CA22}};
static const fe P384GY={{0x90EA0E5F,0x7A431D7C,0x1D7E819D,0x0A60B1CE,0xB5F0B8C0,0xE9DA3113,0x289A147C,0xF8F41DBD,0x9292DC29,0x5D9E98BF,0x96262C6F,0x3617DE4A}};
static int fe_iszero(const fe*a){uint32_t x=0;for(int i=0;i<NL;i++)x|=a->v[i];return x==0;}
static int fe_cmp(const fe*a,const fe*b){for(int i=NL-1;i>=0;i--){if(a->v[i]!=b->v[i])return a->v[i]>b->v[i]?1:-1;}return 0;}
static uint32_t add_n(const fe*a,const fe*b,fe*o){uint64_t c=0;for(int i=0;i<NL;i++){uint64_t t=(uint64_t)a->v[i]+b->v[i]+c;o->v[i]=(uint32_t)t;c=t>>32;}return(uint32_t)c;}
static uint32_t sub_n(const fe*a,const fe*b,fe*o){uint64_t br=0;for(int i=0;i<NL;i++){uint64_t t=(uint64_t)a->v[i]-(uint64_t)b->v[i]-br;o->v[i]=(uint32_t)t;br=(t>>63)&1;}return(uint32_t)br;}
static void addmod(const fe*a,const fe*b,const fe*m,fe*o){fe t;uint32_t c=add_n(a,b,&t);if(c||fe_cmp(&t,m)>=0)sub_n(&t,m,o);else *o=t;}
static void submod(const fe*a,const fe*b,const fe*m,fe*o){fe t;uint32_t br=sub_n(a,b,&t);if(br)add_n(&t,m,o);else *o=t;}
static void mulmod(const fe*a,const fe*b,const fe*m,fe*o){
uint32_t p[2*NL];for(int i=0;i<2*NL;i++)p[i]=0;
for(int i=0;i<NL;i++){uint64_t c=0;for(int j=0;j<NL;j++){uint64_t t=(uint64_t)a->v[i]*(uint64_t)b->v[j]+(uint64_t)p[i+j]+c;p[i+j]=(uint32_t)t;c=t>>32;}p[i+NL]=(uint32_t)c;}
uint32_t r[NL+1];for(int i=0;i<=NL;i++)r[i]=0;
for(int bit=2*NL*32-1;bit>=0;bit--){
uint32_t carry=0;for(int i=0;i<=NL;i++){uint32_t nv=(r[i]<<1)|carry;carry=r[i]>>31;r[i]=nv;}
r[0]|=(p[bit>>5]>>(bit&31))&1u;
int ge;if(r[NL])ge=1;else{ge=1;for(int i=NL-1;i>=0;i--){if(r[i]!=m->v[i]){ge=r[i]>m->v[i];break;}}}
if(ge){uint64_t br=0;for(int i=0;i<NL;i++){uint64_t t=(uint64_t)r[i]-(uint64_t)m->v[i]-br;r[i]=(uint32_t)t;br=(t>>63)&1;}r[NL]-=(uint32_t)br;}}
for(int i=0;i<NL;i++)o->v[i]=r[i];}
static void sqrmod(const fe*a,const fe*m,fe*o){mulmod(a,a,m,o);}
static void modexp(const fe*a,const fe*e,const fe*m,fe*o){fe r;for(int i=0;i<NL;i++)r.v[i]=0;r.v[0]=1;
for(int bit=NL*32-1;bit>=0;bit--){fe t;mulmod(&r,&r,m,&t);r=t;if((e->v[bit>>5]>>(bit&31))&1){mulmod(&r,a,m,&t);r=t;}}*o=r;}
static void invmod(const fe*a,const fe*m,fe*o){fe e,two={{2,0,0,0,0,0,0,0,0,0,0,0}};sub_n(m,&two,&e);modexp(a,&e,m,o);}
static void jdbl(const jac*Pt,jac*R){
if(fe_iszero(&Pt->Z)){*R=*Pt;return;}
fe d,g,b,xmd,xpd,pr,a,a2,asq,b2,b4,b8,X3,ypz,ypz2,t,Z3,fbx,am,gsq,g2,g4,g8,Y3;
sqrmod(&Pt->Z,&P384P,&d);sqrmod(&Pt->Y,&P384P,&g);mulmod(&Pt->X,&g,&P384P,&b);
submod(&Pt->X,&d,&P384P,&xmd);addmod(&Pt->X,&d,&P384P,&xpd);mulmod(&xmd,&xpd,&P384P,&pr);
addmod(&pr,&pr,&P384P,&a2);addmod(&a2,&pr,&P384P,&a);
sqrmod(&a,&P384P,&asq);addmod(&b,&b,&P384P,&b2);addmod(&b2,&b2,&P384P,&b4);addmod(&b4,&b4,&P384P,&b8);
submod(&asq,&b8,&P384P,&X3);
addmod(&Pt->Y,&Pt->Z,&P384P,&ypz);sqrmod(&ypz,&P384P,&ypz2);submod(&ypz2,&g,&P384P,&t);submod(&t,&d,&P384P,&Z3);
submod(&b4,&X3,&P384P,&fbx);mulmod(&a,&fbx,&P384P,&am);
sqrmod(&g,&P384P,&gsq);addmod(&gsq,&gsq,&P384P,&g2);addmod(&g2,&g2,&P384P,&g4);addmod(&g4,&g4,&P384P,&g8);
submod(&am,&g8,&P384P,&Y3);
R->X=X3;R->Y=Y3;R->Z=Z3;}
static void jadd(const jac*Pt,const jac*Q,jac*R){
if(fe_iszero(&Pt->Z)){*R=*Q;return;}
if(fe_iszero(&Q->Z)){*R=*Pt;return;}
fe z1z1,z2z2,u1,u2,s1,s2,t;
sqrmod(&Pt->Z,&P384P,&z1z1);sqrmod(&Q->Z,&P384P,&z2z2);
mulmod(&Pt->X,&z2z2,&P384P,&u1);mulmod(&Q->X,&z1z1,&P384P,&u2);
mulmod(&Q->Z,&z2z2,&P384P,&t);mulmod(&Pt->Y,&t,&P384P,&s1);
mulmod(&Pt->Z,&z1z1,&P384P,&t);mulmod(&Q->Y,&t,&P384P,&s2);
if(fe_cmp(&u1,&u2)==0){if(fe_cmp(&s1,&s2)==0){jdbl(Pt,R);return;}memset(R,0,sizeof(*R));return;}
fe h,twoh,i,j,r2,s2ms1,v,rsq,twov,X3,vmx,s1j,s1j2,Y3,zs,zs2,Z3;
submod(&u2,&u1,&P384P,&h);addmod(&h,&h,&P384P,&twoh);sqrmod(&twoh,&P384P,&i);mulmod(&h,&i,&P384P,&j);
submod(&s2,&s1,&P384P,&s2ms1);addmod(&s2ms1,&s2ms1,&P384P,&r2);mulmod(&u1,&i,&P384P,&v);
sqrmod(&r2,&P384P,&rsq);addmod(&v,&v,&P384P,&twov);submod(&rsq,&j,&P384P,&t);submod(&t,&twov,&P384P,&X3);
submod(&v,&X3,&P384P,&vmx);mulmod(&r2,&vmx,&P384P,&t);mulmod(&s1,&j,&P384P,&s1j);addmod(&s1j,&s1j,&P384P,&s1j2);submod(&t,&s1j2,&P384P,&Y3);
addmod(&Pt->Z,&Q->Z,&P384P,&zs);sqrmod(&zs,&P384P,&zs2);submod(&zs2,&z1z1,&P384P,&t);submod(&t,&z2z2,&P384P,&zs);mulmod(&zs,&h,&P384P,&Z3);
R->X=X3;R->Y=Y3;R->Z=Z3;}
static void scalarmul(const fe*bx,const fe*by,const fe*k,jac*R){
jac base,acc,t;base.X=*bx;base.Y=*by;for(int i=0;i<NL;i++)base.Z.v[i]=0;base.Z.v[0]=1;memset(&acc,0,sizeof(acc));
for(int bit=NL*32-1;bit>=0;bit--){jdbl(&acc,&t);acc=t;if((k->v[bit>>5]>>(bit&31))&1){jac t2;jadd(&acc,&base,&t2);acc=t2;}}*R=acc;}
static void be_to_fe(const uint8_t*b,fe*o){for(int i=0;i<NL;i++){int j=(NL-1-i)*4;o->v[i]=((uint32_t)b[j]<<24)|((uint32_t)b[j+1]<<16)|((uint32_t)b[j+2]<<8)|(uint32_t)b[j+3];}}
int amni_ecdsa_p384_verify(const uint8_t Qx[48],const uint8_t Qy[48],const uint8_t hash[48],const uint8_t r[48],const uint8_t s[48]){
fe qx,qy,z,fr,fs;be_to_fe(Qx,&qx);be_to_fe(Qy,&qy);be_to_fe(hash,&z);be_to_fe(r,&fr);be_to_fe(s,&fs);
if(fe_iszero(&fr)||fe_iszero(&fs))return 0;
if(fe_cmp(&fr,&P384N)>=0||fe_cmp(&fs,&P384N)>=0)return 0;
fe w,u1,u2;invmod(&fs,&P384N,&w);mulmod(&z,&w,&P384N,&u1);mulmod(&fr,&w,&P384N,&u2);
jac T1,T2,R;scalarmul(&P384GX,&P384GY,&u1,&T1);scalarmul(&qx,&qy,&u2,&T2);jadd(&T1,&T2,&R);
if(fe_iszero(&R.Z))return 0;
fe z2,z2i,x;sqrmod(&R.Z,&P384P,&z2);invmod(&z2,&P384P,&z2i);mulmod(&R.X,&z2i,&P384P,&x);
if(fe_cmp(&x,&P384N)>=0){fe t;sub_n(&x,&P384N,&t);x=t;}
return fe_cmp(&x,&fr)==0?1:0;}
