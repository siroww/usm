/* keccak.h - Keccak-f[1600], SHA3-256/512, SHAKE128/256 (FIPS 202), API in flux */
#ifndef KECCAK_H
#define KECCAK_H

#include <stdlib.h>
#include <stdint.h>

typedef struct {
    uint64_t st[25];
    unsigned rate;     /* in octeti */
    unsigned pos;      /* pozitia curenta in bloc */
    uint8_t  dsuf;     /* 0x06 (SHA3) sau 0x1F (SHAKE) */
    int      squeezing;
} keccak_ctx;

void keccak_f1600(uint64_t st[25]);

void keccak_init(keccak_ctx *c, unsigned rate, uint8_t dsuf);
void keccak_absorb(keccak_ctx *c, const uint8_t *in, size_t len);
void keccak_finalize(keccak_ctx *c);
void keccak_squeeze(keccak_ctx *c, uint8_t *out, size_t len);

void shake128_init(keccak_ctx *c);
void shake256_init(keccak_ctx *c);
void sha3_256_init(keccak_ctx *c);
void sha3_512_init(keccak_ctx *c);

/* functii dintr-un singur apel */
void sha3_256(uint8_t out[32], const uint8_t *in, size_t len);
void sha3_512(uint8_t out[64], const uint8_t *in, size_t len);
void shake128(uint8_t *out, size_t outlen, const uint8_t *in, size_t len);
void shake256(uint8_t *out, size_t outlen, const uint8_t *in, size_t len);

#endif
