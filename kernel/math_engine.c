#include "kernel.h"
#include "constants.h"
#include "math_functions.h"
#include "math_engine.h"
#include "graphics.h"

char history[MAX_HISTORY][MAX_LINE];
int hist_count = 0;
int error_occurred = 0;

typedef struct {
    double values[MAX_VARS];
    char names[MAX_VARS][32];
    int count;
} VarTable;

static VarTable var_table;

typedef enum {
    TOK_NUMBER, TOK_IDENT, TOK_FUNC, TOK_PLUS, TOK_MINUS, TOK_MUL, TOK_DIV,
    TOK_POW, TOK_MOD, TOK_LPAREN, TOK_RPAREN, TOK_COMMA, TOK_ASSIGN,
    TOK_EQ, TOK_NEQ, TOK_LT, TOK_GT, TOK_LE, TOK_GE, TOK_AND, TOK_OR, TOK_NOT,
    TOK_FACTORIAL, TOK_END
} TokenType;

typedef struct {
    char text[32];
    TokenType type;
    double value;
} Token;

static Token tokens[MAX_TOKENS];
static int token_count, token_pos;
static const char* input_str;

static int str_cmp(const char* a, const char* b) {
    while (*a && *b && *a == *b) { a++; b++; }
    return *a - *b;
}

static int str_ncmp(const char* a, const char* b, int n) {
    int i;
    for (i = 0; i < n && a[i] && b[i]; i++)
        if (a[i] != b[i]) return a[i] - b[i];
    if (i < n) return a[i] - b[i];
    return 0;
}

static int str_len(const char* s) {
    int l = 0;
    while (*s++) l++;
    return l;
}

static int is_digit_c(char c) { return c >= '0' && c <= '9'; }
static int is_alpha_c(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
static int is_alnum_c(char c) { return is_alpha_c(c) || is_digit_c(c); }

static double find_var(const char* name) {
    int i;
    for (i = 0; i < var_table.count; i++)
        if (str_cmp(var_table.names[i], name) == 0)
            return var_table.values[i];
    int j;
    for (j = 0; j < NUM_CONSTANTS; j++)
        if (str_cmp(constant_names[j], name) == 0)
            return constant_values[j];
    error_occurred = 1;
    kernel_printf("  Error: undefined variable '%s'\n", name);
    return 0;
}

static void set_var(const char* name, double val) {
    int i;
    for (i = 0; i < var_table.count; i++)
        if (str_cmp(var_table.names[i], name) == 0) {
            var_table.values[i] = val;
            return;
        }
    if (var_table.count < MAX_VARS) {
        int j;
        for (j = 0; name[j] && j < 31; j++)
            var_table.names[var_table.count][j] = name[j];
        var_table.names[var_table.count][j] = 0;
        var_table.values[var_table.count] = val;
        var_table.count++;
    }
}

static int is_constant_name(const char* name) {
    int j;
    for (j = 0; j < NUM_CONSTANTS; j++)
        if (str_cmp(constant_names[j], name) == 0)
            return 1;
    return 0;
}

void list_variables(void) {
    int i;
    kernel_set_color(11, 0);
    kernel_println("  Constants:");
    kernel_set_color(7, 0);
    for (i = 0; i < NUM_CONSTANTS; i++)
        kernel_printf("    %s = %.10f\n", constant_names[i], constant_values[i]);
    if (var_table.count > 0) {
        kernel_set_color(14, 0);
        kernel_println("  User Variables:");
        kernel_set_color(7, 0);
        for (i = 0; i < var_table.count; i++)
            kernel_printf("    %s = %.10f\n", var_table.names[i], var_table.values[i]);
    }
}

void add_history(const char* expr) {
    if (hist_count < MAX_HISTORY) {
        int i;
        for (i = 0; expr[i] && i < MAX_LINE - 1; i++)
            history[hist_count][i] = expr[i];
        history[hist_count][i] = 0;
        hist_count++;
    }
}

static double factorial_op(double n) {
    int nn = (int)n;
    if (nn < 0) return NEGINF;
    if (nn > 170) return INF;
    if (nn <= 1) return 1.0;
    double r = 1.0;
    for (int i = 2; i <= nn; i++) r *= i;
    return r;
}

static void add_token(TokenType type, const char* text, double val) {
    if (token_count >= MAX_TOKENS) return;
    tokens[token_count].type = type;
    tokens[token_count].value = val;
    int i;
    for (i = 0; text[i] && i < 31; i++)
        tokens[token_count].text[i] = text[i];
    tokens[token_count].text[i] = 0;
    token_count++;
}

static int is_func_name(const char* name) {
    const char* funcs[] = {
        "sin","cos","tan","asin","acos","atan","atan2",
        "sinh","cosh","tanh","asinh","acosh","atanh",
        "ln","log","log2","log10","logb",
        "exp","pow","sqrt","cbrt",
        "abs","floor","ceil","round","sign",
        "fact","nCr","nPr","gcd","lcm",
        "min","max","mean","median","mode",
        "stddev","var","range","sum","prod",
        "is_prime","phi","sigma","delta","fib",
        "gamma","erf","zeta",
        "hypot","mod","rad","deg",
        "deriv","integ","sumto","prodto","limit",
        "det2","det3","inv2","inv3",
        "sec","csc","cot","asec","acsc","acot",
        "sech","csch","coth",
        "versin","coversin","vercos","covercos","exsec",
        "arcversin","sinc",
        "besselj0","besselj1","lambertw",
        "next_prime","prev_prime","twin_prime",
        "divisor_count","divisor_sum","digit_sum",
        "is_palindrome","moebius","omega","big_omega",
        "radical","is_perfect","is_abundant","is_deficient",
        "carmichael","is_semiprime","is_squarefree",
        "geometric_mean","harmonic_mean","quadratic_mean",
        "skewness","kurtosis",
        "sawtooth","square_wave","triangle_wave",
        "dist2","dist3","heron",
        "circle_area","circle_circ","sphere_vol","sphere_sa",
        "f_to_c","c_to_f","km_to_mi","mi_to_km",
        "kg_to_lb","lb_to_kg","m_to_ft","ft_to_m",
        "l_to_gal","gal_to_l","in_to_cm","cm_to_in",
        "erfc","beta_func","logistic","softplus","swish",
        "gudermann","inv_erf","bernoulli","ln_gamma",
        "bessel_jn","elliptic_k","agm","einstein",
        "fresnel_s","fresnel_c","dirichlet_eta","riemann_xi",
        "digamma","trigamma","polygamma","zeta_deriv",
        "dot3","norm","norm2",
        "cross","normalize",
        "random","rand_range","srand",
        "solve_quad","solve_cubic",
        "continued_frac",
        "plot", 0
    };
    for (int i = 0; funcs[i]; i++)
        if (str_cmp(funcs[i], name) == 0) return 1;
    return 0;
}

static void tokenize(void) {
    token_count = 0;
    token_pos = 0;
    const char* p = input_str;

    while (*p) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;

        if (is_digit_c(*p) || (*p == '.' && is_digit_c(*(p+1)))) {
            double val = 0;
            while (is_digit_c(*p)) { val = val * 10 + (*p - '0'); p++; }
            if (*p == '.') {
                p++;
                double frac = 1.0;
                while (is_digit_c(*p)) { frac /= 10.0; val += (*p - '0') * frac; p++; }
            }
            if (*p == 'e' || *p == 'E') {
                p++;
                int neg = 0;
                if (*p == '-') { neg = 1; p++; }
                if (*p == '+') p++;
                int exp = 0;
                while (is_digit_c(*p)) { exp = exp * 10 + (*p - '0'); p++; }
                while (exp-- > 0) { if (neg) val /= 10.0; else val *= 10.0; }
            }
            add_token(TOK_NUMBER, "", val);
        }
        else if (is_alpha_c(*p) || *p == '_') {
            char name[32];
            int i = 0;
            while (is_alnum_c(*p) || *p == '_') { name[i++] = *p++; if (i >= 31) break; }
            name[i] = 0;
            if (is_func_name(name)) add_token(TOK_FUNC, name, 0);
            else add_token(TOK_IDENT, name, 0);
        }
        else {
            switch (*p) {
                case '+': add_token(TOK_PLUS, "+", 0); p++; break;
                case '-': add_token(TOK_MINUS, "-", 0); p++; break;
                case '*': add_token(TOK_MUL, "*", 0); p++; break;
                case '/': add_token(TOK_DIV, "/", 0); p++; break;
                case '^': add_token(TOK_POW, "^", 0); p++; break;
                case '%': add_token(TOK_MOD, "%", 0); p++; break;
                case '(': add_token(TOK_LPAREN, "(", 0); p++; break;
                case ')': add_token(TOK_RPAREN, ")", 0); p++; break;
                case ',': add_token(TOK_COMMA, ",", 0); p++; break;
                case '!':
                    if (*(p+1) == '=') { add_token(TOK_NEQ, "!=", 0); p += 2; }
                    else { add_token(TOK_FACTORIAL, "!", 0); p++; }
                    break;
                case '=':
                    if (*(p+1) == '=') { add_token(TOK_EQ, "==", 0); p += 2; }
                    else { add_token(TOK_ASSIGN, "=", 0); p++; }
                    break;
                case '<':
                    if (*(p+1) == '=') { add_token(TOK_LE, "<=", 0); p += 2; }
                    else { add_token(TOK_LT, "<", 0); p++; }
                    break;
                case '>':
                    if (*(p+1) == '=') { add_token(TOK_GE, ">=", 0); p += 2; }
                    else { add_token(TOK_GT, ">", 0); p++; }
                    break;
                case '&':
                    if (*(p+1) == '&') { add_token(TOK_AND, "&&", 0); p += 2; }
                    else p++;
                    break;
                case '|':
                    if (*(p+1) == '|') { add_token(TOK_OR, "||", 0); p += 2; }
                    else p++;
                    break;
                default: p++; break;
            }
        }
    }
    add_token(TOK_END, "", 0);
}

static Token peek(void) { return tokens[token_pos]; }
static Token advance(void) { return tokens[token_pos++]; }

static double parse_expr(void);

static double parse_primary(void) {
    Token t = advance();
    switch (t.type) {
        case TOK_NUMBER:
            return t.value;
        case TOK_IDENT: {
            double val = find_var(t.text);
            if (error_occurred) return 0;
            if (peek().type == TOK_LPAREN) {
                advance();
                while (peek().type != TOK_RPAREN && peek().type != TOK_END) {
                    parse_expr();
                    if (peek().type == TOK_COMMA) advance();
                }
                if (peek().type == TOK_RPAREN) advance();
            }
            return val;
        }
        case TOK_FUNC: {
            char func_name[32];
            int i;
            for (i = 0; t.text[i]; i++) func_name[i] = t.text[i];
            func_name[i] = 0;

            if (str_cmp(func_name, "plot") == 0) {
                kernel_println("  Error: use 'plot(f,a,b)' as command");
                error_occurred = 1;
                return 0;
            }

            if (peek().type != TOK_LPAREN) {
                error_occurred = 1;
                kernel_printf("  Error: expected '(' after '%s'\n", func_name);
                return 0;
            }
            advance();

            double args[20];
            int arg_count = 0;
            while (peek().type != TOK_RPAREN && peek().type != TOK_END) {
                args[arg_count++] = parse_expr();
                if (peek().type == TOK_COMMA) advance();
            }
            if (peek().type == TOK_RPAREN) advance();

            if (str_cmp(func_name, "sin") == 0) return math_sin(args[0]);
            if (str_cmp(func_name, "cos") == 0) return math_cos(args[0]);
            if (str_cmp(func_name, "tan") == 0) return math_tan(args[0]);
            if (str_cmp(func_name, "asin") == 0) return math_asin(args[0]);
            if (str_cmp(func_name, "acos") == 0) return math_acos(args[0]);
            if (str_cmp(func_name, "atan") == 0) return math_atan(args[0]);
            if (str_cmp(func_name, "atan2") == 0) return math_atan2(args[0], args[1]);
            if (str_cmp(func_name, "sinh") == 0) return math_sinh(args[0]);
            if (str_cmp(func_name, "cosh") == 0) return math_cosh(args[0]);
            if (str_cmp(func_name, "tanh") == 0) return math_tanh(args[0]);
            if (str_cmp(func_name, "asinh") == 0) return math_asinh(args[0]);
            if (str_cmp(func_name, "acosh") == 0) return math_acosh(args[0]);
            if (str_cmp(func_name, "atanh") == 0) return math_atanh(args[0]);
            if (str_cmp(func_name, "ln") == 0) return math_ln(args[0]);
            if (str_cmp(func_name, "log") == 0) return math_log(args[0]);
            if (str_cmp(func_name, "log2") == 0) return math_log2(args[0]);
            if (str_cmp(func_name, "log10") == 0) return math_log10(args[0]);
            if (str_cmp(func_name, "logb") == 0) return math_logbase(args[0], args[1]);
            if (str_cmp(func_name, "exp") == 0) return math_exp(args[0]);
            if (str_cmp(func_name, "pow") == 0) return math_pow(args[0], args[1]);
            if (str_cmp(func_name, "sqrt") == 0) return math_sqrt(args[0]);
            if (str_cmp(func_name, "cbrt") == 0) return math_cbrt(args[0]);
            if (str_cmp(func_name, "abs") == 0) return math_abs(args[0]);
            if (str_cmp(func_name, "floor") == 0) return math_floor(args[0]);
            if (str_cmp(func_name, "ceil") == 0) return math_ceil(args[0]);
            if (str_cmp(func_name, "round") == 0) return math_round(args[0]);
            if (str_cmp(func_name, "sign") == 0) return math_sign(args[0]);
            if (str_cmp(func_name, "fact") == 0) return math_fact(args[0]);
            if (str_cmp(func_name, "nCr") == 0) return math_nCr(args[0], args[1]);
            if (str_cmp(func_name, "nPr") == 0) return math_nPr(args[0], args[1]);
            if (str_cmp(func_name, "gcd") == 0) return math_gcd(args[0], args[1]);
            if (str_cmp(func_name, "lcm") == 0) return math_lcm(args[0], args[1]);
            if (str_cmp(func_name, "min") == 0) return math_min_arr(args, arg_count);
            if (str_cmp(func_name, "max") == 0) return math_max_arr(args, arg_count);
            if (str_cmp(func_name, "mean") == 0) return math_mean_arr(args, arg_count);
            if (str_cmp(func_name, "median") == 0) return math_median_arr(args, arg_count);
            if (str_cmp(func_name, "mode") == 0) return math_mode_arr(args, arg_count);
            if (str_cmp(func_name, "stddev") == 0) return math_stddev_arr(args, arg_count);
            if (str_cmp(func_name, "var") == 0) return math_var_arr(args, arg_count);
            if (str_cmp(func_name, "range") == 0) return math_range_arr(args, arg_count);
            if (str_cmp(func_name, "sum") == 0) return math_sum_arr(args, arg_count);
            if (str_cmp(func_name, "prod") == 0) return math_prod_arr(args, arg_count);
            if (str_cmp(func_name, "is_prime") == 0) return math_is_prime(args[0]);
            if (str_cmp(func_name, "phi") == 0) return math_phi(args[0]);
            if (str_cmp(func_name, "sigma") == 0) return math_sigma(args[0]);
            if (str_cmp(func_name, "delta") == 0) return math_delta(args[0]);
            if (str_cmp(func_name, "fib") == 0) return math_fib(args[0]);
            if (str_cmp(func_name, "gamma") == 0) return math_gamma_func(args[0]);
            if (str_cmp(func_name, "erf") == 0) return math_erf_func(args[0]);
            if (str_cmp(func_name, "zeta") == 0) return math_zeta(args[0]);
            if (str_cmp(func_name, "hypot") == 0) return math_hypot(args[0], args[1]);
            if (str_cmp(func_name, "mod") == 0) return math_mod(args[0], args[1]);
            if (str_cmp(func_name, "rad") == 0) return math_rad(args[0]);
            if (str_cmp(func_name, "deg") == 0) return math_deg(args[0]);
            if (str_cmp(func_name, "sec") == 0) return math_sec(args[0]);
            if (str_cmp(func_name, "csc") == 0) return math_csc(args[0]);
            if (str_cmp(func_name, "cot") == 0) return math_cot(args[0]);
            if (str_cmp(func_name, "asec") == 0) return math_asec(args[0]);
            if (str_cmp(func_name, "acsc") == 0) return math_acsc(args[0]);
            if (str_cmp(func_name, "acot") == 0) return math_acot(args[0]);
            if (str_cmp(func_name, "sech") == 0) return math_sech(args[0]);
            if (str_cmp(func_name, "csch") == 0) return math_csch(args[0]);
            if (str_cmp(func_name, "coth") == 0) return math_coth(args[0]);
            if (str_cmp(func_name, "versin") == 0) return math_versin(args[0]);
            if (str_cmp(func_name, "coversin") == 0) return math_coversin(args[0]);
            if (str_cmp(func_name, "vercos") == 0) return math_vercos(args[0]);
            if (str_cmp(func_name, "covercos") == 0) return math_covercos(args[0]);
            if (str_cmp(func_name, "exsec") == 0) return math_exsec(args[0]);
            if (str_cmp(func_name, "arcversin") == 0) return math_arcversin(args[0]);
            if (str_cmp(func_name, "sinc") == 0) return math_sinc(args[0]);
            if (str_cmp(func_name, "besselj0") == 0) return math_j0(args[0]);
            if (str_cmp(func_name, "besselj1") == 0) return math_j1(args[0]);
            if (str_cmp(func_name, "lambertw") == 0) return math_lambertw(args[0]);

            if (str_cmp(func_name, "next_prime") == 0) return math_next_prime(args[0]);
            if (str_cmp(func_name, "prev_prime") == 0) return math_prev_prime(args[0]);
            if (str_cmp(func_name, "twin_prime") == 0) return math_twin_prime(args[0]);
            if (str_cmp(func_name, "divisor_count") == 0) return math_divisor_count(args[0]);
            if (str_cmp(func_name, "divisor_sum") == 0) return math_divisor_sum(args[0]);
            if (str_cmp(func_name, "digit_sum") == 0) return math_digit_sum(args[0]);
            if (str_cmp(func_name, "is_palindrome") == 0) return math_is_palindrome(args[0]);
            if (str_cmp(func_name, "moebius") == 0) return math_moebius(args[0]);
            if (str_cmp(func_name, "omega") == 0) return math_omega(args[0]);
            if (str_cmp(func_name, "big_omega") == 0) return math_big_omega(args[0]);
            if (str_cmp(func_name, "radical") == 0) return math_radical(args[0]);
            if (str_cmp(func_name, "is_perfect") == 0) return math_is_perfect(args[0]);
            if (str_cmp(func_name, "is_abundant") == 0) return math_is_abundant(args[0]);
            if (str_cmp(func_name, "is_deficient") == 0) return math_is_deficient(args[0]);
            if (str_cmp(func_name, "carmichael") == 0) return math_carmichael(args[0]);
            if (str_cmp(func_name, "is_semiprime") == 0) return math_is_semiprime(args[0]);
            if (str_cmp(func_name, "is_squarefree") == 0) return math_is_squarefree(args[0]);

            if (str_cmp(func_name, "geometric_mean") == 0) return math_geometric_mean_arr(args, arg_count);
            if (str_cmp(func_name, "harmonic_mean") == 0) return math_harmonic_mean_arr(args, arg_count);
            if (str_cmp(func_name, "quadratic_mean") == 0) return math_quadratic_mean_arr(args, arg_count);
            if (str_cmp(func_name, "skewness") == 0) return math_skewness_arr(args, arg_count);
            if (str_cmp(func_name, "kurtosis") == 0) return math_kurtosis_arr(args, arg_count);

            if (str_cmp(func_name, "sawtooth") == 0) return math_sawtooth(args[0]);
            if (str_cmp(func_name, "square_wave") == 0) return math_square_wave(args[0]);
            if (str_cmp(func_name, "triangle_wave") == 0) return math_triangle_wave(args[0]);

            if (str_cmp(func_name, "dist2") == 0) return math_dist2(args[0], args[1], args[2], args[3]);
            if (str_cmp(func_name, "dist3") == 0) return math_dist3(args[0], args[1], args[2], args[3], args[4], args[5]);
            if (str_cmp(func_name, "heron") == 0) return math_heron(args[0], args[1], args[2]);
            if (str_cmp(func_name, "circle_area") == 0) return math_circle_area(args[0]);
            if (str_cmp(func_name, "circle_circ") == 0) return math_circle_circ(args[0]);
            if (str_cmp(func_name, "sphere_vol") == 0) return math_sphere_vol(args[0]);
            if (str_cmp(func_name, "sphere_sa") == 0) return math_sphere_sa(args[0]);

            if (str_cmp(func_name, "f_to_c") == 0) return math_f_to_c(args[0]);
            if (str_cmp(func_name, "c_to_f") == 0) return math_c_to_f(args[0]);
            if (str_cmp(func_name, "km_to_mi") == 0) return math_km_to_mi(args[0]);
            if (str_cmp(func_name, "mi_to_km") == 0) return math_mi_to_km(args[0]);
            if (str_cmp(func_name, "kg_to_lb") == 0) return math_kg_to_lb(args[0]);
            if (str_cmp(func_name, "lb_to_kg") == 0) return math_lb_to_kg(args[0]);
            if (str_cmp(func_name, "m_to_ft") == 0) return math_m_to_ft(args[0]);
            if (str_cmp(func_name, "ft_to_m") == 0) return math_ft_to_m(args[0]);
            if (str_cmp(func_name, "l_to_gal") == 0) return math_l_to_gal(args[0]);
            if (str_cmp(func_name, "gal_to_l") == 0) return math_gal_to_l(args[0]);
            if (str_cmp(func_name, "in_to_cm") == 0) return math_in_to_cm(args[0]);
            if (str_cmp(func_name, "cm_to_in") == 0) return math_cm_to_in(args[0]);

            if (str_cmp(func_name, "erfc") == 0) return math_erfc(args[0]);
            if (str_cmp(func_name, "beta_func") == 0) return math_beta_func(args[0], args[1]);
            if (str_cmp(func_name, "logistic") == 0) return math_logistic(args[0]);
            if (str_cmp(func_name, "softplus") == 0) return math_softplus(args[0]);
            if (str_cmp(func_name, "swish") == 0) return math_swish(args[0]);
            if (str_cmp(func_name, "gudermann") == 0) return math_gudermann(args[0]);
            if (str_cmp(func_name, "inv_erf") == 0) return math_inv_erf(args[0]);
            if (str_cmp(func_name, "bernoulli") == 0) return math_bernoulli(args[0]);
            if (str_cmp(func_name, "ln_gamma") == 0) return math_ln_gamma(args[0]);
            if (str_cmp(func_name, "bessel_jn") == 0) return math_bessel_jn((int)args[0], args[1]);
            if (str_cmp(func_name, "elliptic_k") == 0) return math_elliptic_k(args[0]);
            if (str_cmp(func_name, "agm") == 0) return math_agm(args[0], args[1]);
            if (str_cmp(func_name, "einstein") == 0) return math_einstein(args[0]);
            if (str_cmp(func_name, "fresnel_s") == 0) return math_fresnel_s(args[0]);
            if (str_cmp(func_name, "fresnel_c") == 0) return math_fresnel_c(args[0]);
            if (str_cmp(func_name, "dirichlet_eta") == 0) return math_dirichlet_eta(args[0]);
            if (str_cmp(func_name, "riemann_xi") == 0) return math_riemann_xi(args[0]);
            if (str_cmp(func_name, "digamma") == 0) return math_digamma(args[0]);
            if (str_cmp(func_name, "trigamma") == 0) return math_trigamma(args[0]);
            if (str_cmp(func_name, "polygamma") == 0) return math_polygamma((int)args[0], args[1]);
            if (str_cmp(func_name, "zeta_deriv") == 0) return math_zeta_deriv(args[0]);

            if (str_cmp(func_name, "dot3") == 0) return math_dot3(args[0],args[1],args[2],args[3],args[4],args[5]);
            if (str_cmp(func_name, "norm") == 0) return math_norm(args[0], args[1], args[2]);
            if (str_cmp(func_name, "norm2") == 0) return math_norm2(args[0], args[1]);
            if (str_cmp(func_name, "random") == 0) return math_random(args[0]);
            if (str_cmp(func_name, "rand_range") == 0) return math_rand_range(args[0], args[1]);
            if (str_cmp(func_name, "srand") == 0) { math_srand(args[0]); return 0; }
            if (str_cmp(func_name, "solve_quad") == 0) return math_solve_quad(args[0], args[1], args[2]);
            if (str_cmp(func_name, "solve_cubic") == 0) return math_solve_cubic(args[0], args[1], args[2], args[3]);

            if (str_cmp(func_name, "cross") == 0) { math_cross_print(args[0],args[1],args[2],args[3],args[4],args[5]); return 0; }
            if (str_cmp(func_name, "normalize") == 0) { math_normalize_print(args[0], args[1], args[2]); return 0; }
            if (str_cmp(func_name, "continued_frac") == 0) return math_continued_frac(args, arg_count);

            if (str_cmp(func_name, "det2") == 0 && arg_count >= 4)
                return mat_det2(args[0], args[1], args[2], args[3]);
            if (str_cmp(func_name, "det3") == 0 && arg_count >= 9)
                return mat_det3(args[0],args[1],args[2],args[3],args[4],args[5],args[6],args[7],args[8]);
            if (str_cmp(func_name, "inv2") == 0 && arg_count >= 4) {
                double out[4];
                if (mat_inv2(args[0], args[1], args[2], args[3], out)) {
                    kernel_printf("  [[%f,%f],[%f,%f]]\n", out[0], out[1], out[2], out[3]);
                    return 0;
                } else { kernel_println("  Matrix not invertible"); return 0; }
            }
            if (str_cmp(func_name, "inv3") == 0 && arg_count >= 9) {
                double out[9];
                if (mat_inv3(args, out)) {
                    kernel_printf("  [[%f,%f,%f],[%f,%f,%f],[%f,%f,%f]]\n",
                        out[0],out[1],out[2],out[3],out[4],out[5],out[6],out[7],out[8]);
                    return 0;
                } else { kernel_println("  Matrix not invertible"); return 0; }
            }

            if (str_cmp(func_name, "deriv") == 0 ||
                str_cmp(func_name, "integ") == 0 ||
                str_cmp(func_name, "sumto") == 0 ||
                str_cmp(func_name, "prodto") == 0 ||
                str_cmp(func_name, "limit") == 0) {
                kernel_printf("  %s() requires expression variables (not supported in current build)\n", func_name);
                error_occurred = 1;
                return 0;
            }

            error_occurred = 1;
            kernel_printf("  Error: unknown function '%s'\n", func_name);
            return 0;
        }
        case TOK_LPAREN: {
            double val = parse_expr();
            if (peek().type == TOK_RPAREN) advance();
            else { error_occurred = 1; kernel_println("  Error: missing ')'"); }
            return val;
        }
        case TOK_MINUS:
            return -parse_primary();
        case TOK_PLUS:
            return parse_primary();
        case TOK_NOT: {
            double v = parse_primary();
            return (v == 0) ? 1.0 : 0.0;
        }
        default:
            error_occurred = 1;
            kernel_println("  Error: unexpected token");
            return 0;
    }
}

static double parse_pow(void) {
    double left = parse_primary();
    if (peek().type == TOK_POW) {
        advance();
        double right = parse_pow();
        left = math_pow(left, right);
    }
    while (peek().type == TOK_FACTORIAL) {
        advance();
        left = factorial_op(left);
    }
    return left;
}

static double parse_unary(void) {
    if (peek().type == TOK_MINUS) { advance(); return -parse_unary(); }
    if (peek().type == TOK_PLUS) { advance(); return parse_unary(); }
    if (peek().type == TOK_NOT) { advance(); double v = parse_unary(); return (v == 0) ? 1.0 : 0.0; }
    return parse_pow();
}

static double parse_mul(void) {
    double left = parse_unary();
    while (peek().type == TOK_MUL || peek().type == TOK_DIV || peek().type == TOK_MOD) {
        TokenType op = advance().type;
        double right = parse_unary();
        if (op == TOK_MUL) left *= right;
        else if (op == TOK_DIV) {
            if (right < EPS && right > -EPS) {
                kernel_println("  Error: division by zero");
                error_occurred = 1;
                return INF;
            }
            left /= right;
        }
        else { double m = math_mod(left, right); left = m; }
    }
    return left;
}

static double parse_add(void) {
    double left = parse_mul();
    while (peek().type == TOK_PLUS || peek().type == TOK_MINUS) {
        TokenType op = advance().type;
        double right = parse_mul();
        if (op == TOK_PLUS) left += right;
        else left -= right;
    }
    return left;
}

static double parse_rel(void) {
    double left = parse_add();
    while (peek().type == TOK_EQ || peek().type == TOK_NEQ ||
           peek().type == TOK_LT || peek().type == TOK_GT ||
           peek().type == TOK_LE || peek().type == TOK_GE) {
        TokenType op = advance().type;
        double right = parse_add();
        switch (op) {
            case TOK_EQ: left = (left == right) ? 1.0 : 0.0; break;
            case TOK_NEQ: left = (left != right) ? 1.0 : 0.0; break;
            case TOK_LT: left = (left < right) ? 1.0 : 0.0; break;
            case TOK_GT: left = (left > right) ? 1.0 : 0.0; break;
            case TOK_LE: left = (left <= right) ? 1.0 : 0.0; break;
            case TOK_GE: left = (left >= right) ? 1.0 : 0.0; break;
            default: break;
        }
    }
    return left;
}

static double parse_and(void) {
    double left = parse_rel();
    while (peek().type == TOK_AND) {
        advance();
        double right = parse_rel();
        left = (left != 0 && right != 0) ? 1.0 : 0.0;
    }
    return left;
}

static double parse_or(void) {
    double left = parse_and();
    while (peek().type == TOK_OR) {
        advance();
        double right = parse_and();
        left = (left != 0 || right != 0) ? 1.0 : 0.0;
    }
    return left;
}

static double parse_expr(void) {
    if (peek().type == TOK_IDENT && tokens[token_pos + 1].type == TOK_ASSIGN) {
        char var_name[32];
        int i;
        for (i = 0; tokens[token_pos].text[i]; i++) var_name[i] = tokens[token_pos].text[i];
        var_name[i] = 0;
        if (is_constant_name(var_name)) {
            error_occurred = 1;
            kernel_printf("  Error: cannot assign to constant '%s'\n", var_name);
            return 0;
        }
        advance();
        advance();
        double val = parse_expr();
        set_var(var_name, val);
        return val;
    }
    return parse_or();
}

double evaluate_expression(const char* input) {
    input_str = input;
    error_occurred = 0;
    tokenize();
    token_pos = 0;
    double result = parse_expr();
    if (error_occurred) return 0;
    return result;
}

void math_engine_init(void) {
    var_table.count = 0;
    hist_count = 0;
    error_occurred = 0;
}

void handle_plot(const char* input) {
    const char* p = input + 5;
    while (*p == ' ') p++;

    char func_name[32];
    int fi = 0;
    while (*p && *p != '(' && *p != ',' && is_alpha_c(*p) && fi < 31) {
        func_name[fi++] = *p++;
    }
    func_name[fi] = 0;

    if (!is_func_name(func_name)) {
        kernel_printf("  Error: unknown function '%s'\n", func_name);
        return;
    }

    double xmin = 0, xmax = 6.283185;
    int arg_idx = 0;
    double args[10];

    if (*p == '(') p++;
    while (*p && *p != ')' && arg_idx < 10) {
        while (*p == ' ' || *p == ',') p++;
        if (is_digit_c(*p) || *p == '.' || *p == '-') {
            args[arg_idx] = 0;
            int neg = 0;
            if (*p == '-') { neg = 1; p++; }
            while (is_digit_c(*p)) { args[arg_idx] = args[arg_idx] * 10 + (*p - '0'); p++; }
            if (*p == '.') {
                p++;
                double frac = 1.0;
                while (is_digit_c(*p)) { frac /= 10.0; args[arg_idx] += (*p - '0') * frac; p++; }
            }
            if (neg) args[arg_idx] = -args[arg_idx];
            arg_idx++;
        } else p++;
    }

    if (arg_idx >= 2) { xmin = args[0]; xmax = args[1]; }
    if (arg_idx >= 1 && arg_idx < 2) { xmax = args[0]; }
    if (xmax <= xmin) { double t = xmax; xmax = xmin + 1; xmin = t; }

    kernel_printf("  Plot: %s(x) from %.2f to %.2f\n", func_name, xmin, xmax);

    math_func f = 0;
    if (str_cmp(func_name, "sin") == 0) f = math_sin;
    else if (str_cmp(func_name, "cos") == 0) f = math_cos;
    else if (str_cmp(func_name, "tan") == 0) f = math_tan;
    else if (str_cmp(func_name, "asin") == 0) f = math_asin;
    else if (str_cmp(func_name, "acos") == 0) f = math_acos;
    else if (str_cmp(func_name, "atan") == 0) f = math_atan;
    else if (str_cmp(func_name, "sinh") == 0) f = math_sinh;
    else if (str_cmp(func_name, "cosh") == 0) f = math_cosh;
    else if (str_cmp(func_name, "tanh") == 0) f = math_tanh;
    else if (str_cmp(func_name, "ln") == 0) f = math_ln;
    else if (str_cmp(func_name, "log") == 0) f = math_log;
    else if (str_cmp(func_name, "log2") == 0) f = math_log2;
    else if (str_cmp(func_name, "exp") == 0) f = math_exp;
    else if (str_cmp(func_name, "sqrt") == 0) f = math_sqrt;
    else if (str_cmp(func_name, "cbrt") == 0) f = math_cbrt;
    else if (str_cmp(func_name, "sinc") == 0) f = math_sinc;
    else if (str_cmp(func_name, "versin") == 0) f = math_versin;
    else { kernel_println("  Function not available for plotting"); return; }

    if (f) plot_function(f, xmin, xmax, 60, 20);

    error_occurred = 0;
}
