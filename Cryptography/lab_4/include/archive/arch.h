/* arch.h - arhivare cu integritate pe termen lung: arbore Merkle (SHA3-256) */
#ifndef ARCH_H
#define ARCH_H

#include <stdlib.h>
#include <stdint.h>

#define ARCH_BLOCK   4      /* octeti / bloc */
#define ARCH_LEAVES  8      /* numar de frunze (completat cu zerouri) */
#define ARCH_DEPTH   3

/* T[1] = radacina, T[8+i] = frunze. T are 16 intrari de 32 B (T[0] nefolosit).
 * Intoarce numarul de blocuri nb, sau -1 daca datele nu incap in 8 blocuri. */
int ARCH_build(const uint8_t *data, size_t len, uint8_t T[16][32]);

/* calea de autentificare a blocului i: fratii de pe drum */
void ARCH_path(uint8_t T[16][32], unsigned i, uint8_t path[ARCH_DEPTH][32]);

/* 1 = blocul apartine arborelui cu radacina data */
int ARCH_check(const uint8_t root[32], uint8_t path[ARCH_DEPTH][32], unsigned i,
               const uint8_t *block, size_t blen);

#endif
