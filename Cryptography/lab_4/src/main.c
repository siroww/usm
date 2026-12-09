/* main.c - interfata in linie de comanda "crypto" (lab 4, criptografie post-cuantica)
 *
 *   crypto -Ehyb|-Emlkem|-Earch|-Eegh  MESAJ PAROLA
 *   crypto -Dhyb|-Dmlkem|-Darch|-Degh  ENC PAROLA
 *   crypto -Smldsa|-Sslhdsa|-Slms      MESAJ PAROLA
 *   crypto -Hegh                       MESAJ PAROLA
 *   crypto -Hecc                       [MESAJ PAROLA]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "vars.h"
#include "keccak.h"
#include "common.h"
#include "x25519.h"
#include "mlkem.h"
#include "mldsa.h"
#include "slhdsa.h"
#include "lms.h"
#include "arch.h"
#include "elgamal.h"
#include "ec_elgamal.h"

static const char *result_label(int ok)
{
    return ok ? "OK" : "FAIL";
}

static const uint8_t *plaintext_bytes(const char *s)
{
    return (const uint8_t *)s;
}

/* ------------------------------------------------------------------ */
/* Decriptare seal(): tag verificat inainte de a afisa textul clar     */
/* ------------------------------------------------------------------ */
static int decrypt_sealed_text(const uint8_t K[32], const char *hex)
{
    size_t n = strlen(hex) / 2 + 1;
    uint8_t *enc = (uint8_t *)malloc(n), *out = (uint8_t *)malloc(n);
    int len, r, rc = 0;
    if (enc == NULL || out == NULL) {
        free(enc);
        free(out);
        return 1;
    }
    len = hex_decode(hex, enc, n);
    print_hex_line("key", K, 32);
    if (len < 16) {
        printf("dec: EROARE (format enc invalid)\n");
        rc = 1;
    } else {
        r = unseal(K, enc, (size_t)len, out);
        if (r < 0) {
            printf("dec: EROARE (eticheta invalida)\n");
            rc = 1;
        } else {
            printf("dec: ");
            fwrite(out, 1, (size_t)r, stdout);
            printf("\n");
        }
    }
    free(enc);
    free(out);
    return rc;
}

static void print_sealed_message(const uint8_t K[32], const char *M)
{
    size_t mlen = strlen(M);
    uint8_t *enc = (uint8_t *)malloc(mlen + 16);
    if (enc == NULL) return;
    seal(K, plaintext_bytes(M), mlen, enc);
    print_hex_line("enc", enc, mlen + 16);
    free(enc);
}

/* ------------------------------------------------------------------ */
/* hibrid                                                               */
/* ------------------------------------------------------------------ */
static int encrypt_hybrid(const char *M, const char *pw)
{
    hyb_result r;
    if (HYB_run(pw, &r) != 0) {
        fprintf(stderr, "eroare: cheile celor doua parti nu coincid\n");
        return 1;
    }
    print_sealed_message(r.K, M);
    print_hex_line("key", r.K, 32);
    print_big("mlkem768-ek", r.ek, MLKEM_EK_BYTES);
    print_big("mlkem768-ct", r.ct, MLKEM_CT_BYTES);
    print_hex_line("x25519-pk(B)", r.pk_B, 32);
    print_hex_line("x25519-pk(A)", r.pk_A, 32);
    print_hex_line("ss-mlkem", r.ss_M, 32);
    print_hex_line("ss-x25519", r.ss_X, 32);
    return 0;
}

static int decrypt_hybrid(const char *enc, const char *pw)
{
    hyb_result r;
    if (HYB_run(pw, &r) != 0) {
        fprintf(stderr, "eroare: cheile celor doua parti nu coincid\n");
        return 1;
    }
    return decrypt_sealed_text(r.K, enc);
}

/* ------------------------------------------------------------------ */
/* doar ML-KEM-768                                                      */
/* ------------------------------------------------------------------ */
static int run_mlkem_exchange(const char *pw, uint8_t ss[32], uint8_t ek[MLKEM_EK_BYTES],
                     uint8_t dk[MLKEM_DK_BYTES], uint8_t ct[MLKEM_CT_BYTES])
{
    drbg_ctx g;
    uint8_t d[32], z[32], m[32], ss2[32];
    drbg_init(&g, LBL_MLKEM, pw);
    drbg_bytes(&g, d, 32);
    drbg_bytes(&g, z, 32);
    drbg_bytes(&g, m, 32);
    MLKEM_keygen(d, z, ek, dk);
    MLKEM_encaps(ek, m, ss, ct);
    MLKEM_decaps(dk, ct, ss2);
    return memcmp(ss, ss2, 32) == 0 ? 0 : -1;
}

static int encrypt_mlkem(const char *M, const char *pw)
{
    uint8_t ss[32], ek[MLKEM_EK_BYTES], dk[MLKEM_DK_BYTES], ct[MLKEM_CT_BYTES];
    if (run_mlkem_exchange(pw, ss, ek, dk, ct) != 0) {
        fprintf(stderr, "eroare: encaps/decaps dau chei diferite\n");
        return 1;
    }
    print_sealed_message(ss, M);
    print_hex_line("key", ss, 32);
    print_big("ek", ek, MLKEM_EK_BYTES);
    print_big("dk", dk, MLKEM_DK_BYTES);
    print_big("ct", ct, MLKEM_CT_BYTES);
    return 0;
}

static int decrypt_mlkem(const char *enc, const char *pw)
{
    uint8_t ss[32], ek[MLKEM_EK_BYTES], dk[MLKEM_DK_BYTES], ct[MLKEM_CT_BYTES];
    if (run_mlkem_exchange(pw, ss, ek, dk, ct) != 0) {
        fprintf(stderr, "eroare: encaps/decaps dau chei diferite\n");
        return 1;
    }
    return decrypt_sealed_text(ss, enc);
}

/* ------------------------------------------------------------------ */
/* ML-DSA-44                                                            */
/* ------------------------------------------------------------------ */
static int sign_mldsa(const char *M, const char *pw)
{
    static mldsa_sk sk;
    uint8_t pk[MLDSA_PK_BYTES], sig[MLDSA_SIG_BYTES], xi[32], rnd[32];
    uint8_t *M2;
    size_t mlen = strlen(M);
    unsigned it = 0;
    drbg_ctx g;
    int v1, v2, v3;

    drbg_init(&g, LBL_MLDSA, pw);
    drbg_bytes(&g, xi, 32);
    drbg_bytes(&g, rnd, 32);
    MLDSA_keygen(xi, pk, &sk);
    MLDSA_sign(&sk, plaintext_bytes(M), mlen, rnd, sig, &it);

    v1 = MLDSA_verify(pk, plaintext_bytes(M), mlen, sig);
    M2 = (uint8_t *)calloc(mlen + 1, 1);
    if (M2 == NULL) return 1;
    memcpy(M2, M, mlen);
    M2[0] ^= 0x01;                               /* mesaj modificat (si pentru mesaj vid: octet 0) */
    v2 = MLDSA_verify(pk, M2, mlen > 0 ? mlen : 1, sig);
    free(M2);
    sig[MLDSA_SIG_BYTES / 2] ^= 0x01;            /* semnatura alterata */
    v3 = MLDSA_verify(pk, plaintext_bytes(M), mlen, sig);
    sig[MLDSA_SIG_BYTES / 2] ^= 0x01;

    printf("alg: ML-DSA-44 (FIPS 204)\n");
    print_big("pk", pk, sizeof(pk));
    print_big("sig", sig, sizeof(sig));
    print_hex_line("pk[0..15]", pk, 16);
    print_hex_line("sig[0..31]", sig, 32);
    printf("incercari (rejection sampling): %u\n", it);
    printf("verify: %s\n", result_label(v1));
    printf("verify (mesaj modificat): %s\n", result_label(v2));
    printf("verify (semnatura alterata): %s\n", result_label(v3));
    return v1 && !v2 && !v3 ? 0 : 1;
}

/* ------------------------------------------------------------------ */
/* SLH-DSA-SHAKE-128f                                                   */
/* ------------------------------------------------------------------ */
static int sign_slhdsa(const char *M, const char *pw)
{
    static uint8_t sig[SLH_SIG_BYTES];
    slh_sk sk;
    uint8_t pk[32], sks[16], skp[16], pks[16], opt[16];
    uint8_t *M2;
    size_t mlen = strlen(M);
    drbg_ctx g;
    int v1, v2, v3;

    drbg_init(&g, LBL_SLHDSA, pw);
    drbg_bytes(&g, sks, 16);
    drbg_bytes(&g, skp, 16);
    drbg_bytes(&g, pks, 16);
    drbg_bytes(&g, opt, 16);
    SLH_keygen(sks, skp, pks, &sk, pk);
    SLH_sign(&sk, plaintext_bytes(M), mlen, opt, sig);

    v1 = SLH_verify(pk, plaintext_bytes(M), mlen, sig);
    M2 = (uint8_t *)calloc(mlen + 1, 1);
    if (M2 == NULL) return 1;
    memcpy(M2, M, mlen);
    M2[0] ^= 0x01;
    v2 = SLH_verify(pk, M2, mlen > 0 ? mlen : 1, sig);
    free(M2);
    sig[SLH_SIG_BYTES / 2] ^= 0x01;
    v3 = SLH_verify(pk, plaintext_bytes(M), mlen, sig);
    sig[SLH_SIG_BYTES / 2] ^= 0x01;

    printf("alg: SLH-DSA-SHAKE-128f (FIPS 205)\n");
    print_hex_line("pk", pk, 32);
    print_big("sig", sig, SLH_SIG_BYTES);
    print_hex_line("R (sig[0..15])", sig, 16);
    printf("verify: %s\n", result_label(v1));
    printf("verify (mesaj modificat): %s\n", result_label(v2));
    printf("verify (semnatura alterata): %s\n", result_label(v3));
    return v1 && !v2 && !v3 ? 0 : 1;
}

/* ------------------------------------------------------------------ */
/* LMS-SHAKE + LM-OTS                                                   */
/* ------------------------------------------------------------------ */
static int sign_lms(const char *M, const char *pw)
{
    lms_key key;
    uint8_t I[16], seed[32], C[32], C2[32], pk[LMS_PK_BYTES];
    uint8_t sig[LMS_SIG_BYTES], sig2[LMS_SIG_BYTES];
    uint8_t *M2;
    size_t mlen = strlen(M);
    drbg_ctx g;
    int v1, v2, v3, v4;

    drbg_init(&g, LBL_LMS, pw);
    drbg_bytes(&g, I, 16);
    drbg_bytes(&g, seed, 32);
    drbg_bytes(&g, C, 32);
    /* Pentru a doua semnare, C2 se ia din CONTINUAREA aceluiasi flux DRBG (urmatorii 32 B),
     * deci este distinct de C si determinist; RFC 8554 cere un C proaspat la fiecare semnare. */
    drbg_bytes(&g, C2, 32);

    LMS_keygen(&key, I, seed);
    LMS_pubkey(&key, pk);
    if (LMS_sign(&key, plaintext_bytes(M), mlen, C, sig) != 0) return 1;

    v1 = LMS_verify(pk, plaintext_bytes(M), mlen, sig);
    M2 = (uint8_t *)calloc(mlen + 1, 1);
    if (M2 == NULL) return 1;
    memcpy(M2, M, mlen);
    M2[0] ^= 0x01;
    v2 = LMS_verify(pk, M2, mlen > 0 ? mlen : 1, sig);
    free(M2);
    sig[LMS_SIG_BYTES / 2] ^= 0x01;
    v3 = LMS_verify(pk, plaintext_bytes(M), mlen, sig);
    sig[LMS_SIG_BYTES / 2] ^= 0x01;

    printf("alg: LMS-SHAKE (M32, H5) + LM-OTS (N32, W8) [RFC 8554 / SP 800-208]\n");
    print_hex_line("pk", pk, sizeof(pk));
    print_big("sig", sig, sizeof(sig));
    print_hex_line("q || tip (sig[0..7])", sig, 8);
    printf("verify: %s\n", result_label(v1));
    printf("verify (mesaj modificat): %s\n", result_label(v2));
    printf("verify (semnatura alterata): %s\n", result_label(v3));
    printf("stare: q = %lu (urmatoarea cheie OTS)\n", (unsigned long)key.q);

    if (LMS_sign(&key, plaintext_bytes(M), mlen, C2, sig2) != 0) return 1;
    v4 = LMS_verify(pk, plaintext_bytes(M), mlen, sig2);
    printf("a doua semnare: q = %lu, verify: %s\n", (unsigned long)key.q, result_label(v4));
    return v1 && !v2 && !v3 && v4 ? 0 : 1;
}

/* ------------------------------------------------------------------ */
/* arhivare                                                             */
/* ------------------------------------------------------------------ */
static int archive_encrypt(const char *M, const char *pw)
{
    drbg_ctx g;
    uint8_t K[32], I[16], seed[32], C[32], pk[LMS_PK_BYTES];
    uint8_t T[16][32], path[ARCH_DEPTH][32], sig[LMS_SIG_BYTES];
    uint8_t *enc, *blk2;
    lms_key key;
    size_t mlen = strlen(M), b2len;
    int nb, i, v, bad, pos3;

    drbg_init(&g, LBL_ARCH, pw);
    drbg_bytes(&g, K, 32);
    drbg_bytes(&g, I, 16);
    drbg_bytes(&g, seed, 32);
    drbg_bytes(&g, C, 32);

    enc = (uint8_t *)malloc(mlen + 16);
    if (enc == NULL) return 1;
    seal(K, plaintext_bytes(M), mlen, enc);

    nb = ARCH_build(enc, mlen, T);               /* arbore peste textul criptat FARA eticheta */
    if (nb < 0) {
        fprintf(stderr, "eroare: mesajul este prea lung pentru 8 blocuri de 4 B\n");
        free(enc);
        return 1;
    }

    LMS_keygen(&key, I, seed);
    LMS_pubkey(&key, pk);
    if (LMS_sign(&key, T[1], 32, C, sig) != 0) {
        free(enc);
        return 1;
    }

    print_hex_line("enc", enc, mlen + 16);
    print_hex_line("key", K, 32);
    printf("blocuri: %d x %d B (+ %d frunze de umplere)\n", nb, ARCH_BLOCK, ARCH_LEAVES - nb);
    for (i = 0; i < nb; i++) {
        char lbl[32];
        sprintf(lbl, "frunza[%d]", i);
        print_hex_line(lbl, T[ARCH_LEAVES + i], 32);
    }
    print_hex_line("radacina", T[1], 32);
    print_big("lms-sig(radacina)", sig, sizeof(sig));
    v = LMS_verify(pk, T[1], 32, sig);
    printf("verificare semnatura LMS pe radacina: %s\n", result_label(v));

    if (nb > 2) {
        size_t off = 2 * ARCH_BLOCK;
        b2len = (mlen - off < ARCH_BLOCK) ? (mlen - off) : ARCH_BLOCK;
        ARCH_path(T, 2, path);
        for (i = 0; i < ARCH_DEPTH; i++) {
            char lbl[32];
            sprintf(lbl, "cale[bloc 2][%d]", i);
            print_hex_line(lbl, path[i], 32);
        }
        blk2 = (uint8_t *)malloc(b2len);
        if (blk2 == NULL) {
            free(enc);
            return 1;
        }
        memcpy(blk2, enc + off, b2len);
        v = ARCH_check(T[1], path, 2, blk2, b2len);
        printf("verificare bloc 2 cu calea Merkle: %s\n", result_label(v));
        blk2[0] ^= 0x01;
        bad = ARCH_check(T[1], path, 2, blk2, b2len);
        printf("verificare bloc 2 modificat: %s\n", result_label(bad));
        blk2[0] ^= 0x01;
        pos3 = ARCH_check(T[1], path, 3, blk2, b2len);
        printf("verificare bloc 2 pe pozitia 3: %s\n", result_label(pos3));
        free(blk2);
    } else {
        printf("mesaj prea scurt pentru demonstratia cu blocul 2\n");
    }
    free(enc);
    return 0;
}

static int archive_decrypt(const char *enc, const char *pw)
{
    drbg_ctx g;
    uint8_t K[32];
    drbg_init(&g, LBL_ARCH, pw);
    drbg_bytes(&g, K, 32);
    return decrypt_sealed_text(K, enc);
}

/* ------------------------------------------------------------------ */
/* ElGamal                                                              */
/* ------------------------------------------------------------------ */
static void print_elgamal_key(const eg_key *k)
{
    printf("key: x=%lu h=%lu (p=%lu, g=%lu)\n", (unsigned long)k->x, (unsigned long)k->h,
           (unsigned long)k->p, (unsigned long)k->g);
}

static int encrypt_elgamal(const char *M, const char *pw)
{
    drbg_ctx g;
    eg_key key;
    size_t mlen = strlen(M);
    uint8_t *enc = (uint8_t *)malloc(8 * mlen + 1);
    if (enc == NULL) return 1;
    drbg_init(&g, LBL_EGH, pw);
    EG_lab_key(&g, &key);                        /* primul u64 -> x */
    EG_encrypt_msg(&key, &g, plaintext_bytes(M), mlen, enc);
    print_hex_line("enc", enc, 8 * mlen);
    print_elgamal_key(&key);
    free(enc);
    return 0;
}

static int decrypt_elgamal(const char *hex, const char *pw)
{
    drbg_ctx g;
    eg_key key;
    size_t n = strlen(hex) / 2 + 1;
    uint8_t *enc = (uint8_t *)malloc(n), *out = (uint8_t *)malloc(n);
    int len, cnt, rc = 0;
    if (enc == NULL || out == NULL) {
        free(enc);
        free(out);
        return 1;
    }
    drbg_init(&g, LBL_EGH, pw);
    EG_lab_key(&g, &key);
    print_elgamal_key(&key);
    len = hex_decode(hex, enc, n);
    cnt = len > 0 ? EG_decrypt_msg(&key, enc, (size_t)len, out) : -1;
    if (cnt < 0) {
        printf("dec: EROARE (format enc invalid)\n");
        rc = 1;
    } else {
        printf("dec: ");
        fwrite(out, 1, (size_t)cnt, stdout);
        printf("\n");
    }
    free(enc);
    free(out);
    return rc;
}

/* Demonstratie de omomorfism multiplicativ.
 * Format: key / m1,k1 / m2,k2 / E(m1) / E(m2) / produs / dec / verificare /
 *         maleabilitate (inmultire cu E(2)) / exemplul din PDF (p = 23). */
static int demonstrate_elgamal_homomorphism(const char *M, const char *pw)
{
    drbg_ctx g;
    eg_key key, k23;
    eg_ct e1, e2, pr, e2x, mal;
    uint64_t m1, m2, kk1, kk2, d, expect, dm;
    int ok, ok2, ok3;

    if (strlen(M) < 2) {
        fprintf(stderr, "eroare: -Hegh necesita un mesaj de cel putin 2 caractere\n");
        return 1;
    }
    drbg_init(&g, LBL_EGH, pw);
    EG_lab_key(&g, &key);
    m1 = (uint8_t)M[0];
    m2 = (uint8_t)M[1];
    kk1 = 2 + drbg_u64(&g) % (key.p - 3);        /* aceleasi k_i ca la -Eegh */
    kk2 = 2 + drbg_u64(&g) % (key.p - 3);

    e1 = EG_encrypt(&key, m1, kk1);
    e2 = EG_encrypt(&key, m2, kk2);
    pr = EG_mul(key.p, e1, e2);
    d = EG_decrypt(&key, pr);
    expect = m1 * m2 % key.p;
    ok = (d == expect);

    print_elgamal_key(&key);
    printf("m1 = %lu ('%c'), k1 = %lu\n", (unsigned long)m1, M[0], (unsigned long)kk1);
    printf("m2 = %lu ('%c'), k2 = %lu\n", (unsigned long)m2, M[1], (unsigned long)kk2);
    printf("E(m1) = (%lu, %lu)\n", (unsigned long)e1.c1, (unsigned long)e1.c2);
    printf("E(m2) = (%lu, %lu)\n", (unsigned long)e2.c1, (unsigned long)e2.c2);
    printf("E(m1)*E(m2) = (%lu, %lu)\n", (unsigned long)pr.c1, (unsigned long)pr.c2);
    printf("dec(E(m1)*E(m2)) = %lu\n", (unsigned long)d);
    printf("m1*m2 mod p      = %lu\n", (unsigned long)expect);
    printf("omomorfism multiplicativ: %s\n", result_label(ok));

    /* maleabilitate: atacatorul inmulteste cu E(2) fara sa cunoasca m1 */
    e2x = EG_encrypt(&key, 2, kk2);
    mal = EG_mul(key.p, e1, e2x);
    dm = EG_decrypt(&key, mal);
    ok2 = (dm == 2 * m1 % key.p);
    printf("maleabilitate: dec(E(m1)*E(2)) = %lu (2*m1 mod p = %lu): %s\n", (unsigned long)dm,
           (unsigned long)(2 * m1 % key.p), result_label(ok2));

    /* exemplul din laborator: p = 23, g = 5, x = 6 (u = 4 -> x = 2 + 4 mod 20 = 6) */
    EG_keygen(&k23, 23, 5, 4);
    e1 = EG_encrypt(&k23, 7, 3);
    e2 = EG_encrypt(&k23, 3, 4);
    pr = EG_mul(23, e1, e2);
    d = EG_decrypt(&k23, pr);
    ok3 = (d == 21);
    printf("exemplu p=23, g=5: x=%lu h=%lu, E(7)=(%lu,%lu), E(3)=(%lu,%lu), produs=(%lu,%lu), dec=%lu: %s\n",
           (unsigned long)k23.x, (unsigned long)k23.h, (unsigned long)e1.c1, (unsigned long)e1.c2,
           (unsigned long)e2.c1, (unsigned long)e2.c2, (unsigned long)pr.c1, (unsigned long)pr.c2,
           (unsigned long)d, result_label(ok3));
    return ok && ok2 && ok3 ? 0 : 1;
}

/* ------------------------------------------------------------------ */
static void print_usage(void)
{
    fprintf(stderr,
            "utilizare:\n"
            "  crypto -Ehyb|-Emlkem|-Earch|-Eegh  MESAJ PAROLA\n"
            "  crypto -Dhyb|-Dmlkem|-Darch|-Degh  ENC PAROLA\n"
            "  crypto -Smldsa|-Sslhdsa|-Slms      MESAJ PAROLA\n"
            "  crypto -Hegh MESAJ PAROLA          (omomorfism multiplicativ ElGamal)\n"
            "  crypto -Hecc [MESAJ PAROLA]        (ElGamal pe curba eliptica, studiu de caz)\n");
}

int main(int argc, char **argv)
{
    const char *op;
    vars_init();
    if (argc < 2) {
        print_usage();
        return 2;
    }
    op = argv[1];
    if (strcmp(op, "-Hecc") == 0)
        return ec_demo(argc - 2, argv + 2);
    if (argc != 4) {
        print_usage();
        return 2;
    }
    if (strcmp(op, "-Ehyb") == 0)    return encrypt_hybrid(argv[2], argv[3]);
    if (strcmp(op, "-Dhyb") == 0)    return decrypt_hybrid(argv[2], argv[3]);
    if (strcmp(op, "-Emlkem") == 0)  return encrypt_mlkem(argv[2], argv[3]);
    if (strcmp(op, "-Dmlkem") == 0)  return decrypt_mlkem(argv[2], argv[3]);
    if (strcmp(op, "-Smldsa") == 0)  return sign_mldsa(argv[2], argv[3]);
    if (strcmp(op, "-Sslhdsa") == 0) return sign_slhdsa(argv[2], argv[3]);
    if (strcmp(op, "-Slms") == 0)    return sign_lms(argv[2], argv[3]);
    if (strcmp(op, "-Earch") == 0)   return archive_encrypt(argv[2], argv[3]);
    if (strcmp(op, "-Darch") == 0)   return archive_decrypt(argv[2], argv[3]);
    if (strcmp(op, "-Eegh") == 0)    return encrypt_elgamal(argv[2], argv[3]);
    if (strcmp(op, "-Degh") == 0)    return decrypt_elgamal(argv[2], argv[3]);
    if (strcmp(op, "-Hegh") == 0)    return demonstrate_elgamal_homomorphism(argv[2], argv[3]);
    print_usage();
    return 2;
}
