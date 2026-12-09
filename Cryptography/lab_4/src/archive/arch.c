/* arch.c - arbore Merkle peste textul criptat (fara eticheta):
 *   frunza i  = SHA3-256(0x00 || u32_BE(i) || bloc_i)
 *   frunza de umplere = 32 x 0x00 (se adauga ca atare, nu se hash-uieste)
 *   nod intern = SHA3-256(0x01 || stanga || dreapta) */
#include <string.h>
#include "arch.h"
#include "keccak.h"
#include "common.h"

static void leaf_hash(uint8_t out[32], unsigned i, const uint8_t *block, size_t blen)
{
    keccak_ctx c;
    uint8_t hdr[5];
    hdr[0] = 0x00;
    put_be32(hdr + 1, (uint32_t)i);
    sha3_256_init(&c);
    keccak_absorb(&c, hdr, sizeof(hdr));
    keccak_absorb(&c, block, blen);
    keccak_squeeze(&c, out, 32);
}

static void node_hash(uint8_t out[32], const uint8_t l[32], const uint8_t r[32])
{
    uint8_t buf[65];
    buf[0] = 0x01;
    memcpy(buf + 1, l, 32);
    memcpy(buf + 33, r, 32);
    sha3_256(out, buf, sizeof(buf));
}

int ARCH_build(const uint8_t *data, size_t len, uint8_t T[16][32])
{
    size_t nb = (len + ARCH_BLOCK - 1) / ARCH_BLOCK, i;
    int r;
    if (nb > ARCH_LEAVES)
        return -1;
    memset(T, 0, 16 * 32);
    for (i = 0; i < nb; i++) {
        size_t off = i * ARCH_BLOCK;
        size_t bl = (len - off < ARCH_BLOCK) ? (len - off) : ARCH_BLOCK;
        leaf_hash(T[ARCH_LEAVES + i], (unsigned)i, data + off, bl);
    }
    /* i = nb .. 7 raman 32 x 0x00 (memset) */
    for (r = ARCH_LEAVES - 1; r >= 1; r--)
        node_hash(T[r], T[2 * r], T[2 * r + 1]);
    return (int)nb;
}

void ARCH_path(uint8_t T[16][32], unsigned i, uint8_t path[ARCH_DEPTH][32])
{
    memcpy(path[0], T[(ARCH_LEAVES + i) ^ 1u], 32);
    memcpy(path[1], T[((ARCH_LEAVES + i) >> 1) ^ 1u], 32);
    memcpy(path[2], T[((ARCH_LEAVES + i) >> 2) ^ 1u], 32);
}

int ARCH_check(const uint8_t root[32], uint8_t path[ARCH_DEPTH][32], unsigned i,
               const uint8_t *block, size_t blen)
{
    uint8_t cur[32];
    unsigned nod = ARCH_LEAVES + i, j;
    leaf_hash(cur, i, block, blen);
    for (j = 0; j < ARCH_DEPTH; j++) {
        if (nod & 1u)
            node_hash(cur, path[j], cur);        /* nodul curent este copil drept */
        else
            node_hash(cur, cur, path[j]);
        nod >>= 1;
    }
    return memcmp(cur, root, 32) == 0;
}
