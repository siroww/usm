/* lms.h - LMS-SHAKE (H = 5, M32) + LM-OTS (N32, W8), RFC 8554 / NIST SP 800-208 */
#ifndef LMS_H
#define LMS_H

#include <stdlib.h>
#include <stdint.h>
#include "vars.h"

typedef struct {
    uint8_t  I[16];
    uint8_t  seed[32];
    uint32_t q;                         /* starea: urmatoarea cheie OTS nefolosita */
    uint8_t  T[2 * LMS_LEAVES][32];     /* T[1] = radacina, T[32+q] = frunze */
} lms_key;

void LMS_keygen(lms_key *k, const uint8_t I[16], const uint8_t seed[32]);
void LMS_pubkey(const lms_key *k, uint8_t pk[LMS_PK_BYTES]);

/* Semneaza cu cheia OTS curenta (q) si incrementeaza q. Intoarce 0 sau -1 (chei epuizate). */
int LMS_sign(lms_key *k, const uint8_t *M, size_t mlen, const uint8_t C[32],
             uint8_t sig[LMS_SIG_BYTES]);

/* 1 = valida, 0 = invalida */
int LMS_verify(const uint8_t pk[LMS_PK_BYTES], const uint8_t *M, size_t mlen,
               const uint8_t sig[LMS_SIG_BYTES]);

#endif
