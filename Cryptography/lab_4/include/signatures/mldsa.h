/* mldsa.h - ML-DSA-44 (FIPS 204) */
#ifndef MLDSA_H
#define MLDSA_H

#include <stdlib.h>
#include <stdint.h>
#include "vars.h"

typedef struct {
    uint8_t rho[32];
    uint8_t Kseed[32];
    uint8_t tr[64];
    int32_t s1[MLDSA_L][256];   /* coeficienti in [-eta, eta]      */
    int32_t s2[MLDSA_K][256];
    int32_t t0[MLDSA_K][256];   /* coeficienti centrati (-2^12, 2^12] */
} mldsa_sk;

void dsa_ntt(int32_t w[256]);
void dsa_invntt(int32_t w[256]);

/* Keygen din sămânța xi; scrie pk (1312 B) si cheia secreta (forma interna) */
void MLDSA_keygen(const uint8_t xi[32], uint8_t pk[MLDSA_PK_BYTES], mldsa_sk *sk);

/* Semnare "pure", context vid: M' = 0x00 || 0x00 || M.
 * rnd = 32 B (varianta hedged). *iters = numarul de iteratii ale rejection sampling. */
void MLDSA_sign(const mldsa_sk *sk, const uint8_t *M, size_t mlen, const uint8_t rnd[32],
                uint8_t sig[MLDSA_SIG_BYTES], unsigned *iters);

/* returneaza 1 daca semnatura este valida, 0 altfel */
int MLDSA_verify(const uint8_t pk[MLDSA_PK_BYTES], const uint8_t *M, size_t mlen,
                 const uint8_t sig[MLDSA_SIG_BYTES]);

#endif
