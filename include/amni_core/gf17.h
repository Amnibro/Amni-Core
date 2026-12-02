#ifndef AMNI_CORE_GF17_H
#define AMNI_CORE_GF17_H
#include <stdint.h>
#define AMNI_GF17_P 17u
#define AMNI_GF17_GEN 3u
#define AMNI_GF17_RS_N 16u
#define AMNI_GF17_RS_K 12u
#define AMNI_GF17_RS_T 2u
int64_t amni_gf17_norm(int64_t x);
int64_t amni_gf17_add(int64_t a,int64_t b);
int64_t amni_gf17_sub(int64_t a,int64_t b);
int64_t amni_gf17_neg(int64_t a);
int64_t amni_gf17_mul(int64_t a,int64_t b);
int64_t amni_gf17_pow(int64_t a,int64_t e);
int64_t amni_gf17_inv(int64_t a);
int64_t amni_gf17_div(int64_t a,int64_t b);
int64_t amni_gf17_exp(int64_t k);
int64_t amni_gf17_log(int64_t a);
int64_t amni_gf17_sbox(int64_t x);
int64_t amni_gf17_isbox(int64_t x);
uint32_t amni_gf17_pack4(uint8_t d0,uint8_t d1,uint8_t d2,uint8_t d3);
uint8_t amni_gf17_unpack4(uint32_t word,int64_t k);
int64_t amni_gf17_pack_bytes(const uint8_t*src,int64_t n_digits,uint8_t*dst);
int64_t amni_gf17_unpack_bytes(const uint8_t*src,int64_t n_digits,uint8_t*dst);
int64_t amni_gf17_u64_to_b17(uint64_t val,char*dst,int64_t cap);
uint64_t amni_gf17_b17_to_u64(const char*src,int64_t len);
int64_t amni_gf17_rs_encode(const uint8_t*msg12,uint8_t*cw16);
int64_t amni_gf17_rs_decode(uint8_t*cw16);
uint64_t amni_gf17_hash64(const uint8_t*data,int64_t len);
int64_t amni_gf17_dot(const uint8_t*a,const uint8_t*b,int64_t n);
int64_t amni_gf17_selftest(void);
#endif
