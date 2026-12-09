/* x25519.h - X25519 (RFC 7748) */
#ifndef X25519_H
#define X25519_H

#include <stdint.h>

/* out = X25519(scalar, u): scalar si u sunt 32 octeti little-endian */
void x25519(uint8_t out[32], const uint8_t scalar[32], const uint8_t u[32]);
/* out = X25519(scalar, 9) - cheia publica */
void x25519_base(uint8_t out[32], const uint8_t scalar[32]);

#endif
