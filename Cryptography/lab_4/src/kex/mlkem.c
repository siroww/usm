/* mlkem.c - ML-KEM-768 conform FIPS 203 (versiunea finala, august 2024)
 * + combinatorul hibrid X25519 + ML-KEM-768.
 * Coeficientii polinoamelor sunt pastrati redusi in [0, q). */
#include <string.h>
#include "mlkem.h"
#include "keccak.h"
#include "common.h"
#include "x25519.h"

#define Q  MLKEM_Q
#define K_ MLKEM_K

typedef uint16_t poly[256];

/* ------------------------------------------------------------------ */
/* NTT / NTT^-1 (Algoritmii 9 si 10 din FIPS 203)                      */
/* ------------------------------------------------------------------ */
void ntt(uint16_t f[256])
{
    unsigned i = 1, len, start, j;
    for (len = 128; len >= 2; len >>= 1) {
        for (start = 0; start < 256; start += 2 * len) {
            uint32_t zeta = MLKEM_ZETAS[i++];
            for (j = start; j < start + len; j++) {
                uint32_t t = (zeta * f[j + len]) % Q;
                f[j + len] = (uint16_t)((f[j] + Q - t) % Q);
                f[j] = (uint16_t)((f[j] + t) % Q);
            }
        }
    }
}

void invntt(uint16_t f[256])
{
    unsigned i = 127, len, start, j;
    for (len = 2; len <= 128; len <<= 1) {
        for (start = 0; start < 256; start += 2 * len) {
            uint32_t zeta = MLKEM_ZETAS[i--];
            for (j = start; j < start + len; j++) {
                uint32_t t = f[j];
                f[j] = (uint16_t)((t + f[j + len]) % Q);
                f[j + len] = (uint16_t)((zeta * ((f[j + len] + Q - t) % Q)) % Q);
            }
        }
    }
    for (j = 0; j < 256; j++)                /* 128^-1 mod q = 3303 */
        f[j] = (uint16_t)((f[j] * 3303u) % Q);
}

/* r += a o b  (inmultire in T_q, BaseCaseMultiply pe 128 perechi) */
static void basemul_acc(poly r, const poly a, const poly b)
{
    unsigned i;
    for (i = 0; i < 128; i++) {
        uint32_t a0 = a[2 * i], a1 = a[2 * i + 1];
        uint32_t b0 = b[2 * i], b1 = b[2 * i + 1];
        uint32_t gam = MLKEM_GAMMAS[i];
        uint32_t c0 = a0 * b0 + ((a1 * b1) % Q) * gam;
        uint32_t c1 = a0 * b1 + a1 * b0;
        r[2 * i]     = (uint16_t)((r[2 * i] + c0) % Q);
        r[2 * i + 1] = (uint16_t)((r[2 * i + 1] + c1) % Q);
    }
}

static void poly_add(poly r, const poly a, const poly b)
{
    unsigned i;
    for (i = 0; i < 256; i++)
        r[i] = (uint16_t)((a[i] + b[i]) % Q);
}

static void poly_sub(poly r, const poly a, const poly b)
{
    unsigned i;
    for (i = 0; i < 256; i++)
        r[i] = (uint16_t)((a[i] + Q - b[i]) % Q);
}

/* ------------------------------------------------------------------ */
/* Compress / Decompress / ByteEncode / ByteDecode                      */
/* ------------------------------------------------------------------ */
/* round(2^d * x / q) mod 2^d, numai in aritmetica intreaga:
 * floor((2^(d+1) * x + q) / (2q)) */
uint16_t compress(unsigned d, uint16_t x)
{
    uint32_t v = (((uint32_t)x << (d + 1)) + Q) / (2u * Q);
    return (uint16_t)(v & ((1u << d) - 1u));
}

/* round(q * y / 2^d) = floor((q*y + 2^(d-1)) / 2^d) */
uint16_t decompress(unsigned d, uint16_t y)
{
    return (uint16_t)(((uint32_t)Q * y + (1u << (d - 1))) >> d);
}

void byte_encode(unsigned d, const uint16_t f[256], uint8_t *out)
{
    unsigned i, b;
    memset(out, 0, 32u * d);
    for (i = 0; i < 256; i++)
        for (b = 0; b < d; b++) {
            unsigned pos = i * d + b;
            out[pos >> 3] |= (uint8_t)(((f[i] >> b) & 1u) << (pos & 7u));
        }
}

void byte_decode(unsigned d, const uint8_t *in, uint16_t f[256])
{
    unsigned i, b;
    for (i = 0; i < 256; i++) {
        uint32_t v = 0;
        for (b = 0; b < d; b++) {
            unsigned pos = i * d + b;
            v |= (uint32_t)((in[pos >> 3] >> (pos & 7u)) & 1u) << b;
        }
        f[i] = (uint16_t)(d == 12 ? v % Q : v);
    }
}

/* ------------------------------------------------------------------ */
/* Esantionare: SampleNTT (Alg. 7), CBD_2 (Alg. 8), PRF                  */
/* ------------------------------------------------------------------ */
static void sample_ntt(poly a, const uint8_t rho[32], uint8_t j, uint8_t i)
{
    keccak_ctx x;
    uint8_t b[3];
    unsigned n = 0;
    shake128_init(&x);
    keccak_absorb(&x, rho, 32);
    keccak_absorb(&x, &j, 1);                /* rho || j || i */
    keccak_absorb(&x, &i, 1);
    while (n < 256) {
        uint32_t d1, d2;
        keccak_squeeze(&x, b, 3);
        d1 = (uint32_t)b[0] + 256u * (b[1] & 15u);
        d2 = ((uint32_t)b[1] >> 4) + 16u * b[2];
        if (d1 < Q)
            a[n++] = (uint16_t)d1;
        if (d2 < Q && n < 256)
            a[n++] = (uint16_t)d2;
    }
}

/* PRF_2(s, N) = SHAKE256(s || N, 128), apoi CBD_2 */
static void prf_cbd2(poly f, const uint8_t s[32], uint8_t N)
{
    uint8_t in[33], buf[128];
    unsigned i, j;
    memcpy(in, s, 32);
    in[32] = N;
    shake256(buf, 128, in, 33);
    for (i = 0; i < 32; i++) {
        uint32_t t = (uint32_t)buf[4 * i] | ((uint32_t)buf[4 * i + 1] << 8) |
                     ((uint32_t)buf[4 * i + 2] << 16) | ((uint32_t)buf[4 * i + 3] << 24);
        uint32_t dd = (t & 0x55555555u) + ((t >> 1) & 0x55555555u);
        for (j = 0; j < 8; j++) {
            int a = (int)((dd >> (4 * j)) & 3u);
            int b = (int)((dd >> (4 * j + 2)) & 3u);
            f[8 * i + j] = (uint16_t)((a - b + (int)Q) % (int)Q);
        }
    }
}

static void gen_matrix(poly A[K_][K_], const uint8_t rho[32])
{
    int i, j;
    for (i = 0; i < K_; i++)
        for (j = 0; j < K_; j++)
            sample_ntt(A[i][j], rho, (uint8_t)j, (uint8_t)i);   /* A[i][j] <- XOF(rho, j, i) */
}

/* ------------------------------------------------------------------ */
/* K-PKE (intern)                                                       */
/* ------------------------------------------------------------------ */
static void pke_encrypt(const uint8_t *ek, const uint8_t m[32], const uint8_t r[32],
                        uint8_t ct[MLKEM_CT_BYTES])
{
    poly That[K_], A[K_][K_], y[K_], e1[K_], u[K_], e2, v, mu, tmp;
    uint8_t N = 0;
    int i, j;

    for (i = 0; i < K_; i++)
        byte_decode(12, ek + 384 * i, That[i]);
    gen_matrix(A, ek + 384 * K_);                /* rho = ultimii 32 B din ek */

    for (i = 0; i < K_; i++) prf_cbd2(y[i], r, N++);
    for (i = 0; i < K_; i++) prf_cbd2(e1[i], r, N++);
    prf_cbd2(e2, r, N++);
    for (i = 0; i < K_; i++) ntt(y[i]);

    /* u = NTT^-1(A^T o y^) + e1 */
    for (i = 0; i < K_; i++) {
        memset(tmp, 0, sizeof(tmp));
        for (j = 0; j < K_; j++)
            basemul_acc(tmp, A[j][i], y[j]);
        invntt(tmp);
        poly_add(u[i], tmp, e1[i]);
    }
    /* v = NTT^-1(t^ o y^) + e2 + Decompress_1(m) */
    memset(tmp, 0, sizeof(tmp));
    for (j = 0; j < K_; j++)
        basemul_acc(tmp, That[j], y[j]);
    invntt(tmp);
    byte_decode(1, m, mu);
    for (j = 0; j < 256; j++)
        mu[j] = decompress(1, mu[j]);
    poly_add(v, tmp, e2);
    poly_add(v, v, mu);

    for (i = 0; i < K_; i++) {
        poly c;
        for (j = 0; j < 256; j++)
            c[j] = compress(MLKEM_DU, u[i][j]);
        byte_encode(MLKEM_DU, c, ct + 320 * i);
    }
    {
        poly c;
        for (j = 0; j < 256; j++)
            c[j] = compress(MLKEM_DV, v[j]);
        byte_encode(MLKEM_DV, c, ct + 320 * K_);
    }
}

static void pke_decrypt(const uint8_t *dkpke, const uint8_t ct[MLKEM_CT_BYTES], uint8_t m[32])
{
    poly u[K_], v, shat[K_], tmp, w, mm;
    int i, j;

    for (i = 0; i < K_; i++) {
        byte_decode(MLKEM_DU, ct + 320 * i, u[i]);
        for (j = 0; j < 256; j++)
            u[i][j] = decompress(MLKEM_DU, u[i][j]);
        byte_decode(12, dkpke + 384 * i, shat[i]);
    }
    byte_decode(MLKEM_DV, ct + 320 * K_, v);
    for (j = 0; j < 256; j++)
        v[j] = decompress(MLKEM_DV, v[j]);

    memset(tmp, 0, sizeof(tmp));
    for (i = 0; i < K_; i++) {
        ntt(u[i]);
        basemul_acc(tmp, shat[i], u[i]);
    }
    invntt(tmp);
    poly_sub(w, v, tmp);
    for (j = 0; j < 256; j++)
        mm[j] = compress(1, w[j]);
    byte_encode(1, mm, m);
}

/* ------------------------------------------------------------------ */
/* ML-KEM.KeyGen / Encaps / Decaps (variantele interne)                  */
/* ------------------------------------------------------------------ */
void MLKEM_keygen(const uint8_t d[32], const uint8_t z[32],
                  uint8_t ek[MLKEM_EK_BYTES], uint8_t dk[MLKEM_DK_BYTES])
{
    uint8_t gin[33], g[64], N = 0;
    const uint8_t *rho, *sigma;
    poly A[K_][K_], s[K_], e[K_], t;
    int i, j;

    memcpy(gin, d, 32);
    gin[32] = (uint8_t)K_;                       /* d || k */
    sha3_512(g, gin, 33);
    rho = g;
    sigma = g + 32;

    gen_matrix(A, rho);
    for (i = 0; i < K_; i++) prf_cbd2(s[i], sigma, N++);
    for (i = 0; i < K_; i++) prf_cbd2(e[i], sigma, N++);
    for (i = 0; i < K_; i++) { ntt(s[i]); ntt(e[i]); }

    for (i = 0; i < K_; i++) {
        memset(t, 0, sizeof(t));
        for (j = 0; j < K_; j++)
            basemul_acc(t, A[i][j], s[j]);
        poly_add(t, t, e[i]);
        byte_encode(12, t, ek + 384 * i);
        byte_encode(12, s[i], dk + 384 * i);
    }
    memcpy(ek + 384 * K_, rho, 32);

    memcpy(dk + 384 * K_, ek, MLKEM_EK_BYTES);                       /* dk_pke || ek */
    sha3_256(dk + 384 * K_ + MLKEM_EK_BYTES, ek, MLKEM_EK_BYTES);    /* || H(ek)     */
    memcpy(dk + 384 * K_ + MLKEM_EK_BYTES + 32, z, 32);              /* || z         */
}

void MLKEM_encaps(const uint8_t ek[MLKEM_EK_BYTES], const uint8_t m[32],
                  uint8_t K[32], uint8_t ct[MLKEM_CT_BYTES])
{
    uint8_t in[64], g[64];
    memcpy(in, m, 32);
    sha3_256(in + 32, ek, MLKEM_EK_BYTES);       /* m || H(ek) */
    sha3_512(g, in, 64);                         /* (K, r) = G(m || H(ek)) */
    memcpy(K, g, 32);
    pke_encrypt(ek, m, g + 32, ct);
}

void MLKEM_decaps(const uint8_t dk[MLKEM_DK_BYTES], const uint8_t ct[MLKEM_CT_BYTES],
                  uint8_t K[32])
{
    const uint8_t *dkpke = dk;
    const uint8_t *ek = dk + 384 * K_;
    const uint8_t *h = dk + 384 * K_ + MLKEM_EK_BYTES;
    const uint8_t *z = dk + 384 * K_ + MLKEM_EK_BYTES + 32;
    uint8_t m[32], in[64], g[64], ct2[MLKEM_CT_BYTES], zc[32 + MLKEM_CT_BYTES], Kbar[32];
    unsigned diff = 0, i;

    pke_decrypt(dkpke, ct, m);
    memcpy(in, m, 32);
    memcpy(in + 32, h, 32);
    sha3_512(g, in, 64);                         /* (K', r') */
    pke_encrypt(ek, m, g + 32, ct2);             /* re-criptare */

    memcpy(zc, z, 32);
    memcpy(zc + 32, ct, MLKEM_CT_BYTES);
    shake256(Kbar, 32, zc, sizeof(zc));          /* respingere implicita */

    for (i = 0; i < MLKEM_CT_BYTES; i++)
        diff |= (unsigned)(ct[i] ^ ct2[i]);      /* comparatie pe toata lungimea */
    for (i = 0; i < 32; i++)
        K[i] = diff ? Kbar[i] : g[i];
}

/* ------------------------------------------------------------------ */
/* Hibrid                                                               */
/* ------------------------------------------------------------------ */
void HYB_combine(uint8_t K[32], const uint8_t ss_M[32], const uint8_t ss_X[32],
                 const uint8_t ct_X[32], const uint8_t pk_X[32])
{
    keccak_ctx c;
    sha3_256_init(&c);
    keccak_absorb(&c, ss_M, 32);
    keccak_absorb(&c, ss_X, 32);
    keccak_absorb(&c, ct_X, 32);
    keccak_absorb(&c, pk_X, 32);
    keccak_absorb(&c, (const uint8_t *)LBL_HYBRID, strlen(LBL_HYBRID));
    keccak_squeeze(&c, K, 32);
}

int HYB_run(const char *password, hyb_result *r)
{
    drbg_ctx g;
    uint8_t d[32], z[32], m[32], sk_B[32], sk_A[32];
    uint8_t dk[MLKEM_DK_BYTES];
    uint8_t ssM2[32], ssX2[32], K2[32];

    drbg_init(&g, LBL_HYB, password);
    drbg_bytes(&g, d, 32);
    drbg_bytes(&g, z, 32);
    drbg_bytes(&g, m, 32);
    drbg_bytes(&g, sk_B, 32);
    drbg_bytes(&g, sk_A, 32);

    MLKEM_keygen(d, z, r->ek, dk);
    x25519_base(r->pk_B, sk_B);
    MLKEM_encaps(r->ek, m, r->ss_M, r->ct);
    x25519_base(r->pk_A, sk_A);                  /* ct_X: cheia efemera a lui Alice */
    x25519(r->ss_X, sk_A, r->pk_B);

    MLKEM_decaps(dk, r->ct, ssM2);
    x25519(ssX2, sk_B, r->pk_A);

    HYB_combine(r->K, r->ss_M, r->ss_X, r->pk_A, r->pk_B);
    HYB_combine(K2, ssM2, ssX2, r->pk_A, r->pk_B);
    if (memcmp(r->K, K2, 32) != 0 || memcmp(r->ss_M, ssM2, 32) != 0 ||
        memcmp(r->ss_X, ssX2, 32) != 0)
        return -1;
    return 0;
}
