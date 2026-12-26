#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdint.h>

#pragma once
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Real matrix utilities */
Matrix *matrix_create(size_t n);
void matrix_free(Matrix *m);
void matrix_set_identity(Matrix *m);
void matrix_copy(const Matrix *src, Matrix *dst);
void matrix_mul(const Matrix *A, const Matrix *B, Matrix *C);

/* Jacobi eigenvalue decomposition for real symmetric matrices */
int jacobi_eigen(const Matrix *A, double *eigenvalues, Matrix *eigenvectors);

/* Complex matrix utilities */
CMatrix *cmatrix_create(size_t n);
void cmatrix_free(CMatrix *m);
void cmatrix_set_identity(CMatrix *m);
void cmatrix_mul(const CMatrix *A, const CMatrix *B, CMatrix *C);

/* Compute U = exp(-i * H * t) for real symmetric H */
int cmatrix_exponential(const Matrix *H, double t, CMatrix *U);

#ifdef __cplusplus
}
#endif
