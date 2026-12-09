/* slhdsa.h - SLH-DSA-SHAKE-128f (FIPS 205) */
#ifndef SLHDSA_H
#define SLHDSA_H

#include <stdlib.h>
#include <stdint.h>
#include "vars.h"

typedef struct {
    uint8_t sk_seed[SLH_N];
    uint8_t sk_prf[SLH_N];
    uint8_t pk_seed[SLH_N];
    uint8_t pk_root[SLH_N];
} slh_sk;

/* pk = PK.seed || PK.root (32 B) */
void SLH_keygen(const uint8_t sk_seed[16], const uint8_t sk_prf[16], const uint8_t pk_seed[16],
                slh_sk *sk, uint8_t pk[32]);

/* "pure", context vid: M' = 0x00 || 0x00 || M */
void SLH_sign(const slh_sk *sk, const uint8_t *M, size_t mlen, const uint8_t opt_rand[16],
              uint8_t sig[SLH_SIG_BYTES]);

/* 1 = valida, 0 = invalida */
int SLH_verify(const uint8_t pk[32], const uint8_t *M, size_t mlen,
               const uint8_t sig[SLH_SIG_BYTES]);

/* lant WOTS+: aplica F de s ori incepand de la pozitia i */
void wots_chain(uint8_t out[SLH_N], const uint8_t X[SLH_N], unsigned i, unsigned s,
                const uint8_t pk_seed[SLH_N], uint8_t adrs[32]);

#endif
