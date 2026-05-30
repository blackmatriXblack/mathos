#include "matrix.h"
#include "constants.h"
#include "math_functions.h"

double mat_det2(double a, double b, double c, double d) {
    return a * d - b * c;
}

double mat_det3(double a11, double a12, double a13,
                double a21, double a22, double a23,
                double a31, double a32, double a33) {
    return a11 * (a22 * a33 - a23 * a32)
         - a12 * (a21 * a33 - a23 * a31)
         + a13 * (a21 * a32 - a22 * a31);
}

int mat_inv2(double a, double b, double c, double d, double* out) {
    double det = mat_det2(a, b, c, d);
    if (det < EPS && det > -EPS) return 0;
    double inv_det = 1.0 / det;
    out[0] = d * inv_det;
    out[1] = -b * inv_det;
    out[2] = -c * inv_det;
    out[3] = a * inv_det;
    return 1;
}

int mat_inv3(double* m, double* out) {
    double det = mat_det3(m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7], m[8]);
    if (det < EPS && det > -EPS) return 0;
    double inv_det = 1.0 / det;
    out[0] = (m[4]*m[8] - m[5]*m[7]) * inv_det;
    out[1] = (m[2]*m[7] - m[1]*m[8]) * inv_det;
    out[2] = (m[1]*m[5] - m[2]*m[4]) * inv_det;
    out[3] = (m[5]*m[6] - m[3]*m[8]) * inv_det;
    out[4] = (m[0]*m[8] - m[2]*m[6]) * inv_det;
    out[5] = (m[2]*m[3] - m[0]*m[5]) * inv_det;
    out[6] = (m[3]*m[7] - m[4]*m[6]) * inv_det;
    out[7] = (m[1]*m[6] - m[0]*m[7]) * inv_det;
    out[8] = (m[0]*m[4] - m[1]*m[3]) * inv_det;
    return 1;
}

void mat_transpose(double* m, int rows, int cols, double* out) {
    int i, j;
    for (i = 0; i < rows; i++)
        for (j = 0; j < cols; j++)
            out[j * rows + i] = m[i * cols + j];
}

void mat_mul(double* a, int ar, int ac, double* b, int br, int bc, double* out) {
    int i, j, k;
    for (i = 0; i < ar; i++) {
        for (j = 0; j < bc; j++) {
            double sum = 0;
            for (k = 0; k < ac; k++)
                sum += a[i * ac + k] * b[k * bc + j];
            out[i * bc + j] = sum;
        }
    }
}

void mat_add(double* a, double* b, int rows, int cols, double* out) {
    int i;
    for (i = 0; i < rows * cols; i++) out[i] = a[i] + b[i];
}

void mat_sub(double* a, double* b, int rows, int cols, double* out) {
    int i;
    for (i = 0; i < rows * cols; i++) out[i] = a[i] - b[i];
}

static void get_cofactor(double* m, double* temp, int p, int q, int n) {
    int i = 0, j = 0, row, col;
    for (row = 0; row < n; row++) {
        for (col = 0; col < n; col++) {
            if (row != p && col != q) {
                temp[i * (n - 1) + j] = m[row * n + col];
                j++;
                if (j == n - 1) { j = 0; i++; }
            }
        }
    }
}

double mat_det_general(double* m, int n) {
    if (n == 1) return m[0];
    if (n == 2) return mat_det2(m[0], m[1], m[2], m[3]);
    double det = 0, sign = 1;
    double temp[MAX_MATRIX_DIM * MAX_MATRIX_DIM];
    int i;
    for (i = 0; i < n; i++) {
        get_cofactor(m, temp, 0, i, n);
        det += sign * m[i] * mat_det_general(temp, n - 1);
        sign = -sign;
    }
    return det;
}

int mat_inv_general(double* m, int n, double* out) {
    double det = mat_det_general(m, n);
    if (det < EPS && det > -EPS) return 0;
    if (n == 1) { out[0] = 1.0 / m[0]; return 1; }
    double temp[MAX_MATRIX_DIM * MAX_MATRIX_DIM];
    int i, j;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            get_cofactor(m, temp, i, j, n);
            out[j * n + i] = ((i + j) % 2 == 0 ? 1 : -1) * mat_det_general(temp, n - 1) / det;
        }
    }
    return 1;
}

double mat_trace(double* m, int n) {
    double sum = 0;
    int i;
    for (i = 0; i < n; i++) sum += m[i * n + i];
    return sum;
}

double mat_norm_frob(double* m, int rows, int cols) {
    double sum = 0;
    int i;
    for (i = 0; i < rows * cols; i++) sum += m[i] * m[i];
    return math_sqrt(sum);
}

int mat_lu_decomp(double* m, int n, double* l, double* u) {
    int i, j, k;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            l[i * n + j] = (i == j) ? 1.0 : 0.0;
            u[i * n + j] = 0.0;
        }
    }
    for (i = 0; i < n; i++) {
        for (j = i; j < n; j++) {
            double sum = 0;
            for (k = 0; k < i; k++) sum += l[i * n + k] * u[k * n + j];
            u[i * n + j] = m[i * n + j] - sum;
        }
        for (j = i + 1; j < n; j++) {
            double sum = 0;
            for (k = 0; k < i; k++) sum += l[j * n + k] * u[k * n + i];
            if (u[i * n + i] < EPS && u[i * n + i] > -EPS) return 0;
            l[j * n + i] = (m[j * n + i] - sum) / u[i * n + i];
        }
    }
    return 1;
}

void mat_identity(double* out, int n) {
    int i, j;
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++)
            out[i * n + j] = (i == j) ? 1.0 : 0.0;
}

void mat_scale(double* m, int rows, int cols, double s, double* out) {
    int i;
    for (i = 0; i < rows * cols; i++) out[i] = m[i] * s;
}

int mat_eigenvalues2(double a, double b, double c, double d, double* out) {
    double trace = a + d;
    double det = mat_det2(a, b, c, d);
    double disc = trace * trace - 4.0 * det;
    if (disc < 0) {
        out[0] = trace / 2.0;
        out[1] = math_sqrt(-disc) / 2.0;
        return 0;
    }
    out[0] = (trace + math_sqrt(disc)) / 2.0;
    out[1] = (trace - math_sqrt(disc)) / 2.0;
    return 1;
}
