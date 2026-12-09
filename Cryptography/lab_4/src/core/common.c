/* common.c - hex, big-endian, DRBG, seal/unseal, modpow/modinv */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common.h"
#include "vars.h"

/* ---------- hex ---------- */
void print_hex(const uint8_t *d, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++)
        printf("%02X", d[i]);
}

void print_hex_line(const char *label, const uint8_t *d, size_t n)
{
    printf("%s: ", label);
    print_hex(d, n);
    printf("\n");
}

void print_big(const char *label, const uint8_t *d, size_t n)
{
    uint8_t h[32];
    sha3_256(h, d, n);
    printf("%s: %lu B sha3-256: ", label, (unsigned long)n);
    print_hex(h, 32);
    printf("\n");
}

static int hexval(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

int hex_decode(const char *s, uint8_t *out, size_t maxlen)
{
    size_t n = strlen(s), i;
    if (n % 2 != 0 || n / 2 > maxlen)
        return -1;
    for (i = 0; i < n / 2; i++) {
        int a = hexval(s[2 * i]), b = hexval(s[2 * i + 1]);
        if (a < 0 || b < 0)
            return -1;
        out[i] = (uint8_t)((a << 4) | b);
    }
    return (int)(n / 2);
}

/* ---------- big-endian ---------- */
void put_be16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

void put_be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

void put_be64(uint8_t *p, uint64_t v)
{
    put_be32(p, (uint32_t)(v >> 32));
    put_be32(p + 4, (uint32_t)v);
}

uint32_t get_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

/* ---------- DRBG ---------- */
void drbg_init(drbg_ctx *c, const char *label, const char *password)
{
    uint8_t zero = 0x00;
    shake256_init(c);
    keccak_absorb(c, (const uint8_t *)label, strlen(label));
    keccak_absorb(c, &zero, 1);
    keccak_absorb(c, (const uint8_t *)password, strlen(password));
    keccak_finalize(c);
}

void drbg_bytes(drbg_ctx *c, uint8_t *out, size_t n)
{
    keccak_squeeze(c, out, n);
}

uint64_t drbg_u64(drbg_ctx *c)
{
    uint8_t b[8];
    uint64_t v = 0;
    int i;
    keccak_squeeze(c, b, 8);
    for (i = 7; i >= 0; i--)
        v = (v << 8) | b[i];
    return v;
}

/* ---------- seal ---------- */
static void seal_tag(const uint8_t K[32], const uint8_t *C, size_t clen, uint8_t tag[16])
{
    keccak_ctx c;
    uint8_t full[32];
    sha3_256_init(&c);
    keccak_absorb(&c, (const uint8_t *)LBL_MAC, strlen(LBL_MAC));
    keccak_absorb(&c, K, 32);
    keccak_absorb(&c, C, clen);
    keccak_squeeze(&c, full, 32);
    memcpy(tag, full, 16);
}

static void seal_xor(const uint8_t K[32], const uint8_t *in, size_t len, uint8_t *out)
{
    keccak_ctx c;
    size_t i;
    shake256_init(&c);
    keccak_absorb(&c, (const uint8_t *)LBL_STREAM, strlen(LBL_STREAM));
    keccak_absorb(&c, K, 32);
    keccak_squeeze(&c, out, len);            /* out = ks */
    for (i = 0; i < len; i++)
        out[i] ^= in[i];
}

void seal(const uint8_t K[32], const uint8_t *M, size_t mlen, uint8_t *out)
{
    seal_xor(K, M, mlen, out);               /* C = M xor ks */
    seal_tag(K, out, mlen, out + mlen);      /* tag peste C  */
}

int unseal(const uint8_t K[32], const uint8_t *enc, size_t enclen, uint8_t *out)
{
    uint8_t tag[16];
    size_t clen;
    unsigned diff = 0, i;
    if (enclen < 16)
        return -1;
    clen = enclen - 16;
    seal_tag(K, enc, clen, tag);
    for (i = 0; i < 16; i++)
        diff |= (unsigned)(tag[i] ^ enc[clen + i]);
    if (diff != 0)
        return -1;                           /* eticheta verificata INAINTE de decriptare */
    seal_xor(K, enc, clen, out);
    return (int)clen;
}

/* ---------- modpow / modinv ---------- */
uint64_t modpow(uint64_t b, uint64_t e, uint64_t p)
{
    uint64_t r = 1;
    b %= p;
    while (e > 0) {
        if (e & 1u)
            r = (r * b) % p;
        b = (b * b) % p;
        e >>= 1;
    }
    return r;
}

uint64_t modinv(uint64_t a, uint64_t p)
{
    return modpow(a, p - 2, p);
}
