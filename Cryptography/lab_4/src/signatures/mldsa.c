/* mldsa.c - ML-DSA-44 conform FIPS 204 (versiunea finala, august 2024).
 * Parametri: q = 8380417, k = l = 4, eta = 2, tau = 39, beta = 78,
 * gamma1 = 2^17, gamma2 = (q-1)/88 = 95232, omega = 80, d = 13, |c~| = 32 B.
 * Coeficientii "in domeniul q" sunt pastrati in [0, q); y, z, s1, s2, t0 sunt
 * pastrati cu semn (reprezentare centrata). */
#include <string.h>
#include "mldsa.h"
#include "keccak.h"

#define QQ   MLDSA_Q
#define KK   MLDSA_K
#define LL   MLDSA_L
#define G1   MLDSA_GAMMA1
#define G2   MLDSA_GAMMA2
#define BETA MLDSA_BETA
#define OMEGA MLDSA_OMEGA

/* ------------------------------------------------------------------ */
/* Aritmetica modulara                                                  */
/* ------------------------------------------------------------------ */
static int32_t modq(int64_t a)
{
    int64_t r = a % QQ;
    if (r < 0) r += QQ;
    return (int32_t)r;
}

static int32_t mulq(int32_t a, int32_t b)
{
    return modq((int64_t)a * b);
}

static int32_t to_q(int32_t x)
{
    return x < 0 ? x + QQ : x;
}

static int32_t centered(int32_t x)            /* x in [0,q) -> (-q/2, q/2] */
{
    return x > QQ / 2 ? x - QQ : x;
}

static int32_t iabs(int32_t x)
{
    return x < 0 ? -x : x;
}

/* NTT (Alg. 41) */
void dsa_ntt(int32_t w[256])
{
    unsigned m = 0, len, start, j;
    for (len = 128; len >= 1; len >>= 1) {
        for (start = 0; start < 256; start += 2 * len) {
            int32_t z;
            m++;
            z = MLDSA_ZETAS[m];
            for (j = start; j < start + len; j++) {
                int32_t t = mulq(z, w[j + len]);
                w[j + len] = modq((int64_t)w[j] - t);
                w[j] = modq((int64_t)w[j] + t);
            }
        }
    }
}

/* NTT^-1 (Alg. 42) */
void dsa_invntt(int32_t w[256])
{
    unsigned m = 256, len, start, j;
    for (len = 1; len < 256; len <<= 1) {
        for (start = 0; start < 256; start += 2 * len) {
            int32_t z;
            m--;
            z = modq(-(int64_t)MLDSA_ZETAS[m]);
            for (j = start; j < start + len; j++) {
                int32_t t = w[j];
                w[j] = modq((int64_t)t + w[j + len]);
                w[j + len] = mulq(z, modq((int64_t)t - w[j + len]));
            }
        }
    }
    for (j = 0; j < 256; j++)                 /* 256^-1 mod q = 8347681 */
        w[j] = mulq(w[j], 8347681);
}

static void pmul(int32_t r[256], const int32_t a[256], const int32_t b[256])
{
    unsigned i;
    for (i = 0; i < 256; i++)
        r[i] = mulq(a[i], b[i]);
}

/* out[r] = sum_s A[r][s] o v[s]  (domeniul NTT) */
static void mat_vec(int32_t out[KK][256], int32_t A[KK][LL][256], int32_t v[LL][256])
{
    int r, s;
    unsigned i;
    for (r = 0; r < KK; r++) {
        for (i = 0; i < 256; i++) out[r][i] = 0;
        for (s = 0; s < LL; s++)
            for (i = 0; i < 256; i++)
                out[r][i] = modq((int64_t)out[r][i] + mulq(A[r][s][i], v[s][i]));
    }
}

/* ------------------------------------------------------------------ */
/* Impachetare pe biti (little-endian, ca in FIPS 204)                   */
/* ------------------------------------------------------------------ */
static void pack_bits(uint8_t *out, const uint32_t *v, unsigned n, unsigned bits)
{
    unsigned i, b;
    memset(out, 0, (n * bits + 7) / 8);
    for (i = 0; i < n; i++)
        for (b = 0; b < bits; b++) {
            unsigned pos = i * bits + b;
            out[pos >> 3] |= (uint8_t)(((v[i] >> b) & 1u) << (pos & 7u));
        }
}

static void unpack_bits(const uint8_t *in, uint32_t *v, unsigned n, unsigned bits)
{
    unsigned i, b;
    for (i = 0; i < n; i++) {
        uint32_t x = 0;
        for (b = 0; b < bits; b++) {
            unsigned pos = i * bits + b;
            x |= (uint32_t)((in[pos >> 3] >> (pos & 7u)) & 1u) << b;
        }
        v[i] = x;
    }
}

/* ------------------------------------------------------------------ */
/* Esantionare                                                          */
/* ------------------------------------------------------------------ */
/* ExpandA (Alg. 32): A[r][s] = RejNTTPoly(rho || s || r) - deja in domeniul NTT */
static void expand_a(int32_t A[KK][LL][256], const uint8_t rho[32])
{
    int r, s;
    for (r = 0; r < KK; r++)
        for (s = 0; s < LL; s++) {
            keccak_ctx x;
            uint8_t b[3], sb = (uint8_t)s, rb = (uint8_t)r;
            unsigned n = 0;
            shake128_init(&x);
            keccak_absorb(&x, rho, 32);
            keccak_absorb(&x, &sb, 1);
            keccak_absorb(&x, &rb, 1);
            while (n < 256) {
                int32_t z;
                keccak_squeeze(&x, b, 3);
                z = (int32_t)b[0] | ((int32_t)b[1] << 8) | ((int32_t)(b[2] & 0x7F) << 16);
                if (z < QQ)
                    A[r][s][n++] = z;
            }
        }
}

/* RejBoundedPoly pentru eta = 2 (Alg. 33), indexul pe 2 octeti little-endian */
static void rej_bounded(int32_t a[256], const uint8_t rhop[64], unsigned idx)
{
    keccak_ctx x;
    uint8_t ib[2], z;
    unsigned n = 0;
    ib[0] = (uint8_t)(idx & 0xFF);
    ib[1] = (uint8_t)(idx >> 8);
    shake256_init(&x);
    keccak_absorb(&x, rhop, 64);
    keccak_absorb(&x, ib, 2);
    while (n < 256) {
        unsigned z0, z1;
        keccak_squeeze(&x, &z, 1);
        z0 = z & 15u;
        z1 = z >> 4;
        if (z0 < 15)
            a[n++] = 2 - (int32_t)(z0 % 5);
        if (z1 < 15 && n < 256)
            a[n++] = 2 - (int32_t)(z1 % 5);
    }
}

/* ExpandMask (Alg. 34), gamma1 = 2^17 -> 18 biti / coeficient */
static void expand_mask(int32_t y[256], const uint8_t rho2[64], unsigned kappa)
{
    uint8_t in[66], buf[576];
    uint32_t v[256];
    unsigned i;
    memcpy(in, rho2, 64);
    in[64] = (uint8_t)(kappa & 0xFF);
    in[65] = (uint8_t)(kappa >> 8);
    shake256(buf, sizeof(buf), in, 66);
    unpack_bits(buf, v, 256, 18);
    for (i = 0; i < 256; i++)
        y[i] = G1 - (int32_t)v[i];
}

/* SampleInBall (Alg. 29), tau = 39 */
static void sample_in_ball(int32_t c[256], const uint8_t ctil[MLDSA_CT_BYTES])
{
    keccak_ctx x;
    uint8_t s[8], j;
    uint64_t signs = 0;
    unsigned i;
    int k;
    shake256_init(&x);
    keccak_absorb(&x, ctil, MLDSA_CT_BYTES);
    keccak_squeeze(&x, s, 8);
    for (k = 7; k >= 0; k--)
        signs = (signs << 8) | s[k];
    for (i = 0; i < 256; i++) c[i] = 0;
    for (i = 256 - MLDSA_TAU; i < 256; i++) {
        do {
            keccak_squeeze(&x, &j, 1);
        } while (j > i);
        c[i] = c[j];
        c[j] = (signs & 1u) ? -1 : 1;
        signs >>= 1;
    }
}

/* ------------------------------------------------------------------ */
/* Decompose / HighBits / LowBits / hints (Alg. 36-40)                   */
/* ------------------------------------------------------------------ */
static void decompose(int32_t r, int32_t *r1, int32_t *r0)
{
    int32_t a = 2 * G2;                       /* 190464 */
    int32_t rp = r % QQ;
    int32_t rr = rp % a;
    if (rr > a / 2) rr -= a;                  /* mod+- (2*gamma2) */
    if (rp - rr == QQ - 1) {
        *r1 = 0;
        rr -= 1;
    } else {
        *r1 = (rp - rr) / a;
    }
    *r0 = rr;
}

static int32_t high_bits(int32_t r)
{
    int32_t r1, r0;
    decompose(r, &r1, &r0);
    return r1;
}

static int32_t use_hint(int h, int32_t r)
{
    int32_t m = (QQ - 1) / (2 * G2);          /* 44 */
    int32_t r1, r0;
    decompose(r, &r1, &r0);
    if (h) {
        if (r0 > 0) return (r1 + 1) % m;
        return (r1 - 1 + m) % m;
    }
    return r1;
}

/* w1Encode: SimpleBitPack(w1, 43) = 6 biti / coeficient, 192 B / polinom */
static void w1_encode(uint8_t out[KK * 192], int32_t w1[KK][256])
{
    uint32_t v[256];
    int r;
    unsigned i;
    for (r = 0; r < KK; r++) {
        for (i = 0; i < 256; i++) v[i] = (uint32_t)w1[r][i];
        pack_bits(out + 192 * r, v, 256, 6);
    }
}

/* ------------------------------------------------------------------ */
/* KeyGen (Alg. 6 / 1)                                                  */
/* ------------------------------------------------------------------ */
void MLDSA_keygen(const uint8_t xi[32], uint8_t pk[MLDSA_PK_BYTES], mldsa_sk *sk)
{
    uint8_t in[34], h[128], rhop[64];
    int32_t A[KK][LL][256], s1h[LL][256], t[KK][256];
    uint32_t v[256];
    int r, s;
    unsigned i;

    memcpy(in, xi, 32);
    in[32] = KK;
    in[33] = LL;
    shake256(h, 128, in, 34);                 /* (rho, rho', K) */
    memcpy(sk->rho, h, 32);
    memcpy(rhop, h + 32, 64);
    memcpy(sk->Kseed, h + 96, 32);

    expand_a(A, sk->rho);
    for (s = 0; s < LL; s++) rej_bounded(sk->s1[s], rhop, (unsigned)s);
    for (r = 0; r < KK; r++) rej_bounded(sk->s2[r], rhop, (unsigned)(r + LL));

    for (s = 0; s < LL; s++) {
        for (i = 0; i < 256; i++) s1h[s][i] = to_q(sk->s1[s][i]);
        dsa_ntt(s1h[s]);
    }
    mat_vec(t, A, s1h);

    memcpy(pk, sk->rho, 32);
    for (r = 0; r < KK; r++) {
        dsa_invntt(t[r]);
        for (i = 0; i < 256; i++) {
            int32_t rp = modq((int64_t)t[r][i] + sk->s2[r][i]);   /* t = A*s1 + s2 */
            int32_t r0 = rp & 8191;                                /* Power2Round, d = 13 */
            if (r0 > 4096) r0 -= 8192;
            sk->t0[r][i] = r0;
            v[i] = (uint32_t)((rp - r0) >> MLDSA_D);              /* t1 pe 10 biti */
        }
        pack_bits(pk + 32 + 320 * r, v, 256, 10);
    }
    shake256(sk->tr, 64, pk, MLDSA_PK_BYTES);                      /* tr = H(pk, 64) */
}

/* ------------------------------------------------------------------ */
/* Sign (Alg. 7 / 2) - "pure", context vid, M' = 0x00 || 0x00 || M      */
/* ------------------------------------------------------------------ */
void MLDSA_sign(const mldsa_sk *sk, const uint8_t *M, size_t mlen, const uint8_t rnd[32],
                uint8_t sig[MLDSA_SIG_BYTES], unsigned *iters)
{
    static int32_t A[KK][LL][256];
    static int32_t s1h[LL][256], s2h[KK][256], t0h[KK][256];
    static int32_t y[LL][256], yh[LL][256], w[KK][256], w1[KK][256];
    static int32_t z[LL][256], cs1[LL][256], cs2[KK][256], ct0[KK][256];
    static int32_t c[256], ch[256];
    static int hint[KK][256];
    uint8_t mu[64], rho2[64], w1b[KK * 192], ctil[MLDSA_CT_BYTES], zero2[2] = { 0, 0 };
    uint32_t v[256];
    keccak_ctx x;
    unsigned kappa = 0, i;
    int r, s;

    *iters = 0;
    expand_a(A, sk->rho);
    for (s = 0; s < LL; s++) {
        for (i = 0; i < 256; i++) s1h[s][i] = to_q(sk->s1[s][i]);
        dsa_ntt(s1h[s]);
    }
    for (r = 0; r < KK; r++) {
        for (i = 0; i < 256; i++) {
            s2h[r][i] = to_q(sk->s2[r][i]);
            t0h[r][i] = to_q(sk->t0[r][i]);
        }
        dsa_ntt(s2h[r]);
        dsa_ntt(t0h[r]);
    }

    /* mu = H(tr || 0x00 || 0x00 || M, 64) */
    shake256_init(&x);
    keccak_absorb(&x, sk->tr, 64);
    keccak_absorb(&x, zero2, 2);
    keccak_absorb(&x, M, mlen);
    keccak_squeeze(&x, mu, 64);

    /* rho'' = H(K || rnd || mu, 64) */
    shake256_init(&x);
    keccak_absorb(&x, sk->Kseed, 32);
    keccak_absorb(&x, rnd, 32);
    keccak_absorb(&x, mu, 64);
    keccak_squeeze(&x, rho2, 64);

    for (;;) {
        int reject = 0, cnt = 0;
        (*iters)++;

        for (r = 0; r < LL; r++)
            expand_mask(y[r], rho2, kappa + (unsigned)r);
        kappa += LL;

        for (s = 0; s < LL; s++) {
            for (i = 0; i < 256; i++) yh[s][i] = to_q(y[s][i]);
            dsa_ntt(yh[s]);
        }
        mat_vec(w, A, yh);
        for (r = 0; r < KK; r++) {
            dsa_invntt(w[r]);
            for (i = 0; i < 256; i++) w1[r][i] = high_bits(w[r][i]);
        }
        w1_encode(w1b, w1);

        shake256_init(&x);
        keccak_absorb(&x, mu, 64);
        keccak_absorb(&x, w1b, sizeof(w1b));
        keccak_squeeze(&x, ctil, MLDSA_CT_BYTES);

        sample_in_ball(c, ctil);
        for (i = 0; i < 256; i++) ch[i] = to_q(c[i]);
        dsa_ntt(ch);

        for (s = 0; s < LL; s++) {
            pmul(cs1[s], ch, s1h[s]);
            dsa_invntt(cs1[s]);
        }
        for (r = 0; r < KK; r++) {
            pmul(cs2[r], ch, s2h[r]);
            dsa_invntt(cs2[r]);
        }

        /* z = y + c*s1 ; verificare ||z||inf si ||r0||inf */
        for (s = 0; s < LL; s++)
            for (i = 0; i < 256; i++) {
                z[s][i] = centered(modq((int64_t)y[s][i] + cs1[s][i]));
                if (iabs(z[s][i]) >= G1 - BETA) reject = 1;
            }
        for (r = 0; r < KK; r++)
            for (i = 0; i < 256; i++) {
                int32_t r1, r0;
                decompose(modq((int64_t)w[r][i] - cs2[r][i]), &r1, &r0);
                if (iabs(r0) >= G2 - BETA) reject = 1;
            }
        if (reject) continue;

        /* h = MakeHint(-c*t0, w - c*s2 + c*t0) */
        for (r = 0; r < KK; r++) {
            pmul(ct0[r], ch, t0h[r]);
            dsa_invntt(ct0[r]);
            for (i = 0; i < 256; i++) {
                int32_t rr = modq((int64_t)w[r][i] - cs2[r][i] + ct0[r][i]);
                int32_t zz = modq(-(int64_t)ct0[r][i]);
                if (iabs(centered(ct0[r][i])) >= G2) reject = 1;
                hint[r][i] = high_bits(rr) != high_bits(modq((int64_t)rr + zz));
                cnt += hint[r][i];
            }
        }
        if (reject || cnt > OMEGA) continue;
        break;
    }

    /* sigEncode: c~ || BitPack(z, gamma1-1, gamma1) || HintBitPack(h) */
    memcpy(sig, ctil, MLDSA_CT_BYTES);
    for (s = 0; s < LL; s++) {
        for (i = 0; i < 256; i++) v[i] = (uint32_t)(G1 - z[s][i]);
        pack_bits(sig + MLDSA_CT_BYTES + 576 * s, v, 256, 18);
    }
    {
        uint8_t *hb = sig + MLDSA_CT_BYTES + 576 * LL;
        unsigned index = 0, j;
        memset(hb, 0, OMEGA + KK);
        for (r = 0; r < KK; r++) {
            for (j = 0; j < 256; j++)
                if (hint[r][j])
                    hb[index++] = (uint8_t)j;
            hb[OMEGA + r] = (uint8_t)index;
        }
    }
}

/* ------------------------------------------------------------------ */
/* Verify (Alg. 8 / 3)                                                  */
/* ------------------------------------------------------------------ */
int MLDSA_verify(const uint8_t pk[MLDSA_PK_BYTES], const uint8_t *M, size_t mlen,
                 const uint8_t sig[MLDSA_SIG_BYTES])
{
    static int32_t A[KK][LL][256];
    static int32_t zh[LL][256], t1[KK][256], acc[KK][256], w1[KK][256];
    static int32_t c[256], ch[256], tmp[256];
    static int hint[KK][256];
    uint8_t tr[64], mu[64], w1b[KK * 192], ctil2[MLDSA_CT_BYTES], zero2[2] = { 0, 0 };
    const uint8_t *ctil = sig;
    const uint8_t *hb = sig + MLDSA_CT_BYTES + 576 * LL;
    uint32_t v[256];
    keccak_ctx x;
    unsigned i, index, first;
    int r, s;

    /* z */
    for (s = 0; s < LL; s++) {
        unpack_bits(sig + MLDSA_CT_BYTES + 576 * s, v, 256, 18);
        for (i = 0; i < 256; i++) {
            int32_t zc = G1 - (int32_t)v[i];
            if (iabs(zc) >= G1 - BETA)
                return 0;
            zh[s][i] = to_q(zc);
        }
        dsa_ntt(zh[s]);
    }

    /* HintBitUnpack (Alg. 21) */
    memset(hint, 0, sizeof(hint));
    index = 0;
    for (r = 0; r < KK; r++) {
        if (hb[OMEGA + r] < index || hb[OMEGA + r] > OMEGA)
            return 0;
        first = index;
        while (index < hb[OMEGA + r]) {
            if (index > first && hb[index - 1] >= hb[index])
                return 0;
            hint[r][hb[index]] = 1;
            index++;
        }
    }
    for (i = index; i < OMEGA; i++)
        if (hb[i] != 0)
            return 0;

    /* t1 din pk */
    for (r = 0; r < KK; r++) {
        unpack_bits(pk + 32 + 320 * r, v, 256, 10);
        for (i = 0; i < 256; i++) t1[r][i] = (int32_t)v[i];
    }

    expand_a(A, pk);
    shake256(tr, 64, pk, MLDSA_PK_BYTES);
    shake256_init(&x);
    keccak_absorb(&x, tr, 64);
    keccak_absorb(&x, zero2, 2);
    keccak_absorb(&x, M, mlen);
    keccak_squeeze(&x, mu, 64);

    sample_in_ball(c, ctil);
    for (i = 0; i < 256; i++) ch[i] = to_q(c[i]);
    dsa_ntt(ch);

    /* w' = NTT^-1(A o NTT(z) - NTT(c) o NTT(t1 * 2^d)) ; w1' = UseHint(h, w') */
    mat_vec(acc, A, zh);
    for (r = 0; r < KK; r++) {
        for (i = 0; i < 256; i++) tmp[i] = modq((int64_t)t1[r][i] * (1 << MLDSA_D));
        dsa_ntt(tmp);
        pmul(tmp, ch, tmp);
        for (i = 0; i < 256; i++) acc[r][i] = modq((int64_t)acc[r][i] - tmp[i]);
        dsa_invntt(acc[r]);
        for (i = 0; i < 256; i++) w1[r][i] = use_hint(hint[r][i], acc[r][i]);
    }
    w1_encode(w1b, w1);

    shake256_init(&x);
    keccak_absorb(&x, mu, 64);
    keccak_absorb(&x, w1b, sizeof(w1b));
    keccak_squeeze(&x, ctil2, MLDSA_CT_BYTES);

    return memcmp(ctil, ctil2, MLDSA_CT_BYTES) == 0;
}
