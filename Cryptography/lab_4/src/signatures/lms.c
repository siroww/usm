/* lms.c - LMS-SHAKE (H = 5) + LM-OTS (W = 8) conform RFC 8554 / SP 800-208.
 * H(...) = SHAKE256 cu iesire de 32 B; u32/u16/u8 sunt big-endian. */
#include <string.h>
#include "lms.h"
#include "keccak.h"
#include "common.h"

/* H(I || u32(q) || u16(i) || u8(j) || in)  -  pas de lant / derivarea lui x[i] */
static void h_chain(uint8_t out[32], const uint8_t I[16], uint32_t q, uint16_t i, uint8_t j,
                    const uint8_t in[32])
{
    uint8_t buf[16 + 4 + 2 + 1 + 32];
    memcpy(buf, I, 16);
    put_be32(buf + 16, q);
    put_be16(buf + 20, i);
    buf[22] = j;
    memcpy(buf + 23, in, 32);
    shake256(out, 32, buf, sizeof(buf));
}

/* K = H(I || u32(q) || 0x8080 || y[0] || ... || y[33]) */
static void ots_pk_hash(uint8_t K[32], const uint8_t I[16], uint32_t q, const uint8_t y[LMS_P][32])
{
    keccak_ctx c;
    uint8_t hdr[22];
    int i;
    memcpy(hdr, I, 16);
    put_be32(hdr + 16, q);
    put_be16(hdr + 20, 0x8080);
    shake256_init(&c);
    keccak_absorb(&c, hdr, sizeof(hdr));
    for (i = 0; i < LMS_P; i++)
        keccak_absorb(&c, y[i], 32);
    keccak_squeeze(&c, K, 32);
}

/* LMOTS_pubhash(I, q, SEED) */
static void lmots_pubhash(uint8_t K[32], const uint8_t I[16], uint32_t q, const uint8_t seed[32])
{
    uint8_t y[LMS_P][32], x[32];
    int i, j;
    for (i = 0; i < LMS_P; i++) {
        h_chain(x, I, q, (uint16_t)i, 0xFF, seed);           /* x[i] = H(I||q||i||0xFF||SEED) */
        for (j = 0; j < 255; j++)
            h_chain(x, I, q, (uint16_t)i, (uint8_t)j, x);    /* j = 0 .. 254 */
        memcpy(y[i], x, 32);
    }
    ots_pk_hash(K, I, q, y);
}

/* Q = H(I || u32(q) || 0x8181 || C || M), apoi Q || u16(suma de control) */
static void lms_digits(uint8_t Q[LMS_P], const uint8_t I[16], uint32_t q, const uint8_t C[32],
                       const uint8_t *M, size_t mlen)
{
    keccak_ctx c;
    uint8_t hdr[22];
    unsigned sum = 0, i;
    memcpy(hdr, I, 16);
    put_be32(hdr + 16, q);
    put_be16(hdr + 20, 0x8181);
    shake256_init(&c);
    keccak_absorb(&c, hdr, sizeof(hdr));
    keccak_absorb(&c, C, 32);
    keccak_absorb(&c, M, mlen);
    keccak_squeeze(&c, Q, 32);
    for (i = 0; i < 32; i++)
        sum += 255u - Q[i];                      /* w = 8: deplasare 0 */
    put_be16(Q + 32, (uint16_t)sum);
}

/* nod intern: H(I || u32(r) || 0x8383 || left || right) */
static void node_hash(uint8_t out[32], const uint8_t I[16], uint32_t r, const uint8_t l[32],
                      const uint8_t rt[32])
{
    uint8_t buf[16 + 4 + 2 + 64];
    memcpy(buf, I, 16);
    put_be32(buf + 16, r);
    put_be16(buf + 20, 0x8383);
    memcpy(buf + 22, l, 32);
    memcpy(buf + 54, rt, 32);
    shake256(out, 32, buf, sizeof(buf));
}

/* frunza: H(I || u32(r) || 0x8282 || K) */
static void leaf_hash(uint8_t out[32], const uint8_t I[16], uint32_t r, const uint8_t K[32])
{
    uint8_t buf[16 + 4 + 2 + 32];
    memcpy(buf, I, 16);
    put_be32(buf + 16, r);
    put_be16(buf + 20, 0x8282);
    memcpy(buf + 22, K, 32);
    shake256(out, 32, buf, sizeof(buf));
}

void LMS_keygen(lms_key *k, const uint8_t I[16], const uint8_t seed[32])
{
    uint8_t K[32];
    uint32_t q, r;
    memcpy(k->I, I, 16);
    memcpy(k->seed, seed, 32);
    k->q = 0;
    memset(k->T, 0, sizeof(k->T));
    for (q = 0; q < LMS_LEAVES; q++) {
        lmots_pubhash(K, I, q, seed);
        leaf_hash(k->T[LMS_LEAVES + q], I, LMS_LEAVES + q, K);
    }
    for (r = LMS_LEAVES - 1; r >= 1; r--)
        node_hash(k->T[r], I, r, k->T[2 * r], k->T[2 * r + 1]);
}

void LMS_pubkey(const lms_key *k, uint8_t pk[LMS_PK_BYTES])
{
    put_be32(pk, LMS_TYPE_SHAKE_N32_H5);
    put_be32(pk + 4, LMOTS_TYPE_SHAKE_N32_W8);
    memcpy(pk + 8, k->I, 16);
    memcpy(pk + 24, k->T[1], 32);
}

int LMS_sign(lms_key *k, const uint8_t *M, size_t mlen, const uint8_t C[32],
             uint8_t sig[LMS_SIG_BYTES])
{
    uint8_t Q[LMS_P], x[32];
    uint32_t q = k->q, node;
    uint8_t *p = sig;
    unsigned i, j;

    if (q >= LMS_LEAVES)
        return -1;
    lms_digits(Q, k->I, q, C, M, mlen);

    put_be32(p, q);                  p += 4;
    put_be32(p, LMOTS_TYPE_SHAKE_N32_W8); p += 4;
    memcpy(p, C, 32);                p += 32;
    for (i = 0; i < LMS_P; i++) {
        h_chain(x, k->I, q, (uint16_t)i, 0xFF, k->seed);
        for (j = 0; j < Q[i]; j++)               /* Q[i] pasi de lant */
            h_chain(x, k->I, q, (uint16_t)i, (uint8_t)j, x);
        memcpy(p, x, 32);
        p += 32;
    }
    put_be32(p, LMS_TYPE_SHAKE_N32_H5); p += 4;
    node = LMS_LEAVES + q;
    for (i = 0; i < LMS_HEIGHT; i++) {
        memcpy(p, k->T[node ^ 1u], 32);          /* fratele nodului */
        p += 32;
        node >>= 1;
    }
    k->q = q + 1;                                /* starea creste dupa fiecare semnare */
    return 0;
}

int LMS_verify(const uint8_t pk[LMS_PK_BYTES], const uint8_t *M, size_t mlen,
               const uint8_t sig[LMS_SIG_BYTES])
{
    const uint8_t *I = pk + 8, *T1 = pk + 24;
    const uint8_t *C = sig + 8, *y = sig + 40, *path = sig + 40 + 32 * LMS_P + 4;
    uint32_t q = get_be32(sig), node;
    uint8_t Q[LMS_P], z[LMS_P][32], Kc[32], tmp[32];
    unsigned i, j;

    if (get_be32(pk) != LMS_TYPE_SHAKE_N32_H5 || get_be32(pk + 4) != LMOTS_TYPE_SHAKE_N32_W8)
        return 0;
    if (q >= LMS_LEAVES || get_be32(sig + 4) != LMOTS_TYPE_SHAKE_N32_W8)
        return 0;
    if (get_be32(sig + 40 + 32 * LMS_P) != LMS_TYPE_SHAKE_N32_H5)
        return 0;

    lms_digits(Q, I, q, C, M, mlen);
    for (i = 0; i < LMS_P; i++) {
        memcpy(z[i], y + 32 * i, 32);
        for (j = Q[i]; j < 255; j++)             /* 255 - Q[i] pasi ramasi */
            h_chain(z[i], I, q, (uint16_t)i, (uint8_t)j, z[i]);
    }
    ots_pk_hash(Kc, I, q, z);

    node = LMS_LEAVES + q;
    leaf_hash(tmp, I, node, Kc);
    for (i = 0; i < LMS_HEIGHT; i++) {
        if (node & 1u)
            node_hash(tmp, I, node >> 1, path + 32 * i, tmp);
        else
            node_hash(tmp, I, node >> 1, tmp, path + 32 * i);
        node >>= 1;
    }
    return memcmp(tmp, T1, 32) == 0;
}
