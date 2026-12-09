/* slhdsa.c - SLH-DSA-SHAKE-128f conform FIPS 205 (versiunea finala).
 * n = 16, h = 66, d = 22, h' = 3, a = 6, k = 33, w = 16, m = 34.
 * F, H, T_l, PRF = SHAKE256(PK.seed || ADRS(32 B) || ...); */
#include <string.h>
#include "slhdsa.h"
#include "keccak.h"
#include "common.h"

#define N   SLH_N
#define LEN SLH_LEN

/* tipurile de adrese */
#define ADRS_WOTS_HASH  0u
#define ADRS_WOTS_PK    1u
#define ADRS_TREE       2u
#define ADRS_FORS_TREE  3u
#define ADRS_FORS_ROOTS 4u
#define ADRS_WOTS_PRF   5u
#define ADRS_FORS_PRF   6u

#define WOTS_SIG_BYTES  (LEN * N)                     /* 560 */
#define XMSS_SIG_BYTES  (WOTS_SIG_BYTES + SLH_HP * N) /* 608 */
#define FORS_SIG_BYTES  (SLH_K * (SLH_A + 1) * N)     /* 3696 */

/* ------------------------------------------------------------------ */
/* ADRS: layer(4) | tree(12) | type(4) | w1(4) | w2(4) | w3(4)           */
/* ------------------------------------------------------------------ */
static void adrs_set_layer(uint8_t *a, uint32_t l)      { put_be32(a, l); }
static void adrs_set_tree(uint8_t *a, uint64_t t)       { put_be32(a + 4, 0); put_be64(a + 8, t); }
static void adrs_set_type(uint8_t *a, uint32_t t)       { put_be32(a + 16, t); memset(a + 20, 0, 12); }
static void adrs_set_keypair(uint8_t *a, uint32_t v)    { put_be32(a + 20, v); }
static void adrs_set_chain(uint8_t *a, uint32_t v)      { put_be32(a + 24, v); }   /* si tree height */
static void adrs_set_hash(uint8_t *a, uint32_t v)       { put_be32(a + 28, v); }   /* si tree index  */
static uint32_t adrs_get_keypair(const uint8_t *a)      { return get_be32(a + 20); }
static uint32_t adrs_get_index(const uint8_t *a)        { return get_be32(a + 28); }

/* ------------------------------------------------------------------ */
/* Functii hash                                                         */
/* ------------------------------------------------------------------ */
/* F (in = 16 B), H (in = 32 B), T_l (in = l*16 B) */
static void thash(uint8_t out[N], const uint8_t pk_seed[N], const uint8_t adrs[32],
                  const uint8_t *in, size_t inlen)
{
    keccak_ctx c;
    shake256_init(&c);
    keccak_absorb(&c, pk_seed, N);
    keccak_absorb(&c, adrs, 32);
    keccak_absorb(&c, in, inlen);
    keccak_squeeze(&c, out, N);
}

/* PRF(PK.seed, SK.seed, ADRS) = SHAKE256(PK.seed || ADRS || SK.seed, 16) */
static void prf(uint8_t out[N], const uint8_t pk_seed[N], const uint8_t sk_seed[N],
                const uint8_t adrs[32])
{
    keccak_ctx c;
    shake256_init(&c);
    keccak_absorb(&c, pk_seed, N);
    keccak_absorb(&c, adrs, 32);
    keccak_absorb(&c, sk_seed, N);
    keccak_squeeze(&c, out, N);
}

/* base_2^b (Alg. 4) */
static void base_2b(const uint8_t *X, unsigned b, unsigned out_len, unsigned *out)
{
    unsigned in = 0, bits = 0, o;
    uint32_t total = 0;
    for (o = 0; o < out_len; o++) {
        while (bits < b) {
            total = (total << 8) + X[in++];
            bits += 8;
        }
        bits -= b;
        out[o] = (total >> bits) & ((1u << b) - 1u);
        total &= (1u << bits) - 1u;
    }
}

/* ------------------------------------------------------------------ */
/* WOTS+                                                                */
/* ------------------------------------------------------------------ */
void wots_chain(uint8_t out[N], const uint8_t X[N], unsigned i, unsigned s,
                const uint8_t pk_seed[N], uint8_t adrs[32])
{
    uint8_t tmp[N];
    unsigned j;
    memcpy(tmp, X, N);
    for (j = i; j < i + s; j++) {
        adrs_set_hash(adrs, j);
        thash(tmp, pk_seed, adrs, tmp, N);
    }
    memcpy(out, tmp, N);
}

static void wots_pkgen(uint8_t out[N], const uint8_t sk_seed[N], const uint8_t pk_seed[N],
                       uint8_t adrs[32])
{
    uint8_t skadrs[32], wpk[32], sk[N], tmp[LEN * N];
    unsigned i;
    memcpy(skadrs, adrs, 32);
    adrs_set_type(skadrs, ADRS_WOTS_PRF);
    adrs_set_keypair(skadrs, adrs_get_keypair(adrs));
    for (i = 0; i < LEN; i++) {
        adrs_set_chain(skadrs, i);
        prf(sk, pk_seed, sk_seed, skadrs);
        adrs_set_chain(adrs, i);
        wots_chain(tmp + N * i, sk, 0, SLH_W - 1, pk_seed, adrs);
    }
    memcpy(wpk, adrs, 32);
    adrs_set_type(wpk, ADRS_WOTS_PK);
    adrs_set_keypair(wpk, adrs_get_keypair(adrs));
    thash(out, pk_seed, wpk, tmp, sizeof(tmp));
}

/* mesajul + suma de control in baza 16: 32 + 3 cifre */
static void wots_digits(const uint8_t M[N], unsigned msg[LEN])
{
    unsigned csum = 0, i;
    uint8_t cb[2];
    base_2b(M, SLH_LGW, SLH_LEN1, msg);
    for (i = 0; i < SLH_LEN1; i++)
        csum += (SLH_W - 1) - msg[i];
    csum <<= 4;                                  /* (8 - (len2*lg_w mod 8)) mod 8 = 4 */
    cb[0] = (uint8_t)(csum >> 8);
    cb[1] = (uint8_t)csum;
    base_2b(cb, SLH_LGW, SLH_LEN2, msg + SLH_LEN1);
}

static void wots_sign(uint8_t sig[WOTS_SIG_BYTES], const uint8_t M[N], const uint8_t sk_seed[N],
                      const uint8_t pk_seed[N], uint8_t adrs[32])
{
    uint8_t skadrs[32], sk[N];
    unsigned msg[LEN], i;
    wots_digits(M, msg);
    memcpy(skadrs, adrs, 32);
    adrs_set_type(skadrs, ADRS_WOTS_PRF);
    adrs_set_keypair(skadrs, adrs_get_keypair(adrs));
    for (i = 0; i < LEN; i++) {
        adrs_set_chain(skadrs, i);
        prf(sk, pk_seed, sk_seed, skadrs);
        adrs_set_chain(adrs, i);
        wots_chain(sig + N * i, sk, 0, msg[i], pk_seed, adrs);
    }
}

static void wots_pk_from_sig(uint8_t out[N], const uint8_t sig[WOTS_SIG_BYTES], const uint8_t M[N],
                             const uint8_t pk_seed[N], uint8_t adrs[32])
{
    uint8_t wpk[32], tmp[LEN * N];
    unsigned msg[LEN], i;
    wots_digits(M, msg);
    for (i = 0; i < LEN; i++) {
        adrs_set_chain(adrs, i);
        wots_chain(tmp + N * i, sig + N * i, msg[i], (SLH_W - 1) - msg[i], pk_seed, adrs);
    }
    memcpy(wpk, adrs, 32);
    adrs_set_type(wpk, ADRS_WOTS_PK);
    adrs_set_keypair(wpk, adrs_get_keypair(adrs));
    thash(out, pk_seed, wpk, tmp, sizeof(tmp));
}

/* ------------------------------------------------------------------ */
/* XMSS                                                                 */
/* ------------------------------------------------------------------ */
static void xmss_node(uint8_t out[N], const uint8_t sk_seed[N], unsigned i, unsigned z,
                      const uint8_t pk_seed[N], uint8_t adrs[32])
{
    if (z == 0) {
        adrs_set_type(adrs, ADRS_WOTS_HASH);
        adrs_set_keypair(adrs, i);
        wots_pkgen(out, sk_seed, pk_seed, adrs);
    } else {
        uint8_t lr[2 * N];
        xmss_node(lr, sk_seed, 2 * i, z - 1, pk_seed, adrs);
        xmss_node(lr + N, sk_seed, 2 * i + 1, z - 1, pk_seed, adrs);
        adrs_set_type(adrs, ADRS_TREE);
        adrs_set_chain(adrs, z);                 /* tree height */
        adrs_set_hash(adrs, i);                  /* tree index  */
        thash(out, pk_seed, adrs, lr, sizeof(lr));
    }
}

static void xmss_sign(uint8_t sig[XMSS_SIG_BYTES], const uint8_t M[N], const uint8_t sk_seed[N],
                      unsigned idx, const uint8_t pk_seed[N], uint8_t adrs[32])
{
    unsigned j;
    uint8_t *auth = sig + WOTS_SIG_BYTES;
    for (j = 0; j < SLH_HP; j++) {
        unsigned k = (idx >> j) ^ 1u;
        xmss_node(auth + N * j, sk_seed, k, j, pk_seed, adrs);
    }
    adrs_set_type(adrs, ADRS_WOTS_HASH);
    adrs_set_keypair(adrs, idx);
    wots_sign(sig, M, sk_seed, pk_seed, adrs);
}

static void xmss_pk_from_sig(uint8_t out[N], unsigned idx, const uint8_t sig[XMSS_SIG_BYTES],
                             const uint8_t M[N], const uint8_t pk_seed[N], uint8_t adrs[32])
{
    uint8_t node[N], buf[2 * N];
    const uint8_t *auth = sig + WOTS_SIG_BYTES;
    unsigned k;
    adrs_set_type(adrs, ADRS_WOTS_HASH);
    adrs_set_keypair(adrs, idx);
    wots_pk_from_sig(node, sig, M, pk_seed, adrs);
    adrs_set_type(adrs, ADRS_TREE);
    adrs_set_hash(adrs, idx);
    for (k = 0; k < SLH_HP; k++) {
        adrs_set_chain(adrs, k + 1);
        if (((idx >> k) & 1u) == 0) {
            adrs_set_hash(adrs, adrs_get_index(adrs) / 2);
            memcpy(buf, node, N);
            memcpy(buf + N, auth + N * k, N);
        } else {
            adrs_set_hash(adrs, (adrs_get_index(adrs) - 1) / 2);
            memcpy(buf, auth + N * k, N);
            memcpy(buf + N, node, N);
        }
        thash(node, pk_seed, adrs, buf, sizeof(buf));
    }
    memcpy(out, node, N);
}

/* ------------------------------------------------------------------ */
/* Hipercopacul (HT)                                                    */
/* ------------------------------------------------------------------ */
static void ht_sign(uint8_t *sig_ht, const uint8_t M[N], const uint8_t sk_seed[N],
                    const uint8_t pk_seed[N], uint64_t idx_tree, unsigned idx_leaf)
{
    uint8_t adrs[32], root[N];
    unsigned j;
    memset(adrs, 0, 32);
    adrs_set_tree(adrs, idx_tree);
    xmss_sign(sig_ht, M, sk_seed, idx_leaf, pk_seed, adrs);
    xmss_pk_from_sig(root, idx_leaf, sig_ht, M, pk_seed, adrs);
    for (j = 1; j < SLH_D; j++) {
        idx_leaf = (unsigned)(idx_tree & ((1u << SLH_HP) - 1u));
        idx_tree >>= SLH_HP;
        adrs_set_layer(adrs, j);
        adrs_set_tree(adrs, idx_tree);
        xmss_sign(sig_ht + XMSS_SIG_BYTES * j, root, sk_seed, idx_leaf, pk_seed, adrs);
        if (j < SLH_D - 1)
            xmss_pk_from_sig(root, idx_leaf, sig_ht + XMSS_SIG_BYTES * j, root, pk_seed, adrs);
    }
}

static int ht_verify(const uint8_t M[N], const uint8_t *sig_ht, const uint8_t pk_seed[N],
                     uint64_t idx_tree, unsigned idx_leaf, const uint8_t pk_root[N])
{
    uint8_t adrs[32], node[N];
    unsigned j;
    memset(adrs, 0, 32);
    adrs_set_tree(adrs, idx_tree);
    xmss_pk_from_sig(node, idx_leaf, sig_ht, M, pk_seed, adrs);
    for (j = 1; j < SLH_D; j++) {
        idx_leaf = (unsigned)(idx_tree & ((1u << SLH_HP) - 1u));
        idx_tree >>= SLH_HP;
        adrs_set_layer(adrs, j);
        adrs_set_tree(adrs, idx_tree);
        xmss_pk_from_sig(node, idx_leaf, sig_ht + XMSS_SIG_BYTES * j, node, pk_seed, adrs);
    }
    return memcmp(node, pk_root, N) == 0;
}

/* ------------------------------------------------------------------ */
/* FORS                                                                 */
/* ------------------------------------------------------------------ */
static void fors_sk_gen(uint8_t out[N], const uint8_t sk_seed[N], const uint8_t pk_seed[N],
                        const uint8_t adrs[32], uint32_t idx)
{
    uint8_t skadrs[32];
    memcpy(skadrs, adrs, 32);
    adrs_set_type(skadrs, ADRS_FORS_PRF);
    adrs_set_keypair(skadrs, adrs_get_keypair(adrs));
    adrs_set_chain(skadrs, 0);                   /* tree height = 0 */
    adrs_set_hash(skadrs, idx);                  /* tree index      */
    prf(out, pk_seed, sk_seed, skadrs);
}

static void fors_node(uint8_t out[N], const uint8_t sk_seed[N], uint32_t i, unsigned z,
                      const uint8_t pk_seed[N], uint8_t adrs[32])
{
    if (z == 0) {
        uint8_t sk[N];
        fors_sk_gen(sk, sk_seed, pk_seed, adrs, i);
        adrs_set_chain(adrs, 0);
        adrs_set_hash(adrs, i);
        thash(out, pk_seed, adrs, sk, N);
    } else {
        uint8_t lr[2 * N];
        fors_node(lr, sk_seed, 2 * i, z - 1, pk_seed, adrs);
        fors_node(lr + N, sk_seed, 2 * i + 1, z - 1, pk_seed, adrs);
        adrs_set_chain(adrs, z);
        adrs_set_hash(adrs, i);
        thash(out, pk_seed, adrs, lr, sizeof(lr));
    }
}

static void fors_sign(uint8_t sig[FORS_SIG_BYTES], const uint8_t md[25], const uint8_t sk_seed[N],
                      const uint8_t pk_seed[N], uint8_t adrs[32])
{
    unsigned idx[SLH_K], i, j;
    uint8_t *p = sig;
    base_2b(md, SLH_A, SLH_K, idx);
    for (i = 0; i < SLH_K; i++) {
        fors_sk_gen(p, sk_seed, pk_seed, adrs, (uint32_t)((i << SLH_A) + idx[i]));
        p += N;
        for (j = 0; j < SLH_A; j++) {
            unsigned s = (idx[i] >> j) ^ 1u;
            fors_node(p, sk_seed, (uint32_t)((i << (SLH_A - j)) + s), j, pk_seed, adrs);
            p += N;
        }
    }
}

static void fors_pk_from_sig(uint8_t out[N], const uint8_t sig[FORS_SIG_BYTES], const uint8_t md[25],
                             const uint8_t pk_seed[N], uint8_t adrs[32])
{
    unsigned idx[SLH_K], i, j;
    uint8_t roots[SLH_K * N], node[N], buf[2 * N], pkadrs[32];
    const uint8_t *p = sig;
    base_2b(md, SLH_A, SLH_K, idx);
    for (i = 0; i < SLH_K; i++) {
        const uint8_t *skv = p;
        const uint8_t *auth = p + N;
        p += (SLH_A + 1) * N;
        adrs_set_chain(adrs, 0);
        adrs_set_hash(adrs, (uint32_t)((i << SLH_A) + idx[i]));
        thash(node, pk_seed, adrs, skv, N);
        for (j = 0; j < SLH_A; j++) {
            adrs_set_chain(adrs, j + 1);
            if (((idx[i] >> j) & 1u) == 0) {
                adrs_set_hash(adrs, adrs_get_index(adrs) / 2);
                memcpy(buf, node, N);
                memcpy(buf + N, auth + N * j, N);
            } else {
                adrs_set_hash(adrs, (adrs_get_index(adrs) - 1) / 2);
                memcpy(buf, auth + N * j, N);
                memcpy(buf + N, node, N);
            }
            thash(node, pk_seed, adrs, buf, sizeof(buf));
        }
        memcpy(roots + N * i, node, N);
    }
    memcpy(pkadrs, adrs, 32);
    adrs_set_type(pkadrs, ADRS_FORS_ROOTS);
    adrs_set_keypair(pkadrs, adrs_get_keypair(adrs));
    thash(out, pk_seed, pkadrs, roots, sizeof(roots));
}

/* ------------------------------------------------------------------ */
/* KeyGen / Sign / Verify                                               */
/* ------------------------------------------------------------------ */
void SLH_keygen(const uint8_t sk_seed[16], const uint8_t sk_prf[16], const uint8_t pk_seed[16],
                slh_sk *sk, uint8_t pk[32])
{
    uint8_t adrs[32];
    memcpy(sk->sk_seed, sk_seed, N);
    memcpy(sk->sk_prf, sk_prf, N);
    memcpy(sk->pk_seed, pk_seed, N);
    memset(adrs, 0, 32);
    adrs_set_layer(adrs, SLH_D - 1);
    xmss_node(sk->pk_root, sk->sk_seed, 0, SLH_HP, sk->pk_seed, adrs);
    memcpy(pk, sk->pk_seed, N);
    memcpy(pk + N, sk->pk_root, N);
}

/* dig = H_msg(R, PK.seed, PK.root, M') -> md, idx_tree, idx_leaf */
static void split_digest(const uint8_t R[N], const uint8_t pk_seed[N], const uint8_t pk_root[N],
                         const uint8_t *Mp, size_t mplen, uint8_t md[25], uint64_t *idx_tree,
                         unsigned *idx_leaf)
{
    keccak_ctx c;
    uint8_t dig[SLH_M];
    unsigned i;
    uint64_t t = 0;
    shake256_init(&c);
    keccak_absorb(&c, R, N);
    keccak_absorb(&c, pk_seed, N);
    keccak_absorb(&c, pk_root, N);
    keccak_absorb(&c, Mp, mplen);
    keccak_squeeze(&c, dig, SLH_M);
    memcpy(md, dig, 25);
    for (i = 0; i < 8; i++)                      /* toInt: big-endian */
        t = (t << 8) | dig[25 + i];
    *idx_tree = t & (((uint64_t)1 << (SLH_H - SLH_H / SLH_D)) - 1);   /* mod 2^63 */
    *idx_leaf = dig[33] & ((1u << SLH_HP) - 1u);
}

void SLH_sign(const slh_sk *sk, const uint8_t *M, size_t mlen, const uint8_t opt_rand[16],
              uint8_t sig[SLH_SIG_BYTES])
{
    uint8_t *Mp = (uint8_t *)malloc(mlen + 2);
    uint8_t adrs[32], md[25], pkfors[N];
    uint8_t *R = sig;
    uint8_t *sig_fors = sig + N;
    uint8_t *sig_ht = sig + N + FORS_SIG_BYTES;
    uint64_t idx_tree;
    unsigned idx_leaf;
    keccak_ctx c;

    if (Mp == NULL) {
        memset(sig, 0, SLH_SIG_BYTES);
        return;
    }
    Mp[0] = 0x00;                                /* M' = 0x00 || |ctx| = 0x00 || M */
    Mp[1] = 0x00;
    memcpy(Mp + 2, M, mlen);

    /* R = PRF_msg(SK.prf, opt_rand, M') */
    shake256_init(&c);
    keccak_absorb(&c, sk->sk_prf, N);
    keccak_absorb(&c, opt_rand, N);
    keccak_absorb(&c, Mp, mlen + 2);
    keccak_squeeze(&c, R, N);

    split_digest(R, sk->pk_seed, sk->pk_root, Mp, mlen + 2, md, &idx_tree, &idx_leaf);

    memset(adrs, 0, 32);
    adrs_set_tree(adrs, idx_tree);
    adrs_set_type(adrs, ADRS_FORS_TREE);
    adrs_set_keypair(adrs, idx_leaf);
    fors_sign(sig_fors, md, sk->sk_seed, sk->pk_seed, adrs);
    fors_pk_from_sig(pkfors, sig_fors, md, sk->pk_seed, adrs);
    ht_sign(sig_ht, pkfors, sk->sk_seed, sk->pk_seed, idx_tree, idx_leaf);
    free(Mp);
}

int SLH_verify(const uint8_t pk[32], const uint8_t *M, size_t mlen,
               const uint8_t sig[SLH_SIG_BYTES])
{
    const uint8_t *pk_seed = pk, *pk_root = pk + N;
    const uint8_t *R = sig;
    const uint8_t *sig_fors = sig + N;
    const uint8_t *sig_ht = sig + N + FORS_SIG_BYTES;
    uint8_t *Mp = (uint8_t *)malloc(mlen + 2);
    uint8_t adrs[32], md[25], pkfors[N];
    uint64_t idx_tree;
    unsigned idx_leaf;
    int ok;

    if (Mp == NULL)
        return 0;
    Mp[0] = 0x00;
    Mp[1] = 0x00;
    memcpy(Mp + 2, M, mlen);
    split_digest(R, pk_seed, pk_root, Mp, mlen + 2, md, &idx_tree, &idx_leaf);
    free(Mp);

    memset(adrs, 0, 32);
    adrs_set_tree(adrs, idx_tree);
    adrs_set_type(adrs, ADRS_FORS_TREE);
    adrs_set_keypair(adrs, idx_leaf);
    fors_pk_from_sig(pkfors, sig_fors, md, pk_seed, adrs);
    ok = ht_verify(pkfors, sig_ht, pk_seed, idx_tree, idx_leaf, pk_root);
    return ok;
}
