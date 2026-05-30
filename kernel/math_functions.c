#include "math_functions.h"
#include "constants.h"

static double fact_int(int n);
static int is_odd(double x) { return math_mod(x, 2.0) >= 1.0; }

double math_sin(double x) {
    while (x > PI) x -= 2 * PI;
    while (x < -PI) x += 2 * PI;
    double term = x, sum = x;
    int i;
    for (i = 1; i < 20; i++) {
        term *= -x * x / ((2 * i) * (2 * i + 1));
        sum += term;
        if (term < 1e-15 && term > -1e-15) break;
    }
    return sum;
}

double math_cos(double x) {
    while (x > PI) x -= 2 * PI;
    while (x < -PI) x += 2 * PI;
    double term = 1.0, sum = 1.0;
    int i;
    for (i = 1; i < 20; i++) {
        term *= -x * x / ((2 * i - 1) * (2 * i));
        sum += term;
        if (term < 1e-15 && term > -1e-15) break;
    }
    return sum;
}

double math_tan(double x) {
    double c = math_cos(x);
    if (c < EPS && c > -EPS) return INF;
    return math_sin(x) / c;
}

double math_asin(double x) {
    if (x < -1.0 || x > 1.0) return NEGINF;
    if (x > 0.9999) return PI / 2.0 - 2.0 * (1.0 - x);
    if (x < -0.9999) return -PI / 2.0 + 2.0 * (1.0 + x);
    double term = x, sum = x;
    int i;
    for (i = 1; i < 20; i++) {
        term *= x * x * (2 * i - 1) * (2 * i - 1) / ((2 * i) * (2 * i + 1));
        sum += term;
    }
    return sum;
}

double math_acos(double x) {
    return PI / 2.0 - math_asin(x);
}

double math_atan(double x) {
    if (x > 1.0) return PI / 2.0 - math_atan(1.0 / x);
    if (x < -1.0) return -PI / 2.0 - math_atan(1.0 / x);
    double term = x, sum = x;
    int i;
    for (i = 1; i < 30; i++) {
        term *= -x * x * (2 * i - 1) / (2 * i + 1);
        sum += term;
    }
    return sum;
}

double math_atan2(double y, double x) {
    if (x > 0) return math_atan(y / x);
    if (x < 0 && y >= 0) return math_atan(y / x) + PI;
    if (x < 0 && y < 0) return math_atan(y / x) - PI;
    if (x == 0 && y > 0) return PI / 2.0;
    if (x == 0 && y < 0) return -PI / 2.0;
    return 0;
}

double math_sinh(double x) {
    double e = math_exp(x);
    return (e - 1.0 / e) / 2.0;
}

double math_cosh(double x) {
    double e = math_exp(x);
    return (e + 1.0 / e) / 2.0;
}

double math_tanh(double x) {
    double e2 = math_exp(2.0 * x);
    return (e2 - 1.0) / (e2 + 1.0);
}

double math_asinh(double x) {
    return math_ln(x + math_sqrt(x * x + 1.0));
}

double math_acosh(double x) {
    if (x < 1.0) return NEGINF;
    return math_ln(x + math_sqrt(x * x - 1.0));
}

double math_atanh(double x) {
    if (x <= -1.0 || x >= 1.0) return x > 0 ? INF : NEGINF;
    return 0.5 * math_ln((1.0 + x) / (1.0 - x));
}

double math_ln(double x) {
    if (x <= 0) return NEGINF;
    int exp = 0;
    while (x > 2.0) { x /= E; exp++; }
    while (x < 0.5) { x *= E; exp--; }
    x -= 1.0;
    double term = x, sum = x;
    int i;
    for (i = 2; i < 40; i++) {
        term *= -x * (i - 1) / i;
        sum += term;
    }
    return sum + exp;
}

double math_log(double x) {
    return math_ln(x) / LN10;
}

double math_log2(double x) {
    return math_ln(x) / LN2;
}

double math_log10(double x) {
    return math_log(x);
}

double math_exp(double x) {
    int n = (int)(x * 1.0);
    double frac = x - n;
    double term = 1.0, sum = 1.0;
    int i;
    for (i = 1; i < 30; i++) {
        term *= frac / i;
        sum += term;
    }
    if (n >= 0) {
        for (i = 0; i < n; i++) sum *= E;
    } else {
        for (i = 0; i < -n; i++) sum /= E;
    }
    return sum;
}

double math_pow(double base, double exp) {
    if (exp == 0.0) return 1.0;
    if (base <= 0) {
        if (exp == (int)exp) {
            double r = 1.0;
            int e = (int)(exp > 0 ? exp : -exp);
            int i;
            for (i = 0; i < e; i++) r *= base;
            return exp > 0 ? r : 1.0 / r;
        }
        return NEGINF;
    }
    return math_exp(exp * math_ln(base));
}

double math_sqrt(double x) {
    if (x < 0) return NEGINF;
    if (x == 0) return 0;
    double guess = x > 1 ? x : 1;
    int i;
    for (i = 0; i < 50; i++) {
        double new_guess = (guess + x / guess) / 2.0;
        double diff = new_guess - guess;
        if (diff < EPS && diff > -EPS) return new_guess;
        guess = new_guess;
    }
    return guess;
}

double math_cbrt(double x) {
    if (x == 0) return 0;
    double guess = x > 1 ? x : 1;
    int i;
    for (i = 0; i < 50; i++) {
        double new_guess = (2.0 * guess + x / (guess * guess)) / 3.0;
        double diff = new_guess - guess;
        if (diff < EPS && diff > -EPS) return new_guess;
        guess = new_guess;
    }
    return guess;
}

double math_abs(double x) {
    return x < 0 ? -x : x;
}

double math_floor(double x) {
    int n = (int)x;
    return (x >= 0 || x == n) ? (double)n : (double)(n - 1);
}

double math_ceil(double x) {
    int n = (int)x;
    return (x <= 0 || x == n) ? (double)n : (double)(n + 1);
}

double math_round(double x) {
    return (x >= 0) ? (double)(int)(x + 0.5) : (double)(int)(x - 0.5);
}

double math_sign(double x) {
    if (x > 0) return 1.0;
    if (x < 0) return -1.0;
    return 0.0;
}

static double fact_int(int n) {
    if (n <= 1) return 1.0;
    double r = 1.0;
    int i;
    for (i = 2; i <= n; i++) r *= i;
    return r;
}

double math_fact(double x) {
    int n = (int)x;
    if (n < 0 || x != n) return NEGINF;
    if (n > 170) return INF;
    return fact_int(n);
}

double math_gcd(double a, double b) {
    int na = (int)(a > 0 ? a : -a);
    int nb = (int)(b > 0 ? b : -b);
    if (na == 0) return (double)nb;
    if (nb == 0) return (double)na;
    int r;
    while (nb != 0) {
        r = na % nb;
        na = nb;
        nb = r;
    }
    return (double)na;
}

double math_lcm(double a, double b) {
    return math_abs(a * b) / math_gcd(a, b);
}

double math_hypot(double a, double b) {
    return math_sqrt(a * a + b * b);
}

double math_mod(double a, double b) {
    if (b == 0) return NEGINF;
    double r = a - (int)(a / b) * b;
    return r;
}

double math_rad(double deg) {
    return deg * DEG2RAD;
}

double math_deg(double rad) {
    return rad * RAD2DEG;
}

double math_nCr(double n, double r) {
    int nn = (int)n, rr = (int)r;
    if (nn < 0 || rr < 0 || rr > nn) return NEGINF;
    if (rr == 0 || rr == nn) return 1.0;
    if (rr > nn / 2) rr = nn - rr;
    double res = 1.0;
    int i;
    for (i = 1; i <= rr; i++) {
        res = res * (nn - rr + i) / i;
    }
    return res;
}

double math_nPr(double n, double r) {
    int nn = (int)n, rr = (int)r;
    if (nn < 0 || rr < 0 || rr > nn) return NEGINF;
    double res = 1.0;
    int i;
    for (i = 0; i < rr; i++) res *= (nn - i);
    return res;
}

double math_is_prime(double n) {
    int nn = (int)n;
    if (nn <= 1) return 0.0;
    if (nn <= 3) return 1.0;
    if (nn % 2 == 0) return 0.0;
    int i;
    for (i = 3; i * i <= nn; i += 2) {
        if (nn % i == 0) return 0.0;
    }
    return 1.0;
}

double math_phi(double n) {
    int nn = (int)n, result = nn, i;
    int temp = nn;
    for (i = 2; i * i <= temp; i++) {
        if (temp % i == 0) {
            while (temp % i == 0) temp /= i;
            result -= result / i;
        }
    }
    if (temp > 1) result -= result / temp;
    return (double)result;
}

double math_sigma(double n) {
    return n * (n + 1.0) / 2.0;
}

double math_delta(double n) {
    int nn = (int)n, i;
    double sum = 0;
    for (i = 1; i <= nn; i++) sum += i * i;
    return sum;
}

double math_gamma_func(double x) {
    if (x <= 0 && x == (int)x) return NEGINF;
    if (x < 0) return PI / (math_sin(PI * x) * math_gamma_func(1.0 - x));
    double g = 7;
    double c[] = {0.99999999999980993, 676.5203681218851, -1259.1392167224028, 771.32342877765313, -176.61502916214059, 12.507343278686905, -0.13857109526572012, 9.9843695780195716e-6, 1.5056327351493116e-7};
    x -= 1;
    double a = c[0];
    int i;
    for (i = 1; i < 9; i++) a += c[i] / (x + i);
    double t = x + g + 0.5;
    return math_sqrt(2 * PI) * math_pow(t, x + 0.5) * math_exp(-t) * a;
}

double math_erf_func(double x) {
    if (x < 0) return -math_erf_func(-x);
    double a[] = {0.254829592, -0.284496736, 1.421413741, -1.453152027, 1.061405429};
    double p = 0.3275911;
    double t = 1.0 / (1.0 + p * x);
    double y = 1.0 - (((((a[4] * t + a[3]) * t) + a[2]) * t + a[1]) * t + a[0]) * t * math_exp(-x * x);
    return y;
}

double math_zeta(double x) {
    if (x <= 0) {
        if (x == (int)x && !is_odd(x)) return 0;
        return NEGINF;
    }
    double sum = 0;
    int i;
    for (i = 1; i < 100000; i++) {
        double term = 1.0 / math_pow((double)i, x);
        sum += term;
        if (term < 1e-14) break;
    }
    return sum;
}

double math_fib(double n) {
    int nn = (int)n;
    if (nn <= 0) return 0;
    if (nn == 1) return 1;
    double phi_n = math_pow(PHI, (double)nn);
    double psi_n = math_pow(-1.0 / PHI, (double)nn);
    return (phi_n - psi_n) / math_sqrt(5.0);
}

double math_sinc(double x) {
    if (x < EPS && x > -EPS) return 1.0;
    return math_sin(x) / x;
}

double math_versin(double x) {
    return 1.0 - math_cos(x);
}

double math_coversin(double x) {
    return 1.0 - math_sin(x);
}

double math_vercos(double x) {
    return 1.0 + math_cos(x);
}

double math_covercos(double x) {
    return 1.0 + math_sin(x);
}

double math_exsec(double x) {
    double c = math_cos(x);
    if (c < EPS && c > -EPS) return INF;
    return 1.0 / c - 1.0;
}

double math_arcversin(double x) {
    return math_acos(1.0 - x);
}

double math_logbase(double base, double x) {
    return math_ln(x) / math_ln(base);
}

double math_sec(double x) {
    double c = math_cos(x);
    if (c < EPS && c > -EPS) return INF;
    return 1.0 / c;
}

double math_csc(double x) {
    double s = math_sin(x);
    if (s < EPS && s > -EPS) return INF;
    return 1.0 / s;
}

double math_cot(double x) {
    double s = math_sin(x);
    if (s < EPS && s > -EPS) return INF;
    return math_cos(x) / s;
}

double math_asec(double x) {
    if (x < 1.0 && x > -1.0) return NEGINF;
    return math_acos(1.0 / x);
}

double math_acsc(double x) {
    if (x < 1.0 && x > -1.0) return NEGINF;
    return math_asin(1.0 / x);
}

double math_acot(double x) {
    return PI / 2.0 - math_atan(x);
}

double math_sech(double x) {
    return 1.0 / math_cosh(x);
}

double math_csch(double x) {
    double s = math_sinh(x);
    if (s < EPS && s > -EPS) return INF;
    return 1.0 / s;
}

double math_coth(double x) {
    double t = math_tanh(x);
    if (t < EPS && t > -EPS) return INF;
    return 1.0 / t;
}

double math_j0(double x) {
    if (x < 0) x = -x;
    double sum = 0;
    int n;
    for (n = 0; n < 50; n++) {
        double term = math_pow(-1, n) * math_pow(x * x / 4, n) / (fact_int(n) * fact_int(n));
        sum += term;
        if (term < 1e-15 && term > -1e-15) break;
    }
    return sum;
}

double math_j1(double x) {
    double sum = 0;
    int n;
    for (n = 0; n < 50; n++) {
        double term = math_pow(-1, n) * math_pow(x / 2, 2 * n + 1) / (fact_int(n) * fact_int(n + 1));
        sum += term;
        if (term < 1e-15 && term > -1e-15) break;
    }
    return sum;
}

double math_y0(double x) {
    return (2.0 / PI) * math_ln(x / 2.0) * math_j0(x);
}

double math_y1(double x) {
    return (2.0 / PI) * math_ln(x / 2.0) * math_j1(x);
}

double math_lambertw(double x) {
    if (x < -1.0 / E) return NEGINF;
    double w = x < 1 ? x : math_ln(x);
    int i;
    for (i = 0; i < 50; i++) {
        double ew = math_exp(w);
        double w_next = w - (w * ew - x) / (ew * (w + 1) - (w + 2) * (w * ew - x) / (2 * w + 2));
        double diff = w_next - w;
        if (diff < 1e-12 && diff > -1e-12) return w_next;
        w = w_next;
    }
    return w;
}

double math_sinc_pi(double x) {
    if (x < EPS && x > -EPS) return 1.0;
    return math_sin(PI * x) / (PI * x);
}

double math_min_arr(double* arr, int n) {
    if (n <= 0) return 0;
    double m = arr[0];
    int i;
    for (i = 1; i < n; i++) if (arr[i] < m) m = arr[i];
    return m;
}

double math_max_arr(double* arr, int n) {
    if (n <= 0) return 0;
    double m = arr[0];
    int i;
    for (i = 1; i < n; i++) if (arr[i] > m) m = arr[i];
    return m;
}

double math_mean_arr(double* arr, int n) {
    if (n <= 0) return 0;
    return math_sum_arr(arr, n) / n;
}

double math_median_arr(double* arr, int n) {
    if (n <= 0) return 0;
    double temp[100];
    int i, j;
    for (i = 0; i < n && i < 100; i++) temp[i] = arr[i];
    int nn = n < 100 ? n : 100;
    for (i = 0; i < nn - 1; i++) {
        for (j = 0; j < nn - i - 1; j++) {
            double t;
            if (temp[j] > temp[j+1]) { t = temp[j]; temp[j] = temp[j+1]; temp[j+1] = t; }
        }
    }
    if (nn % 2 == 1) return temp[nn / 2];
    return (temp[nn/2 - 1] + temp[nn/2]) / 2.0;
}

double math_mode_arr(double* arr, int n) {
    if (n <= 0) return 0;
    double mode = arr[0];
    int max_count = 1, i;
    for (i = 0; i < n; i++) {
        int count = 1, j;
        for (j = i + 1; j < n; j++) if (arr[j] == arr[i]) count++;
        if (count > max_count) { max_count = count; mode = arr[i]; }
    }
    return mode;
}

double math_var_arr(double* arr, int n) {
    if (n <= 1) return 0;
    double mean = math_mean_arr(arr, n);
    double sum = 0;
    int i;
    for (i = 0; i < n; i++) sum += (arr[i] - mean) * (arr[i] - mean);
    return sum / (n - 1);
}

double math_stddev_arr(double* arr, int n) {
    return math_sqrt(math_var_arr(arr, n));
}

double math_range_arr(double* arr, int n) {
    return math_max_arr(arr, n) - math_min_arr(arr, n);
}

double math_sum_arr(double* arr, int n) {
    double sum = 0;
    int i;
    for (i = 0; i < n; i++) sum += arr[i];
    return sum;
}

double math_prod_arr(double* arr, int n) {
    double prod = 1;
    int i;
    for (i = 0; i < n; i++) prod *= arr[i];
    return prod;
}

static int is_prime_int(int n) {
    if (n <= 1) return 0;
    if (n <= 3) return 1;
    if (n % 2 == 0) return 0;
    int i;
    for (i = 3; i * i <= n; i += 2)
        if (n % i == 0) return 0;
    return 1;
}

double math_next_prime(double n) {
    int nn = (int)n;
    if (nn < 2) return 2.0;
    if (nn == 2) return 2.0;
    if (nn % 2 == 0) nn++;
    while (!is_prime_int(nn)) nn += 2;
    return (double)nn;
}

double math_prev_prime(double n) {
    int nn = (int)n;
    if (nn <= 2) return 2.0;
    if (nn % 2 == 0) nn--;
    while (nn > 2 && !is_prime_int(nn)) nn -= 2;
    return (double)(nn < 2 ? 2 : nn);
}

double math_twin_prime(double n) {
    int nn = (int)n;
    if (!is_prime_int(nn)) return 0.0;
    if (is_prime_int(nn - 2) || is_prime_int(nn + 2)) return 1.0;
    return 0.0;
}

double math_divisor_count(double n) {
    int nn = (int)(n > 0 ? n : -n);
    if (nn <= 0) return 0;
    if (nn == 1) return 1.0;
    int count = 2, i;
    for (i = 2; i * i <= nn; i++) {
        if (nn % i == 0) {
            count++;
            if (i * i != nn) count++;
        }
    }
    return (double)count;
}

double math_divisor_sum(double n) {
    int nn = (int)(n > 0 ? n : -n);
    if (nn <= 0) return 0;
    double sum = 1.0 + (double)(nn > 1 ? nn : 0);
    int i;
    for (i = 2; i * i <= nn; i++) {
        if (nn % i == 0) {
            sum += i;
            if (i * i != nn) sum += nn / i;
        }
    }
    return sum;
}

double math_digit_sum(double n) {
    int nn = (int)(n > 0 ? n : -n);
    int sum = 0;
    while (nn > 0) { sum += nn % 10; nn /= 10; }
    return (double)sum;
}

double math_is_palindrome(double n) {
    int nn = (int)(n > 0 ? n : -n);
    int rev = 0, orig = nn;
    while (nn > 0) { rev = rev * 10 + nn % 10; nn /= 10; }
    return (orig == rev) ? 1.0 : 0.0;
}

double math_moebius(double n) {
    int nn = (int)n;
    if (nn <= 0) return 0;
    if (nn == 1) return 1.0;
    int p = 0, i;
    for (i = 2; i * i <= nn; i++) {
        if (nn % i == 0) {
            int cnt = 0;
            while (nn % i == 0) { nn /= i; cnt++; }
            if (cnt > 1) return 0.0;
            p++;
        }
    }
    if (nn > 1) p++;
    return (p % 2 == 0) ? 1.0 : -1.0;
}

double math_omega(double n) {
    int nn = (int)n, cnt = 0, i;
    if (nn <= 0) return 0;
    for (i = 2; i * i <= nn; i++) {
        if (nn % i == 0) {
            cnt++;
            while (nn % i == 0) nn /= i;
        }
    }
    if (nn > 1) cnt++;
    return (double)cnt;
}

double math_big_omega(double n) {
    int nn = (int)n, cnt = 0, i;
    if (nn <= 0) return 0;
    for (i = 2; i * i <= nn; i++) {
        while (nn % i == 0) { nn /= i; cnt++; }
    }
    if (nn > 1) cnt++;
    return (double)cnt;
}

double math_radical(double n) {
    int nn = (int)n, prod = 1, i;
    if (nn <= 0) return 0;
    if (nn == 1) return 1.0;
    for (i = 2; i * i <= nn; i++) {
        if (nn % i == 0) {
            prod *= i;
            while (nn % i == 0) nn /= i;
        }
    }
    if (nn > 1) prod *= nn;
    return (double)prod;
}

double math_is_perfect(double n) {
    int nn = (int)n;
    if (nn < 2) return 0.0;
    double sum = 1.0;
    int i;
    for (i = 2; i * i <= nn; i++) {
        if (nn % i == 0) {
            sum += i;
            if (i * i != nn) sum += nn / i;
        }
    }
    return (sum == (double)nn) ? 1.0 : 0.0;
}

double math_is_abundant(double n) {
    int nn = (int)n;
    if (nn < 2) return 0.0;
    double sum = 1.0;
    int i;
    for (i = 2; i * i <= nn; i++) {
        if (nn % i == 0) {
            sum += i;
            if (i * i != nn) sum += nn / i;
        }
    }
    return (sum > (double)nn) ? 1.0 : 0.0;
}

double math_is_deficient(double n) {
    int nn = (int)n;
    if (nn < 2) return 0.0;
    double sum = 1.0;
    int i;
    for (i = 2; i * i <= nn; i++) {
        if (nn % i == 0) {
            sum += i;
            if (i * i != nn) sum += nn / i;
        }
    }
    return (sum < (double)nn) ? 1.0 : 0.0;
}

double math_carmichael(double n) {
    int nn = (int)n, result = 1, i;
    if (nn <= 1) return 1.0;
    int temp = nn;
    for (i = 2; i * i <= temp; i++) {
        if (temp % i == 0) {
            int pk = 1, cnt = 0;
            while (temp % i == 0) { temp /= i; pk *= i; cnt++; }
            int lambda_pk;
            if (i == 2 && cnt >= 3) lambda_pk = pk / 2;
            else if (i == 2 && cnt >= 2) lambda_pk = 2;
            else if (i == 2) lambda_pk = 1;
            else lambda_pk = pk - pk / i;
            if (result == 1) result = lambda_pk;
            else {
                int a = result, b = lambda_pk, t;
                while (b != 0) { t = b; b = a % b; a = t; }
                result = result / a * lambda_pk;
            }
        }
    }
    if (temp > 1) {
        int lambda_p = temp - 1;
        if (result == 1) result = lambda_p;
        else {
            int a = result, b = lambda_p, t;
            while (b != 0) { t = b; b = a % b; a = t; }
            result = result / a * lambda_p;
        }
    }
    return (double)result;
}

double math_is_semiprime(double n) {
    int nn = (int)n, cnt = 0, i;
    if (nn <= 1) return 0.0;
    for (i = 2; i * i <= nn && cnt < 3; i++) {
        while (nn % i == 0) { nn /= i; cnt++; }
        if (cnt > 2) return 0.0;
    }
    if (nn > 1) cnt++;
    return (cnt == 2) ? 1.0 : 0.0;
}

double math_is_squarefree(double n) {
    int nn = (int)n, i;
    if (nn <= 0) return 0.0;
    for (i = 2; i * i <= nn; i++) {
        if (nn % i == 0) {
            nn /= i;
            if (nn % i == 0) return 0.0;
        }
    }
    return 1.0;
}

double math_geometric_mean_arr(double* arr, int n) {
    if (n <= 0) return 0;
    double prod = 1.0;
    int i;
    for (i = 0; i < n; i++) {
        if (arr[i] <= 0) return NEGINF;
        prod *= arr[i];
    }
    return math_pow(prod, 1.0 / n);
}

double math_harmonic_mean_arr(double* arr, int n) {
    if (n <= 0) return 0;
    double sum = 0;
    int i;
    for (i = 0; i < n; i++) {
        if (arr[i] <= 0) return NEGINF;
        sum += 1.0 / arr[i];
    }
    return (double)n / sum;
}

double math_quadratic_mean_arr(double* arr, int n) {
    if (n <= 0) return 0;
    double sum = 0;
    int i;
    for (i = 0; i < n; i++) sum += arr[i] * arr[i];
    return math_sqrt(sum / n);
}

double math_skewness_arr(double* arr, int n) {
    if (n < 3) return 0;
    double mean = math_mean_arr(arr, n);
    double m2 = 0, m3 = 0;
    int i;
    for (i = 0; i < n; i++) {
        double d = arr[i] - mean;
        m2 += d * d;
        m3 += d * d * d;
    }
    m2 /= n; m3 /= n;
    double s3 = math_pow(math_sqrt(m2), 3);
    if (s3 < 1e-15) return 0;
    return m3 / s3;
}

double math_kurtosis_arr(double* arr, int n) {
    if (n < 4) return 0;
    double mean = math_mean_arr(arr, n);
    double m2 = 0, m4 = 0;
    int i;
    for (i = 0; i < n; i++) {
        double d = arr[i] - mean;
        m2 += d * d;
        m4 += d * d * d * d;
    }
    m2 /= n; m4 /= n;
    double v2 = m2 * m2;
    if (v2 < 1e-15) return 0;
    return m4 / v2 - 3.0;
}

double math_sawtooth(double x) {
    double t = x / TAU;
    t = t - math_floor(t);
    return t;
}

double math_square_wave(double x) {
    double t = x / TAU;
    t = t - math_floor(t);
    return t < 0.5 ? 1.0 : -1.0;
}

double math_triangle_wave(double x) {
    double t = x / TAU;
    t = t - math_floor(t);
    return 4.0 * (t < 0.5 ? t : 1.0 - t) - 1.0;
}

double math_dist2(double x1, double y1, double x2, double y2) {
    double dx = x2 - x1, dy = y2 - y1;
    return math_sqrt(dx * dx + dy * dy);
}

double math_dist3(double x1, double y1, double z1, double x2, double y2, double z2) {
    double dx = x2 - x1, dy = y2 - y1, dz = z2 - z1;
    return math_sqrt(dx * dx + dy * dy + dz * dz);
}

double math_heron(double a, double b, double c) {
    if (a <= 0 || b <= 0 || c <= 0) return NEGINF;
    double s = (a + b + c) / 2.0;
    double area = s * (s - a) * (s - b) * (s - c);
    if (area <= 0) return 0;
    return math_sqrt(area);
}

double math_circle_area(double r) {
    if (r < 0) return NEGINF;
    return PI * r * r;
}

double math_circle_circ(double r) {
    if (r < 0) return NEGINF;
    return 2.0 * PI * r;
}

double math_sphere_vol(double r) {
    if (r < 0) return NEGINF;
    return 4.0 / 3.0 * PI * r * r * r;
}

double math_sphere_sa(double r) {
    if (r < 0) return NEGINF;
    return 4.0 * PI * r * r;
}

double math_f_to_c(double f) {
    return (f - 32.0) * 5.0 / 9.0;
}

double math_c_to_f(double c) {
    return c * 9.0 / 5.0 + 32.0;
}

double math_km_to_mi(double km) {
    return km * 0.621371192;
}

double math_mi_to_km(double mi) {
    return mi * 1.609344;
}

double math_kg_to_lb(double kg) {
    return kg * 2.20462262;
}

double math_lb_to_kg(double lb) {
    return lb * 0.45359237;
}

double math_m_to_ft(double m) {
    return m * 3.2808399;
}

double math_ft_to_m(double ft) {
    return ft * 0.3048;
}

double math_l_to_gal(double l) {
    return l * 0.264172052;
}

double math_gal_to_l(double gal) {
    return gal * 3.78541178;
}

double math_in_to_cm(double in) {
    return in * 2.54;
}

double math_cm_to_in(double cm) {
    return cm * 0.393700787;
}

double math_erfc(double x) {
    return 1.0 - math_erf_func(x);
}

double math_beta_func(double a, double b) {
    if (a <= 0 || b <= 0) return NEGINF;
    return math_gamma_func(a) * math_gamma_func(b) / math_gamma_func(a + b);
}

double math_logistic(double x) {
    return 1.0 / (1.0 + math_exp(-x));
}

double math_softplus(double x) {
    return math_ln(1.0 + math_exp(x));
}

double math_swish(double x) {
    return x * math_logistic(x);
}

double math_gudermann(double x) {
    return 2.0 * math_atan(math_exp(x)) - PI / 2.0;
}

double math_inv_erf(double x) {
    if (x < -1.0 || x > 1.0) return NEGINF;
    if (x == 0) return 0;
    int neg = (x < 0) ? 1 : 0;
    if (neg) x = -x;
    double t = math_ln(1.0 - x * x);
    double w = 2.0 / PI + t / 2.0;
    double p = math_sqrt(w * w - t / math_ln(2.0));
    double result = math_sqrt(p - w);
    int i;
    for (i = 0; i < 5; i++) {
        double e = math_erf_func(result) - x;
        result -= e / (2.0 / math_sqrt(PI) * math_exp(-result * result));
    }
    return neg ? -result : result;
}

double math_dot3(double ax, double ay, double az, double bx, double by, double bz) {
    return ax * bx + ay * by + az * bz;
}

double math_norm2(double x, double y) {
    return math_sqrt(x * x + y * y);
}

double math_norm(double x, double y, double z) {
    return math_sqrt(x * x + y * y + z * z);
}

static unsigned long rng_seed = 12345;

void math_srand(double seed) {
    rng_seed = (unsigned long)(seed > 0 ? seed : -seed) + 1;
}

double math_random(double max) {
    if (max <= 0) return 0;
    rng_seed = rng_seed * 1103515245 + 12345;
    double r = (double)((rng_seed >> 16) & 0x7FFF) / 32768.0;
    return r * max;
}

double math_rand_range(double min, double max) {
    if (min >= max) return min;
    return min + math_random(max - min);
}

void math_cross_print(double ax, double ay, double az, double bx, double by, double bz) {
    extern void kernel_printf(const char* fmt, ...);
    double cx = ay * bz - az * by;
    double cy = az * bx - ax * bz;
    double cz = ax * by - ay * bx;
    kernel_printf("  (%f, %f, %f)\n", cx, cy, cz);
}

void math_normalize_print(double x, double y, double z) {
    extern void kernel_printf(const char* fmt, ...);
    double len = math_sqrt(x * x + y * y + z * z);
    if (len < 1e-15) { kernel_printf("  (0, 0, 0)\n"); return; }
    kernel_printf("  (%f, %f, %f) |len=%f|\n", x/len, y/len, z/len, len);
}

double math_solve_quad(double a, double b, double c) {
    extern void kernel_printf(const char* fmt, ...);
    if (a == 0) return NEGINF;
    double disc = b * b - 4.0 * a * c;
    if (disc < 0) {
        double re = -b / (2.0 * a);
        double im = math_sqrt(-disc) / (2.0 * a);
        kernel_printf("  x1 = %f + %fi, x2 = %f - %fi\n", re, im, re, im);
        return disc;
    }
    double x1 = (-b + math_sqrt(disc)) / (2.0 * a);
    double x2 = (-b - math_sqrt(disc)) / (2.0 * a);
    kernel_printf("  x1 = %f, x2 = %f\n", x1, x2);
    return disc;
}

double math_solve_cubic(double a, double b, double c, double d) {
    extern void kernel_printf(const char* fmt, ...);
    if (a == 0) return math_solve_quad(b, c, d);
    double p = (3.0 * a * c - b * b) / (3.0 * a * a);
    double q = (2.0 * b * b * b - 9.0 * a * b * c + 27.0 * a * a * d) / (27.0 * a * a * a);
    double disc = q * q / 4.0 + p * p * p / 27.0;
    if (disc > 0) {
        double u = math_cbrt(-q / 2.0 + math_sqrt(disc));
        double v = math_cbrt(-q / 2.0 - math_sqrt(disc));
        double x1 = u + v - b / (3.0 * a);
        kernel_printf("  x1 = %f (real root)\n", x1);
    } else if (disc == 0) {
        double u = math_cbrt(-q / 2.0);
        double x1 = 2.0 * u - b / (3.0 * a);
        double x2 = -u - b / (3.0 * a);
        kernel_printf("  x1 = %f, x2 = %f (double root)\n", x1, x2);
    } else {
        double r = math_sqrt(-p * p * p / 27.0);
        double theta = math_acos(-q / (2.0 * r));
        double s = 2.0 * math_cbrt(r);
        double x1 = s * math_cos(theta / 3.0) - b / (3.0 * a);
        double x2 = s * math_cos((theta + 2.0 * PI) / 3.0) - b / (3.0 * a);
        double x3 = s * math_cos((theta + 4.0 * PI) / 3.0) - b / (3.0 * a);
        kernel_printf("  x1 = %f, x2 = %f, x3 = %f\n", x1, x2, x3);
    }
    return disc;
}

double math_bernoulli(double n) {
    int nn = (int)n;
    if (nn < 0) return NEGINF;
    if (nn == 0) return 1.0;
    if (nn == 1) return -0.5;
    if (nn % 2 == 1) return 0.0;
    static double b[] = {1.0/6, -1.0/30, 1.0/42, -1.0/30, 5.0/66, -691.0/2730, 7.0/6, -3617.0/510, 43867.0/798, -174611.0/330};
    int idx = (nn - 2) / 2;
    if (idx < 0) return 0;
    if (idx < 10) return b[idx];
    return 0;
}

double math_ln_gamma(double x) {
    if (x <= 0) return NEGINF;
    double g = 7;
    double c[] = {0.99999999999980993, 676.5203681218851, -1259.1392167224028, 771.32342877765313, -176.61502916214059, 12.507343278686905, -0.13857109526572012, 9.9843695780195716e-6, 1.5056327351493116e-7};
    x -= 1;
    double a = c[0];
    int i;
    for (i = 1; i < 9; i++) a += c[i] / (x + i);
    double t = x + g + 0.5;
    return (x + 0.5) * math_ln(t) - t + LNSQRT2PI + math_ln(a);
}

double math_bessel_jn(int n, double x) {
    if (n < 0) n = -n;
    double sum = 0;
    int k;
    for (k = 0; k < 50; k++) {
        double num = math_pow(-1, k) * math_pow(x / 2.0, 2 * k + n);
        double den = math_fact((double)k) * math_gamma_func((double)(k + n + 1));
        if (den < EPS && den > -EPS) break;
        sum += num / den;
        if (num / den < 1e-15 && num / den > -1e-15) break;
    }
    return sum;
}

double math_elliptic_k(double k) {
    if (k * k >= 1) return INF;
    double sum = 1.0, term = 1.0;
    int n;
    for (n = 1; n < 30; n++) {
        term *= (2.0 * n - 1) / (2.0 * n) * k;
        term *= (2.0 * n - 1) / (2.0 * n) * k;
        sum += term * term;
        if (term < 1e-15) break;
    }
    return PI / 2.0 * sum;
}

double math_agm(double a, double b) {
    if (a <= 0 || b <= 0) return NEGINF;
    int i;
    for (i = 0; i < 50; i++) {
        double a1 = (a + b) / 2.0;
        double b1 = math_sqrt(a * b);
        double diff = a - b;
        if (diff < EPS && diff > -EPS) return a;
        a = a1; b = b1;
    }
    return a;
}

double math_continued_frac(double* arr, int n) {
    if (n <= 0) return 0;
    double result = arr[n - 1];
    int i;
    for (i = n - 2; i >= 0; i--) {
        if (result == 0) result = arr[i];
        else result = arr[i] + 1.0 / result;
    }
    return result;
}

double math_einstein(double x) {
    if (x < 0) return NEGINF;
    double sum = 0, term = x;
    int n;
    for (n = 1; n < 50; n++) {
        term *= x / (n + 1);
        sum += term / (n * (n + 1));
        if (term < 1e-15) break;
    }
    return sum;
}

double math_fresnel_s(double x) {
    if (x == 0) return 0;
    if (x < 0) return -math_fresnel_s(-x);
    double sum = 0, term = x;
    int n;
    for (n = 0; n < 30; n++) {
        double sign = (n % 2 == 0) ? 1.0 : -1.0;
        double num = math_pow(x, 4 * n + 3);
        double den = (4 * n + 3) * math_fact((double)(2 * n + 1));
        term = sign * num / den;
        sum += term;
        if (term < 1e-15 && term > -1e-15) break;
    }
    return sum;
}

double math_fresnel_c(double x) {
    if (x == 0) return 0;
    if (x < 0) return -math_fresnel_c(-x);
    double sum = 0, term = x;
    int n;
    for (n = 0; n < 30; n++) {
        double sign = (n % 2 == 0) ? 1.0 : -1.0;
        double num = math_pow(x, 4 * n + 1);
        double den = (4 * n + 1) * math_fact((double)(2 * n));
        term = sign * num / den;
        sum += term;
        if (term < 1e-15 && term > -1e-15) break;
    }
    return sum;
}

double math_dirichlet_eta(double x) {
    double sum = 0;
    int i;
    for (i = 1; i < 100000; i++) {
        double term = math_pow(-1.0, (double)(i - 1)) / math_pow((double)i, x);
        sum += term;
        if (term < 1e-14 && term > -1e-14) break;
    }
    return sum;
}

double math_riemann_xi(double x) {
    if (x <= 0) return NEGINF;
    if (x == 0.5) {
        double s = 0.5;
        return 0.5 * s * (s - 1) * math_pow(PI, -s / 2.0) * math_gamma_func(s / 2.0) * math_zeta(s);
    }
    return 0.5 * x * (x - 1.0) * math_pow(PI, -x / 2.0) * math_gamma_func(x / 2.0) * math_zeta(x);
}

double math_digamma(double x) {
    if (x <= 0 && x == (int)x) return NEGINF;
    if (x < 0) return math_digamma(x + 1.0) - 1.0 / x;
    double r = 0;
    while (x < 10) { r -= 1.0 / x; x += 1.0; }
    double inv = 1.0 / (x * x);
    r += math_ln(x) - 1.0 / (2.0 * x) - inv / 12.0 + inv * inv / 120.0 - inv * inv * inv / 252.0;
    return r;
}

double math_trigamma(double x) {
    if (x <= 0 && x == (int)x) return INF;
    double r = 0;
    while (x < 10) { r += 1.0 / (x * x); x += 1.0; }
    double inv = 1.0 / (x * x);
    r += 1.0 / x + inv / 2.0 + inv * inv / 6.0 - inv * inv * inv / 30.0 + inv * inv * inv * inv / 42.0;
    return r;
}

double math_polygamma(int n, double x) {
    if (n <= 0) return math_digamma(x);
    if (n == 1) return math_trigamma(x);
    return 0;
}

double math_zeta_deriv(double x) {
    double h = 1e-6;
    return (math_zeta(x + h) - math_zeta(x - h)) / (2.0 * h);
}
