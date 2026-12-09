/* vars.h - constante si tabele utilizate frecvent (lab 4, criptografie post-cuantica) */
#ifndef VARS_H
#define VARS_H

#include <stdint.h>

/* ---------- Keccak ---------- */
extern const uint64_t KECCAK_RC[24];
extern const unsigned KECCAK_ROTC[24];
extern const unsigned KECCAK_PILN[24];

#define RATE_SHAKE128 168u
#define RATE_SHAKE256 136u
#define RATE_SHA3_256 136u
#define RATE_SHA3_512 72u
#define DSUF_SHA3     0x06u
#define DSUF_SHAKE    0x1Fu

/* ---------- Etichete DRBG si seal (ASCII) ---------- */
#define LBL_HYB     "lab4-hyb"
#define LBL_MLKEM   "lab4-mlkem"
#define LBL_MLDSA   "lab4-mldsa"
#define LBL_SLHDSA  "lab4-slhdsa"
#define LBL_LMS     "lab4-lms"
#define LBL_ARCH    "lab4-arch"
#define LBL_EGH     "lab4-egh"
#define LBL_ECC     "lab4-ecc"
#define LBL_STREAM  "LAB4-STREAM"
#define LBL_MAC     "LAB4-MAC"
#define LBL_HYBRID  "LAB4-HYBRID"

/* ---------- ML-KEM-768 (FIPS 203) ---------- */
#define MLKEM_Q   3329u
#define MLKEM_N   256
#define MLKEM_K   3
#define MLKEM_DU  10u
#define MLKEM_DV  4u
#define MLKEM_EK_BYTES 1184
#define MLKEM_DK_BYTES 2400
#define MLKEM_CT_BYTES 1088
extern uint16_t MLKEM_ZETAS[128];   /* 17^BitRev7(i) mod q          */
extern uint16_t MLKEM_GAMMAS[128];  /* 17^(2*BitRev7(i)+1) mod q    */

/* ---------- ML-DSA-44 (FIPS 204) ---------- */
#define MLDSA_Q      8380417
#define MLDSA_K      4
#define MLDSA_L      4
#define MLDSA_ETA    2
#define MLDSA_TAU    39
#define MLDSA_BETA   78
#define MLDSA_GAMMA1 131072          /* 2^17 */
#define MLDSA_GAMMA2 95232           /* (q-1)/88 */
#define MLDSA_OMEGA  80
#define MLDSA_D      13
#define MLDSA_CT_BYTES  32           /* c~ = lambda/4 */
#define MLDSA_PK_BYTES  1312
#define MLDSA_SIG_BYTES 2420
extern int32_t MLDSA_ZETAS[256];     /* 1753^BitRev8(i) mod q */

/* ---------- SLH-DSA-SHAKE-128f (FIPS 205) ---------- */
#define SLH_N      16
#define SLH_H      66
#define SLH_D      22
#define SLH_HP     3
#define SLH_A      6
#define SLH_K      33
#define SLH_W      16
#define SLH_LGW    4
#define SLH_LEN1   32
#define SLH_LEN2   3
#define SLH_LEN    35
#define SLH_M      34
#define SLH_SIG_BYTES 17088

/* ---------- LMS / LM-OTS (RFC 8554, SP 800-208) ---------- */
#define LMS_TYPE_SHAKE_N32_H5   0x0000000Fu
#define LMOTS_TYPE_SHAKE_N32_W8 0x0000000Cu
#define LMS_HEIGHT 5
#define LMS_LEAVES 32
#define LMS_P      34
#define LMS_N      32
#define LMS_PK_BYTES  56
#define LMS_SIG_BYTES 1292

/* ---------- ElGamal multiplicativ ---------- */
#define EG_P 2147483647ULL
#define EG_G 7ULL

/* ---------- Curba eliptica din lab 2 ---------- */
#define EC_P  17
#define EC_A  2
#define EC_B  2
#define EC_GX 5
#define EC_GY 1
#define EC_N  19

/* Calculeaza tabelele dependente de constante (zetas, gammas). */
void vars_init(void);

#endif
