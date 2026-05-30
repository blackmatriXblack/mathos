#ifndef MATRIX_H
#define MATRIX_H

#define MAX_MATRIX_DIM 10

double mat_det2(double a, double b, double c, double d);
double mat_det3(double a11, double a12, double a13, double a21, double a22, double a23, double a31, double a32, double a33);
int mat_inv2(double a, double b, double c, double d, double* out);
int mat_inv3(double* m, double* out);
void mat_transpose(double* m, int rows, int cols, double* out);
void mat_mul(double* a, int ar, int ac, double* b, int br, int bc, double* out);
void mat_add(double* a, double* b, int rows, int cols, double* out);
void mat_sub(double* a, double* b, int rows, int cols, double* out);
double mat_det_general(double* m, int n);
int mat_inv_general(double* m, int n, double* out);
double mat_trace(double* m, int n);
double mat_norm_frob(double* m, int rows, int cols);
int mat_lu_decomp(double* m, int n, double* l, double* u);
void mat_identity(double* out, int n);
void mat_scale(double* m, int rows, int cols, double s, double* out);
int mat_eigenvalues2(double a, double b, double c, double d, double* out);

#endif
