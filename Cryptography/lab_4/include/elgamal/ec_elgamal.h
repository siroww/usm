/* ec_elgamal.h - ElGamal aditiv-omomorf pe curba y^2 = x^3 + 2x + 2 (mod 17), G = (5,1), n = 19 */
#ifndef EC_ELGAMAL_H
#define EC_ELGAMAL_H

#include <stdlib.h>
#include <stdint.h>

typedef struct {
    int inf;        /* 1 = punctul de la infinit O */
    int x, y;
} ec_pt;

typedef struct {
    ec_pt c1;       /* k*G          */
    ec_pt c2;       /* M*G + k*H    */
} ec_ct;

ec_pt ec_infinity(void);
ec_pt ec_generator(void);
int   ec_on_curve(ec_pt P);
int   ec_equal(ec_pt a, ec_pt b);
ec_pt ec_neg(ec_pt P);
ec_pt ec_add(ec_pt a, ec_pt b);
ec_pt ec_mul(unsigned k, ec_pt P);

/* E(M) = (k*G, M*G + k*H), H = x*G */
ec_ct ECEG_encrypt(unsigned M, unsigned k, ec_pt H);
/* adunare pe componente */
ec_ct ECEG_add(ec_ct a, ec_ct b);
/* M*G = C2 - x*C1, apoi M prin cautare in 0..n-1; intoarce -1 daca nu exista */
int   ECEG_decrypt(unsigned x, ec_ct c, ec_pt *MG_out);

/* demonstratie completa (tabelul multiplilor lui G + exemple) */
int ec_demo(int argc, char **argv);

#endif
