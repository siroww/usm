/* elgamal.h - ElGamal multiplicativ-omomorf in Z_p* (aritmetica uint64_t) */
#ifndef ELGAMAL_H
#define ELGAMAL_H

#include <stdlib.h>
#include <stdint.h>
#include "common.h"

typedef struct {
    uint64_t p, g;
    uint64_t x;      /* cheia privata */
    uint64_t h;      /* cheia publica h = g^x mod p */
} eg_key;

typedef struct {
    uint64_t c1, c2;
} eg_ct;

/* x = 2 + u mod (p-3); h = g^x mod p */
void EG_keygen(eg_key *key, uint64_t p, uint64_t g, uint64_t u);
/* (g^k, m * h^k) */
eg_ct EG_encrypt(const eg_key *key, uint64_t m, uint64_t k);
/* c2 * (c1^x)^-1 mod p */
uint64_t EG_decrypt(const eg_key *key, eg_ct c);
/* produs pe componente */
eg_ct EG_mul(uint64_t p, eg_ct a, eg_ct b);

/* cheia laboratorului: p = 2^31-1, g = 7, x din primul u64 al fluxului egh */
void EG_lab_key(drbg_ctx *g, eg_key *key);
/* cifreaza fiecare caracter; out are 8*mlen octeti: c1 || c2 (u32 big-endian) per caracter.
 * k_i = 2 + u64 mod (p-3) este luat din flux, in ordine. */
void EG_encrypt_msg(const eg_key *key, drbg_ctx *g, const uint8_t *M, size_t mlen, uint8_t *out);
/* intoarce numarul de caractere sau -1 daca formatul este gresit */
int EG_decrypt_msg(const eg_key *key, const uint8_t *enc, size_t enclen, uint8_t *out);

#endif
