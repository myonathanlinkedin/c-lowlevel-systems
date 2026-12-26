#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>

#include "core.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <assert.h>

/* ---------- Real matrix utilities ---------- */
Matrix *matrix_create(size_t n) {
    Matrix *m = (Matrix *)malloc(sizeof(Matrix));
    if (!m) return NULL;
    m->n = n;
    m->data = (double *)calloc(n * n, sizeof(double));
    if (!m->data) { free(m); return NULL; }
    return m;
}
void matrix_free(Matrix *m) {
    if (m) {
        free(m->data);
        free(m);
    }
}
void matrix_set_identity(Matrix *m) {
    assert(m);
    size_t n = m->n;
    memset(m->data, 0, n * n * sizeof(double));
    for (size_t i = 0; i < n; ++i)
        m->data[i * n + i] = 1.0;
}
void matrix_copy(const Matrix *src, Matrix *dst) {
    assert(src && dst && src->n == dst->n);
    memcpy(dst->data, src->data, src->n * src->n * sizeof(double));
}
void matrix_mul(const Matrix *A, const Matrix *B, Matrix *C) {
    assert(A && B && C && A->n == B->n && B->n == C->n);
    size_t n = A->n;
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = 0; j < n; ++j) {
            double sum = 0.0;
            for (size_t k = 0; k < n; ++k)
                sum += A->data[i * n + k] * B->data[k * n + j];
            C->data[i * n + j] = sum;
        }
    }
}

/* ---------- Jacobi eigenvalue decomposition ---------- */
static void apply_rotation(Matrix *A, Matrix *V, size_t p, size_t q, double c, double s) {
    size_t n = A->n;
    for (size_t i = 0; i < n; ++i) {
        double aip = A->data[i * n + p];
        double aiq = A->data[i * n + q];
        A->data[i * n + p] = c * aip - s * aiq;
        A->data[i * n + q] = s * aip + c * aiq;
    }
    for (size_t i = 0; i < n; ++i) {
        double api = A->data[p * n + i];
        double aqi = A->data[q * n + i];
        A->data[p * n + i] = c * api - s * aqi;
        A->data[q * n + i] = s * api + c * aqi;
    }
    for (size_t i = 0; i < n; ++i) {
        double vip = V->data[i * n + p];
        double viq = V->data[i * n + q];
        V->data[i * n + p] = c * vip - s * viq;
        V->data[i * n + q] = s * vip + c * viq;
    }
}
int jacobi_eigen(const Matrix *A_in, double *eigenvalues, Matrix *V_out) {
    const double eps = 1e-12;
    const size_t max_sweeps = 100;
    size_t n = A_in->n;
    Matrix *A = matrix_create(n);
    if (!A) return -1;
    matrix_copy(A_in, A);
    matrix_set_identity(V_out);
    for (size_t sweep = 0; sweep < max_sweeps; ++sweep) {
        double max_off = 0.0;
        size_t p = 0, q = 1;
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = i + 1; j < n; ++j) {
                double aij = fabs(A->data[i * n + j]);
                if (aij > max_off) {
                    max_off = aij;
                    p = i; q = j;
                }
            }
        }
        if (max_off < eps) break;
        double app = A->data[p * n + p];
        double aqq = A->data[q * n + q];
        double apq = A->data[p * n + q];
        double phi = 0.5 * atan2(2.0 * apq, aqq - app);
        double c = cos(phi);
        double s = sin(phi);
        apply_rotation(A, V_out, p, q, c, s);
    }
    for (size_t i = 0; i < n; ++i)
        eigenvalues[i] = A->data[i * n + i];
    matrix_free(A);
    return 0;
}

/* ---------- Complex matrix utilities ---------- */
CMatrix *cmatrix_create(size_t n) {
    CMatrix *m = (CMatrix *)malloc(sizeof(CMatrix));
    if (!m) return NULL;
    m->n = n;
    m->data = (double complex *)calloc(n * n, sizeof(double complex));
    if (!m->data) { free(m); return NULL; }
    return m;
}
void cmatrix_free(CMatrix *m) {
    if (m) {
        free(m->data);
        free(m);
    }
}
void cmatrix_set_identity(CMatrix *m) {
    assert(m);
    size_t n = m->n;
    memset(m->data, 0, n * n * sizeof(double complex));
    for (size_t i = 0; i < n; ++i)
        m->data[i * n + i] = 1.0 + 0.0 * I;
}
void cmatrix_mul(const CMatrix *A, const CMatrix *B, CMatrix *C) {
    assert(A && B && C && A->n == B->n && B->n == C->n);
    size_t n = A->n;
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = 0; j < n; ++j) {
            double complex sum = 0.0 + 0.0 * I;
            for (size_t k = 0; k < n; ++k)
                sum += A->data[i * n + k] * B->data[k * n + j];
            C->data[i * n + j] = sum;
        }
    }
}

/* ---------- Exponential via eigen-decomposition ---------- */
int cmatrix_exponential(const Matrix *H, double t, CMatrix *U) {
    size_t n = H->n;
    double *eig = (double *)calloc(n, sizeof(double));
    Matrix *V = matrix_create(n);
    if (!eig || !V) { free(eig); matrix_free(V); return -1; }

    if (jacobi_eigen(H, eig, V) != 0) {
        free(eig);
        matrix_free(V);
        return -1;
    }

    /* Build diagonal matrix D = exp(-i * eig * t) */
    CMatrix *D = cmatrix_create(n);
    if (!D) { free(eig); matrix_free(V); return -1; }
    cmatrix_set_identity(D);
    for (size_t i = 0; i < n; ++i) {
        double phase = -eig[i] * t;
        D->data[i * n + i] = cos(phase) + sin(phase) * I * -1.0; // exp(-i*phase) = cos(phase) - i sin(phase)
    }

    /* V is real; treat as complex */
    CMatrix *V_c = cmatrix_create(n);
    CMatrix *Vt_c = cmatrix_create(n);
    if (!V_c || !Vt_c) { free(eig); matrix_free(V); cmatrix_free(D); cmatrix_free(V_c); cmatrix_free(Vt_c); return -1; }
    for (size_t i = 0; i < n * n; ++i)
        V_c->data[i] = V->data[i] + 0.0 * I;

    /* Compute U = V * D * V^T */
    CMatrix *temp = cmatrix_create(n);
    if (!temp) { free(eig); matrix_free(V); cmatrix_free(D); cmatrix_free(V_c); cmatrix_free(Vt_c); cmatrix_free(temp); return -1; }

    cmatrix_mul(V_c, D, temp);
    /* V^T = transpose of V (real), so just swap indices */
    for (size_t i = 0; i < n; ++i)
        for (size_t j = 0; j < n; ++j)
            Vt_c->data[i * n + j] = V_c->data[j * n + i];

    cmatrix_mul(temp, Vt_c, U);

    /* Cleanup */
    free(eig);
    matrix_free(V);
    cmatrix_free(D);
    cmatrix_free(V_c);
    cmatrix_free(Vt_c);
    cmatrix_free(temp);
    return 0;
}
