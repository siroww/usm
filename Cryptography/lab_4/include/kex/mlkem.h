/* mlkem.h - ML-KEM-768 (FIPS 203) si combinatorul hibrid X25519 + ML-KEM-768 */
#ifndef MLKEM_H
#define MLKEM_H

#include <stdint.h>
#include "vars.h"

/* ---- primitive (ML-KEM) ---- */
void ntt(uint16_t f[256]);
void invntt(uint16_t f[256]);
uint16_t compress(unsigned d, uint16_t x);
uint16_t decompress(unsigned d, uint16_t y);
void byte_encode(unsigned d, const uint16_t f[256], uint8_t *out);   /* 32*d octeti */
void byte_decode(unsigned d, const uint8_t *in, uint16_t f[256]);

/* ---- KEM ---- */
void MLKEM_keygen(const uint8_t d[32], const uint8_t z[32],
                  uint8_t ek[MLKEM_EK_BYTES], uint8_t dk[MLKEM_DK_BYTES]);
void MLKEM_encaps(const uint8_t ek[MLKEM_EK_BYTES], const uint8_t m[32],
                  uint8_t K[32], uint8_t ct[MLKEM_CT_BYTES]);
void MLKEM_decaps(const uint8_t dk[MLKEM_DK_BYTES], const uint8_t ct[MLKEM_CT_BYTES],
                  uint8_t K[32]);

/* ---- hibrid ---- */
/* K = SHA3-256(ss_M || ss_X || ct_X || pk_X || "LAB4-HYBRID") */
void HYB_combine(uint8_t K[32], const uint8_t ss_M[32], const uint8_t ss_X[32],
                 const uint8_t ct_X[32], const uint8_t pk_X[32]);

typedef struct {
    uint8_t ek[MLKEM_EK_BYTES];
    uint8_t ct[MLKEM_CT_BYTES];
    uint8_t pk_B[32];       /* X25519(sk_B, 9)           */
    uint8_t pk_A[32];       /* ct_X = X25519(sk_A, 9)    */
    uint8_t ss_M[32];
    uint8_t ss_X[32];
    uint8_t K[32];
} hyb_result;

/* returneaza 0 daca ambele parti obtin aceleasi chei, -1 altfel */
int HYB_run(const char *password, hyb_result *r);

#endif
