/* keccak.c - Keccak-f[1600] si constructiile SHA3 / SHAKE (FIPS 202) */
#include <string.h>
#include "keccak.h"
#include "vars.h"

#define ROTL64(x, y) (((x) << (y)) | ((x) >> (64 - (y))))

void keccak_f1600(uint64_t st[25])
{
    uint64_t bc[5], t;
    unsigned r, i, j;

    for (r = 0; r < 24; r++) {
        /* theta */
        for (i = 0; i < 5; i++)
            bc[i] = st[i] ^ st[i + 5] ^ st[i + 10] ^ st[i + 15] ^ st[i + 20];
        for (i = 0; i < 5; i++) {
            t = bc[(i + 4) % 5] ^ ROTL64(bc[(i + 1) % 5], 1);
            for (j = 0; j < 25; j += 5)
                st[j + i] ^= t;
        }
        /* rho + pi */
        t = st[1];
        for (i = 0; i < 24; i++) {
            j = KECCAK_PILN[i];
            bc[0] = st[j];
            st[j] = ROTL64(t, KECCAK_ROTC[i]);
            t = bc[0];
        }
        /* chi */
        for (j = 0; j < 25; j += 5) {
            for (i = 0; i < 5; i++)
                bc[i] = st[j + i];
            for (i = 0; i < 5; i++)
                st[j + i] ^= (~bc[(i + 1) % 5]) & bc[(i + 2) % 5];
        }
        /* iota */
        st[0] ^= KECCAK_RC[r];
    }
}

void keccak_init(keccak_ctx *c, unsigned rate, uint8_t dsuf)
{
    memset(c->st, 0, sizeof(c->st));
    c->rate = rate;
    c->pos = 0;
    c->dsuf = dsuf;
    c->squeezing = 0;
}

void keccak_absorb(keccak_ctx *c, const uint8_t *in, size_t len)
{
    size_t i;
    for (i = 0; i < len; i++) {
        c->st[c->pos >> 3] ^= (uint64_t)in[i] << (8u * (c->pos & 7u));
        c->pos++;
        if (c->pos == c->rate) {
            keccak_f1600(c->st);
            c->pos = 0;
        }
    }
}

void keccak_finalize(keccak_ctx *c)
{
    /* padding pad10*1 cu sufixul de domeniu (0x06 pentru SHA3, 0x1F pentru SHAKE) */
    c->st[c->pos >> 3] ^= (uint64_t)c->dsuf << (8u * (c->pos & 7u));
    c->st[(c->rate - 1) >> 3] ^= (uint64_t)0x80 << (8u * ((c->rate - 1) & 7u));
    keccak_f1600(c->st);
    c->pos = 0;
    c->squeezing = 1;
}

void keccak_squeeze(keccak_ctx *c, uint8_t *out, size_t len)
{
    size_t i;
    if (!c->squeezing)
        keccak_finalize(c);
    for (i = 0; i < len; i++) {
        if (c->pos == c->rate) {
            keccak_f1600(c->st);
            c->pos = 0;
        }
        out[i] = (uint8_t)(c->st[c->pos >> 3] >> (8u * (c->pos & 7u)));
        c->pos++;
    }
}

void shake128_init(keccak_ctx *c) { keccak_init(c, RATE_SHAKE128, DSUF_SHAKE); }
void shake256_init(keccak_ctx *c) { keccak_init(c, RATE_SHAKE256, DSUF_SHAKE); }
void sha3_256_init(keccak_ctx *c) { keccak_init(c, RATE_SHA3_256, DSUF_SHA3); }
void sha3_512_init(keccak_ctx *c) { keccak_init(c, RATE_SHA3_512, DSUF_SHA3); }

void sha3_256(uint8_t out[32], const uint8_t *in, size_t len)
{
    keccak_ctx c;
    sha3_256_init(&c);
    keccak_absorb(&c, in, len);
    keccak_squeeze(&c, out, 32);
}

void sha3_512(uint8_t out[64], const uint8_t *in, size_t len)
{
    keccak_ctx c;
    sha3_512_init(&c);
    keccak_absorb(&c, in, len);
    keccak_squeeze(&c, out, 64);
}

void shake128(uint8_t *out, size_t outlen, const uint8_t *in, size_t len)
{
    keccak_ctx c;
    shake128_init(&c);
    keccak_absorb(&c, in, len);
    keccak_squeeze(&c, out, outlen);
}

void shake256(uint8_t *out, size_t outlen, const uint8_t *in, size_t len)
{
    keccak_ctx c;
    shake256_init(&c);
    keccak_absorb(&c, in, len);
    keccak_squeeze(&c, out, outlen);
}
