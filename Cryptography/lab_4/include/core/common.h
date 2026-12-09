/* common.h - functii auxiliare: hex, DRBG, seal, modpow/modinv, big-endian */
#ifndef COMMON_H
#define COMMON_H

#include <stdlib.h>
#include <stdint.h>
#include "keccak.h"

/* ---------- hex (majuscule) ---------- */
void print_hex(const uint8_t *d, size_t n);
void print_hex_line(const char *label, const uint8_t *d, size_t n);
/* "label: N B sha3-256: HEX" */
void print_big(const char *label, const uint8_t *d, size_t n);
/* returneaza numarul de octeti sau -1 daca sirul nu este hex valid / prea lung */
int hex_decode(const char *s, uint8_t *out, size_t maxlen);

/* ---------- big-endian ---------- */
void put_be16(uint8_t *p, uint16_t v);
void put_be32(uint8_t *p, uint32_t v);
void put_be64(uint8_t *p, uint64_t v);
uint32_t get_be32(const uint8_t *p);

/* ---------- DRBG: flux = SHAKE256(eticheta || 0x00 || parola) ---------- */
typedef keccak_ctx drbg_ctx;
void drbg_init(drbg_ctx *c, const char *label, const char *password);
void drbg_bytes(drbg_ctx *c, uint8_t *out, size_t n);
uint64_t drbg_u64(drbg_ctx *c);              /* 8 octeti little-endian */

/* ---------- seal(K, M) ---------- */
/* out are mlen + 16 octeti: C || tag */
void seal(const uint8_t K[32], const uint8_t *M, size_t mlen, uint8_t *out);
/* returneaza lungimea textului clar, sau -1 daca eticheta este invalida */
int unseal(const uint8_t K[32], const uint8_t *enc, size_t enclen, uint8_t *out);

/* ---------- aritmetica modulara (uint64_t) ---------- */
uint64_t modpow(uint64_t b, uint64_t e, uint64_t p);
uint64_t modinv(uint64_t a, uint64_t p);     /* p prim: a^(p-2) mod p */

#endif
