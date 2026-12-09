/* vars.c - constante si tabele utilizate frecvent */
#include "vars.h"
#include "common.h"

/* Constantele de runda ale Keccak-f[1600] (iota) */
const uint64_t KECCAK_RC[24] = {
    0x0000000000000001ULL, 0x0000000000008082ULL, 0x800000000000808aULL,
    0x8000000080008000ULL, 0x000000000000808bULL, 0x0000000080000001ULL,
    0x8000000080008081ULL, 0x8000000000008009ULL, 0x000000000000008aULL,
    0x0000000000000088ULL, 0x0000000080008009ULL, 0x000000008000000aULL,
    0x000000008000808bULL, 0x800000000000008bULL, 0x8000000000008089ULL,
    0x8000000000008003ULL, 0x8000000000008002ULL, 0x8000000000000080ULL,
    0x000000000000800aULL, 0x800000008000000aULL, 0x8000000080008081ULL,
    0x8000000000008080ULL, 0x0000000080000001ULL, 0x8000000080008008ULL
};

/* Decalaje de rotatie (rho) si permutarea lanurilor (pi), in ordinea ciclului */
const unsigned KECCAK_ROTC[24] = {
    1, 3, 6, 10, 15, 21, 28, 36, 45, 55, 2, 14,
    27, 41, 56, 8, 25, 43, 62, 18, 39, 61, 20, 44
};
const unsigned KECCAK_PILN[24] = {
    10, 7, 11, 17, 18, 3, 5, 16, 8, 21, 24, 4,
    15, 23, 19, 13, 12, 2, 20, 14, 22, 9, 6, 1
};

uint16_t MLKEM_ZETAS[128];
uint16_t MLKEM_GAMMAS[128];
int32_t  MLDSA_ZETAS[256];

static unsigned bitrev(unsigned x, unsigned bits)
{
    unsigned r = 0, i;
    for (i = 0; i < bits; i++) {
        r = (r << 1) | (x & 1u);
        x >>= 1;
    }
    return r;
}

void vars_init(void)
{
    unsigned i;
    for (i = 0; i < 128; i++) {
        unsigned br = bitrev(i, 7);
        MLKEM_ZETAS[i]  = (uint16_t)modpow(17, br, MLKEM_Q);
        MLKEM_GAMMAS[i] = (uint16_t)modpow(17, 2u * br + 1u, MLKEM_Q);
    }
    for (i = 0; i < 256; i++) {
        MLDSA_ZETAS[i] = (int32_t)modpow(1753, bitrev(i, 8), (uint64_t)MLDSA_Q);
    }
}
