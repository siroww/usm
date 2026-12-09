/* elgamal.c - ElGamal multiplicativ-omomorf */
#include "elgamal.h"
#include "vars.h"

void EG_keygen(eg_key *key, uint64_t p, uint64_t g, uint64_t u)
{
    key->p = p;
    key->g = g;
    key->x = 2 + u % (p - 3);
    key->h = modpow(g, key->x, p);
}

eg_ct EG_encrypt(const eg_key *key, uint64_t m, uint64_t k)
{
    eg_ct c;
    c.c1 = modpow(key->g, k, key->p);
    c.c2 = (m % key->p) * modpow(key->h, k, key->p) % key->p;
    return c;
}

uint64_t EG_decrypt(const eg_key *key, eg_ct c)
{
    uint64_t s = modpow(c.c1, key->x, key->p);
    return c.c2 * modinv(s, key->p) % key->p;
}

eg_ct EG_mul(uint64_t p, eg_ct a, eg_ct b)
{
    eg_ct r;
    r.c1 = a.c1 * b.c1 % p;
    r.c2 = a.c2 * b.c2 % p;
    return r;
}

void EG_lab_key(drbg_ctx *g, eg_key *key)
{
    EG_keygen(key, EG_P, EG_G, drbg_u64(g));
}

void EG_encrypt_msg(const eg_key *key, drbg_ctx *g, const uint8_t *M, size_t mlen, uint8_t *out)
{
    size_t i;
    for (i = 0; i < mlen; i++) {
        uint64_t k = 2 + drbg_u64(g) % (key->p - 3);
        eg_ct c = EG_encrypt(key, M[i], k);
        put_be32(out + 8 * i, (uint32_t)c.c1);
        put_be32(out + 8 * i + 4, (uint32_t)c.c2);
    }
}

int EG_decrypt_msg(const eg_key *key, const uint8_t *enc, size_t enclen, uint8_t *out)
{
    size_t i, n;
    if (enclen == 0 || enclen % 8 != 0)
        return -1;
    n = enclen / 8;
    for (i = 0; i < n; i++) {
        eg_ct c;
        c.c1 = get_be32(enc + 8 * i);
        c.c2 = get_be32(enc + 8 * i + 4);
        out[i] = (uint8_t)EG_decrypt(key, c);
    }
    return (int)n;
}
