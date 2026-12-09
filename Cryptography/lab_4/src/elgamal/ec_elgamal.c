/* ec_elgamal.c - studiu de caz: ElGamal pe curba eliptica din laboratorul 2.
 *   y^2 = x^3 + 2x + 2 (mod 17), G = (5,1), ordinul n = 19.
 *   Mesajul M este codificat ca M*G; E(M) = (k*G, M*G + k*H), H = x*G.
 *   Omomorfism aditiv: E(M1) + E(M2) (pe componente) este o criptare a lui (M1+M2) mod 19. */
#include <stdio.h>
#include <string.h>
#include "ec_elgamal.h"
#include "common.h"
#include "vars.h"

static int fmod17(int a)
{
    a %= EC_P;
    return a < 0 ? a + EC_P : a;
}

static int finv17(int a)
{
    return (int)modinv((uint64_t)fmod17(a), EC_P);
}

ec_pt ec_infinity(void)
{
    ec_pt o;
    o.inf = 1;
    o.x = o.y = 0;
    return o;
}

ec_pt ec_generator(void)
{
    ec_pt g;
    g.inf = 0;
    g.x = EC_GX;
    g.y = EC_GY;
    return g;
}

int ec_on_curve(ec_pt P)
{
    if (P.inf) return 1;
    return fmod17(P.y * P.y) == fmod17(P.x * P.x * P.x + EC_A * P.x + EC_B);
}

int ec_equal(ec_pt a, ec_pt b)
{
    if (a.inf || b.inf) return a.inf == b.inf;
    return a.x == b.x && a.y == b.y;
}

ec_pt ec_neg(ec_pt P)
{
    if (!P.inf) P.y = fmod17(-P.y);
    return P;
}

ec_pt ec_add(ec_pt a, ec_pt b)
{
    ec_pt r;
    int lam;
    if (a.inf) return b;
    if (b.inf) return a;
    if (a.x == b.x) {
        if (fmod17(a.y + b.y) == 0)          /* P + (-P) = O (include y = 0) */
            return ec_infinity();
        /* dublare: lambda = (3x^2 + a) / (2y) */
        lam = fmod17((3 * a.x * a.x + EC_A) * finv17(2 * a.y));
    } else {
        lam = fmod17((b.y - a.y) * finv17(b.x - a.x));
    }
    r.inf = 0;
    r.x = fmod17(lam * lam - a.x - b.x);
    r.y = fmod17(lam * (a.x - r.x) - a.y);
    return r;
}

ec_pt ec_mul(unsigned k, ec_pt P)
{
    ec_pt res = ec_infinity(), add = P;
    while (k > 0) {
        if (k & 1u) res = ec_add(res, add);
        add = ec_add(add, add);
        k >>= 1;
    }
    return res;
}

ec_ct ECEG_encrypt(unsigned M, unsigned k, ec_pt H)
{
    ec_ct c;
    c.c1 = ec_mul(k, ec_generator());
    c.c2 = ec_add(ec_mul(M, ec_generator()), ec_mul(k, H));
    return c;
}

ec_ct ECEG_add(ec_ct a, ec_ct b)
{
    ec_ct r;
    r.c1 = ec_add(a.c1, b.c1);
    r.c2 = ec_add(a.c2, b.c2);
    return r;
}

int ECEG_decrypt(unsigned x, ec_ct c, ec_pt *MG_out)
{
    ec_pt S = ec_mul(x, c.c1);
    ec_pt D = ec_add(c.c2, ec_neg(S));       /* C2 - x*C1 = M*G */
    int M;
    if (MG_out) *MG_out = D;
    for (M = 0; M < EC_N; M++)               /* cautare exhaustiva, n = 19 */
        if (ec_equal(ec_mul((unsigned)M, ec_generator()), D))
            return M;
    return -1;
}

/* ---------------- afisare / demonstratie ---------------- */
static void pp(ec_pt P)
{
    if (P.inf) printf("O");
    else printf("(%d,%d)", P.x, P.y);
}

static void pct(const char *name, ec_ct c)
{
    printf("%s = (", name);
    pp(c.c1);
    printf(", ");
    pp(c.c2);
    printf(")\n");
}

static int run_example(unsigned x, unsigned k1, unsigned k2, unsigned M1, unsigned M2)
{
    ec_pt H = ec_mul(x, ec_generator()), MG;
    ec_ct E1, E2, S, Dir;
    unsigned expect = (M1 + M2) % EC_N;
    int d1, d2, ds, same, ok;

    printf("x = %u, k1 = %u, k2 = %u, M1 = %u, M2 = %u\n", x, k1, k2, M1, M2);
    printf("H = x*G = %u*G = ", x);
    pp(H);
    printf("\n");
    E1 = ECEG_encrypt(M1, k1, H);
    E2 = ECEG_encrypt(M2, k2, H);
    pct("E(M1)", E1);
    pct("E(M2)", E2);
    S = ECEG_add(E1, E2);
    pct("E(M1) + E(M2)", S);
    d1 = ECEG_decrypt(x, E1, &MG);
    printf("dec E(M1): C2 - x*C1 = ");
    pp(MG);
    printf(" -> M = %d\n", d1);
    d2 = ECEG_decrypt(x, E2, &MG);
    printf("dec E(M2): C2 - x*C1 = ");
    pp(MG);
    printf(" -> M = %d\n", d2);
    ds = ECEG_decrypt(x, S, &MG);
    printf("dec suma:  C2 - x*C1 = ");
    pp(MG);
    printf(" -> M = %d  (M1 + M2 mod %d = %u)\n", ds, EC_N, expect);
    Dir = ECEG_encrypt(expect, (k1 + k2) % EC_N, H);
    pct("E(M1+M2 mod n; k1+k2 mod n)", Dir);
    same = ec_equal(S.c1, Dir.c1) && ec_equal(S.c2, Dir.c2);
    printf("omomorfism aditiv (suma pe componente = criptarea directa): %s\n", same ? "OK" : "FAIL");
    ok = same && d1 == (int)M1 && d2 == (int)M2 && ds == (int)expect;
    printf("decriptare corecta: %s\n", ok ? "OK" : "FAIL");
    return ok ? 0 : 1;
}

int ec_demo(int nargs, char **args)
{
    ec_pt P = ec_generator(), Pn;
    unsigned i;
    int rc = 0;

    printf("curba: y^2 = x^3 + 2x + 2 (mod %d), G = (%d,%d), n = %d\n", EC_P, EC_GX, EC_GY, EC_N);
    printf("G pe curba: %s\n", ec_on_curve(P) ? "DA" : "NU");
    printf("multiplii lui G:\n");
    for (i = 1; i <= EC_N; i++) {
        Pn = ec_mul(i, P);
        printf("  %2u*G = ", i);
        pp(Pn);
        printf("%s\n", ec_on_curve(Pn) ? "" : "   (NU este pe curba!)");
    }

    printf("\n--- exemplul 1 (fix) ---\n");
    rc |= run_example(7, 3, 5, 12, 14);
    printf("\n--- exemplul 2 (fix, suma = 0 mod n -> punctul de la infinit) ---\n");
    rc |= run_example(7, 3, 5, 5, 14);

    if (nargs >= 2) {
        drbg_ctx g;
        unsigned x, k1, k2, M1, M2;
        size_t ml = strlen(args[0]);
        drbg_init(&g, LBL_ECC, args[1]);
        x  = 1 + (unsigned)(drbg_u64(&g) % (EC_N - 1));
        k1 = 1 + (unsigned)(drbg_u64(&g) % (EC_N - 1));
        k2 = 1 + (unsigned)(drbg_u64(&g) % (EC_N - 1));
        M1 = ml > 0 ? (unsigned)((uint8_t)args[0][0] % EC_N) : 1;
        M2 = ml > 1 ? (unsigned)((uint8_t)args[0][1] % EC_N) : 2;
        printf("\n--- exemplul 3 (derivat din MESAJ si PAROLA prin DRBG \"%s\") ---\n", LBL_ECC);
        rc |= run_example(x, k1, k2, M1, M2);
    }
    return rc;
}
