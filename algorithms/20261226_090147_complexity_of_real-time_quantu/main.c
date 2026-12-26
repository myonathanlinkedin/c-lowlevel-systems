#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "core.h"
#include "types.h"
#include <stdio.h>
#include <assert.h>
#include <math.h>

static bool complex_close(double complex a, double complex b, double tol) {
    return fabs(creal(a) - creal(b)) < tol && fabs(cimag(a) - cimag(b)) < tol;
}

int main(void) {
    const double tol = 1e-12;
    /* Test 1: Pauli X Hamiltonian H = [[0,1],[1,0]] */
    Matrix *H = matrix_create(2);
    assert(H);
    H->data[0] = 0.0; H->data[1] = 1.0;
    H->data[2] = 1.0; H->data[3] = 0.0;

    double t = M_PI / 2.0; // pi/2
    CMatrix *U = cmatrix_create(2);
    assert(U);
    int rc = cmatrix_exponential(H, t, U);
    assert(rc == 0);

    /* Expected U = -i * X = [[0, -I], [-I, 0]] */
    double complex expected[4] = {
        0.0 + 0.0*I, 0.0 - 1.0*I,
        0.0 - 1.0*I, 0.0 + 0.0*I
    };
    for (size_t i = 0; i < 4; ++i) {
        assert(complex_close(U->data[i], expected[i], tol));
    }

    /* Test 2: Zero Hamiltonian should give identity for any t */
    Matrix *H0 = matrix_create(3);
    assert(H0);
    matrix_set_identity(H0); // actually set to identity, but we need zero matrix
    memset(H0->data, 0, 9 * sizeof(double));
    CMatrix *U0 = cmatrix_create(3);
    assert(U0);
    rc = cmatrix_exponential(H0, 1.23, U0);
    assert(rc == 0);
    for (size_t i = 0; i < 9; ++i) {
        double complex exp_val = (i / 3 == i % 3) ? 1.0 + 0.0*I : 0.0 + 0.0*I;
        assert(complex_close(U0->data[i], exp_val, tol));
    }

    /* Cleanup */
    matrix_free(H);
    cmatrix_free(U);
    matrix_free(H0);
    cmatrix_free(U0);

    printf("All unit tests passed.\n");
    return 0;
}
