#include "kernel.h"
#include "constants.h"
#include "math_functions.h"
#include "math_engine.h"
#include "matrix.h"
#include "graphics.h"

typedef __builtin_va_list va_list;
#define va_start(v, l) __builtin_va_start(v, l)
#define va_arg(v, t)   __builtin_va_arg(v, t)
#define va_end(v)      __builtin_va_end(v)

int strcmp(const char* a, const char* b) {
    while (*a && *b && *a == *b) { a++; b++; }
    return *a - *b;
}
int strncmp(const char* a, const char* b, int n) {
    for (int i = 0; i < n && a[i] && b[i]; i++)
        if (a[i] != b[i]) return a[i] - b[i];
    return 0;
}
int strlen(const char* s) {
    int l = 0;
    while (*s++) l++;
    return l;
}

static volatile unsigned short* vga_buffer = (unsigned short*)0xB8000;
static int cursor_x = 0, cursor_y = 0;
static unsigned char vga_color = 0x0F;

#define VGA_WIDTH 80
#define VGA_HEIGHT 25

static void serial_putchar(char c);
static void serial_print(const char* s);

static void vga_putchar(char c) {
    serial_putchar(c);
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
    } else if (c == '\r') {
        cursor_x = 0;
    } else if (c == '\t') {
        cursor_x = (cursor_x + 8) & ~7;
    } else {
        vga_buffer[cursor_y * VGA_WIDTH + cursor_x] = (unsigned short)(vga_color << 8 | c);
        cursor_x++;
    }
    if (cursor_x >= VGA_WIDTH) { cursor_x = 0; cursor_y++; }
    if (cursor_y >= VGA_HEIGHT) {
        int i, j;
        for (i = 0; i < VGA_HEIGHT - 1; i++)
            for (j = 0; j < VGA_WIDTH; j++)
                vga_buffer[i * VGA_WIDTH + j] = vga_buffer[(i + 1) * VGA_WIDTH + j];
        for (j = 0; j < VGA_WIDTH; j++)
            vga_buffer[(VGA_HEIGHT - 1) * VGA_WIDTH + j] = (unsigned short)(vga_color << 8 | ' ');
        cursor_y = VGA_HEIGHT - 1;
    }
}

void kernel_clear_screen(void) {
    int i, j;
    for (i = 0; i < VGA_HEIGHT; i++)
        for (j = 0; j < VGA_WIDTH; j++)
            vga_buffer[i * VGA_WIDTH + j] = (unsigned short)(vga_color << 8 | ' ');
    cursor_x = 0;
    cursor_y = 0;
}

void kernel_set_color(int fg, int bg) {
    vga_color = (unsigned char)((bg & 0x0F) << 4 | (fg & 0x0F));
}

void kernel_print(const char* str) {
    int i;
    for (i = 0; str[i]; i++) vga_putchar(str[i]);
}

void kernel_println(const char* str) {
    kernel_print(str);
    vga_putchar('\n');
}

static void print_uint(unsigned int n) {
    char buf[12];
    int i = 0;
    if (n == 0) { vga_putchar('0'); return; }
    while (n > 0) { buf[i++] = (char)('0' + n % 10); n /= 10; }
    while (i > 0) vga_putchar(buf[--i]);
}

static void print_int(int n) {
    if (n < 0) { vga_putchar('-'); n = -n; }
    print_uint((unsigned int)n);
}

static void print_double(double d) {
    if (d != d) { kernel_print("NaN"); return; }
    if (d > INF) { kernel_print("Inf"); return; }
    if (d < NEGINF) { kernel_print("-Inf"); return; }
    if (d < 0) { vga_putchar('-'); d = -d; }
    unsigned long long int_part = (unsigned long long)d;
    print_uint((unsigned int)int_part);
    vga_putchar('.');
    double frac = d - (double)int_part;
    int i;
    for (i = 0; i < 8; i++) {
        frac *= 10;
        int dig = (int)frac;
        vga_putchar((char)('0' + dig));
        frac -= dig;
    }
}

void kernel_printf(const char* fmt, ...) {
    const char* p = fmt;
    va_list args;
    va_start(args, fmt);
    for (p = fmt; *p; p++) {
        if (*p == '%') {
            p++;
            while (*p == '.' || (*p >= '0' && *p <= '9')) p++;
            if (!*p) { va_end(args); return; }
            switch (*p) {
                case 'd': print_int(va_arg(args, int)); break;
                case 'u': print_uint(va_arg(args, unsigned int)); break;
                case 'f': print_double(va_arg(args, double)); break;
                case 's': kernel_print(va_arg(args, const char*)); break;
                case 'c': vga_putchar((char)va_arg(args, int)); break;
                case '%': vga_putchar('%'); break;
                default: vga_putchar('%'); vga_putchar(*p); break;
            }
        } else {
            vga_putchar(*p);
        }
    }
    va_end(args);
}

static void io_delay(void) {
    asm volatile("outb %%al, $0x80" : : "a"(0));
}

static unsigned char inb(unsigned short port) {
    unsigned char val;
    asm volatile("inb %1, %0" : "=a"(val) : "d"(port));
    io_delay();
    return val;
}

static void outb(unsigned short port, unsigned char val) {
    asm volatile("outb %0, %1" : : "a"(val), "d"(port));
    io_delay();
}

static void keyboard_init(void) {
    int i;
    outb(0x64, 0xAD);
    for (i = 0; i < 500; i++) inb(0x64);
    while (inb(0x64) & 2);
    while (inb(0x64) & 1) { inb(0x60); inb(0x64); }
    outb(0x64, 0xAE);
    for (i = 0; i < 500; i++) inb(0x64);
    while (inb(0x64) & 2);
    while (inb(0x64) & 1) { inb(0x60); inb(0x64); }
    outb(0x60, 0xF4);
    for (i = 0; i < 10000; i++) {
        if (inb(0x64) & 1) { inb(0x60); break; }
    }
    while (inb(0x64) & 1) { inb(0x60); inb(0x64); }
}

#define COM1 0x3F8

static void serial_init(void) {
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x03);
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);
    outb(COM1 + 2, 0x07);
    outb(COM1 + 4, 0x0B);
}

static void serial_putchar(char c) {
    while (!(inb(COM1 + 5) & 0x20));
    outb(COM1, (unsigned char)c);
}

static void serial_print(const char* s) {
    while (*s) serial_putchar(*s++);
}

static void key_flush_all(void) {
    int i;
    for (i = 0; i < 100; i++) {
        if (inb(0x64) & 1) inb(0x60);
        if (inb(COM1 + 5) & 1) inb(COM1);
    }
}

char kernel_read_char(void) {
    unsigned char scancode;
    static const unsigned char scancode_to_ascii[128] = {
        0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
        '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
        0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
        0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
        '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, '-', 0, 0, 0, '+', 0, 0, 0, 0, 0, 0, 0
    };
    static const unsigned char shift_map[128] = {
        0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
        '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
        0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
        0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
        '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, '-', 0, 0, 0, '+', 0, 0, 0, 0, 0, 0, 0
    };
    static int shift_pressed = 0;

    while (1) {
        if (inb(COM1 + 5) & 1) {
            char c = inb(COM1);
            if (c == '\r') c = '\n';
            return c;
        }
        if (inb(0x64) & 1) {
            scancode = inb(0x60);
            if (scancode == 0x2A || scancode == 0x36) { shift_pressed = 1; continue; }
            if (scancode == 0xAA || scancode == 0xB6) { shift_pressed = 0; continue; }
            if (scancode & 0x80) continue;
            if (scancode >= 128) continue;
            char c = shift_pressed ? shift_map[scancode] : scancode_to_ascii[scancode];
            if (c) { key_flush_all(); return c; }
        }
    }
}

void kernel_read_line(char* buf, int max_len) {
    int pos = 0;
    while (pos < max_len - 1) {
        char c = kernel_read_char();
        if (c == '\n') {
            vga_putchar('\n');
            buf[pos] = 0;
            return;
        }
        if (c == '\b') {
            if (pos > 0) {
                pos--;
                vga_putchar('\b');
                vga_putchar(' ');
                vga_putchar('\b');
            }
            continue;
        }
        buf[pos++] = c;
        vga_putchar(c);
    }
    buf[pos] = 0;
}

const char* constant_names[NUM_CONSTANTS] = {
    "pi", "e", "phi", "gamma", "ln2", "ln10", "log2e", "log10e",
    "sqrt2", "sqrt3", "sqrt5", "sqrt1_2",
    "tau", "catalan", "apery", "feigenbaum_d", "feigenbaum_a",
    "sqrt6", "sqrt10", "lnsqrt2pi", "euler", "golden"
};
const double constant_values[NUM_CONSTANTS] = {
    PI, E, PHI, GAMMA, LN2, LN10, LOG2E, LOG10E,
    SQRT2, SQRT3, SQRT5, SQRT1_2,
    TAU, CATALAN, APERY, FEIGENBAUM_D, FEIGENBAUM_A,
    SQRT6, SQRT10, LNSQRT2PI, EULER, GOLDEN
};

static void delay(int cycles) {
    volatile int i;
    for (i = 0; i < cycles; i++);
}

static void print_banner(void) {
    kernel_set_color(10, 0);
    kernel_println("  __  __       _   _          ___  ____  ");
    kernel_println(" |  \\/  | __ _| |_| |_       / _ \\/ ___| ");
    kernel_println(" | |\\/| |/ _` | __| __|_____| | | \\___ \\ ");
    kernel_println(" | |  | | (_| | |_| ||_____| |_| |___) |");
    kernel_println(" |_|  |_|\\__,_|\\__|\\__|     \\___/|____/ ");
    kernel_set_color(14, 0);
    kernel_println("        MATHEMATICAL OPERATING SYSTEM v2.0");
    kernel_set_color(7, 0);
    kernel_println("        150+ functions | 22 constants | REPL");
    kernel_println("        Type 'help' for commands | 'demo' for showcase");
    kernel_println("");
}

static void show_history(void) {
    int i;
    for (i = 0; i < hist_count; i++)
        kernel_printf("  %2d: %s\n", i + 1, history[i]);
}

static void show_help(void) {
    kernel_set_color(14, 0);
    kernel_println("  MATH OS v2.0 - COMPLETE COMMAND REFERENCE");
    kernel_set_color(7, 0);
    kernel_println("  ==================================================================");
    kernel_println("  COMMANDS:");
    kernel_println("    help          - Show this help screen");
    kernel_println("    clear         - Clear screen");
    kernel_println("    history       - Show expression history");
    kernel_println("    vars          - Show all constants and variables");
    kernel_println("    about         - Show system information");
    kernel_println("    demo          - Run mathematical showcase demo");
    kernel_println("    exit / halt   - Shutdown the system");
    kernel_println("    plot(f,a,b)   - ASCII plot of function f(x) from a to b");
    kernel_println("");
    kernel_set_color(11, 0);
    kernel_println("  OPERATORS:");
    kernel_set_color(7, 0);
    kernel_println("    Arithmetic: +  -  *  /  ^(pow)  %(mod)  !(factorial)");
    kernel_println("    Relational: ==  !=  <  >  <=  >=");
    kernel_println("    Logical:    &&  ||  !");
    kernel_println("    Assignment: x = expr");
    kernel_println("");
    kernel_set_color(13, 0);
    kernel_println("  TRIGONOMETRY (radians):");
    kernel_set_color(7, 0);
    kernel_println("    sin  cos  tan  csc  sec  cot");
    kernel_println("    asin acos atan atan2(y,x)  acsc asec acot");
    kernel_println("    versin coversin vercos covercos exsec arcversin");
    kernel_println("    sinc(x) = sin(x)/x  sinc_pi(x) = sin(pi*x)/(pi*x)");
    kernel_println("");
    kernel_set_color(13, 0);
    kernel_println("  HYPERBOLIC:");
    kernel_set_color(7, 0);
    kernel_println("    sinh cosh tanh csch sech coth");
    kernel_println("    asinh acosh atanh");
    kernel_println("");
    kernel_set_color(13, 0);
    kernel_println("  EXPONENTIAL & LOG:");
    kernel_set_color(7, 0);
    kernel_println("    exp(x) pow(x,y) sqrt(x) cbrt(x) hypot(a,b)");
    kernel_println("    ln(x) log(x) log2(x) log10(x) logb(base,x)");
    kernel_println("    logistic(x) softplus(x) swish(x)");
    kernel_println("");
    kernel_set_color(13, 0);
    kernel_println("  NUMBER THEORY:");
    kernel_set_color(7, 0);
    kernel_println("    next_prime(n) prev_prime(n) twin_prime(n)");
    kernel_println("    is_prime(n) is_semiprime(n) is_squarefree(n)");
    kernel_println("    is_perfect(n) is_abundant(n) is_deficient(n)");
    kernel_println("    divisor_count(n) divisor_sum(n) digit_sum(n)");
    kernel_println("    is_palindrome(n) moebius(n) omega(n) big_omega(n)");
    kernel_println("    radical(n) carmichael(n) phi(n) sigma(n) delta(n)");
    kernel_println("    gcd(a,b) lcm(a,b)");
    kernel_println("");
    kernel_set_color(13, 0);
    kernel_println("  COMBINATORICS:");
    kernel_set_color(7, 0);
    kernel_println("    fact(n) nCr(n,r) nPr(n,r) fib(n) bernoulli(n)");
    kernel_println("");
    kernel_set_color(13, 0);
    kernel_println("  STATISTICS (variable args):");
    kernel_set_color(7, 0);
    kernel_println("    min max mean median mode range sum prod");
    kernel_println("    stddev var geometric_mean harmonic_mean");
    kernel_println("    quadratic_mean skewness kurtosis");
    kernel_println("");
    kernel_set_color(13, 0);
    kernel_println("  GEOMETRY:");
    kernel_set_color(7, 0);
    kernel_println("    dist2(x1,y1,x2,y2) dist3(x1,y1,z1,x2,y2,z2)");
    kernel_println("    heron(a,b,c) circle_area(r) circle_circ(r)");
    kernel_println("    sphere_vol(r) sphere_sa(r)");
    kernel_println("");
    kernel_set_color(13, 0);
    kernel_println("  WAVE FUNCTIONS:");
    kernel_set_color(7, 0);
    kernel_println("    sawtooth(x) square_wave(x) triangle_wave(x)");
    kernel_println("");
    kernel_set_color(13, 0);
    kernel_println("  MATRIX OPERATIONS:");
    kernel_set_color(7, 0);
    kernel_println("    det2(a,b,c,d) det3(a11..a33)       - Determinants");
    kernel_println("    inv2(a,b,c,d) inv3(a11..a33)       - Inverses (prints result)");
    kernel_println("    trace(m1..m9)                      - Trace of 3x3");
    kernel_println("    eigenval2(a,b,c,d)                 - Eigenvalues of 2x2");
    kernel_println("");
    kernel_set_color(13, 0);
    kernel_println("  VECTOR OPERATIONS:");
    kernel_set_color(7, 0);
    kernel_println("    dot3(ax,ay,az,bx,by,bz) norm(x,y,z) norm2(x,y)");
    kernel_println("    cross(ax,ay,az,bx,by,bz)      - Prints cross product");
    kernel_println("    normalize(x,y,z)              - Prints unit vector");
    kernel_println("");
    kernel_set_color(13, 0);
    kernel_println("  CALCULUS & SPECIAL FUNCTIONS:");
    kernel_set_color(7, 0);
    kernel_println("    gamma(x) ln_gamma(x) erf(x) erfc(x) inv_erf(x)");
    kernel_println("    zeta(x) dirichlet_eta(x) riemann_xi(x) zeta_deriv(x)");
    kernel_println("    beta_func(a,b) digamma(x) trigamma(x) polygamma(n,x)");
    kernel_println("    besselj0(x) besselj1(x) bessel_jn(n,x)");
    kernel_println("    elliptic_k(k) agm(a,b) lambertw(x)");
    kernel_println("    gudermann(x) einstein(x)");
    kernel_println("    fresnel_s(x) fresnel_c(x)");
    kernel_println("    continued_frac(a,b,c,...)              - Continued fraction");
    kernel_println("");
    kernel_set_color(13, 0);
    kernel_println("  EQUATION SOLVERS:");
    kernel_set_color(7, 0);
    kernel_println("    solve_quad(a,b,c)     - Solves ax^2 + bx + c = 0");
    kernel_println("    solve_cubic(a,b,c,d)  - Solves ax^3 + bx^2 + cx + d = 0");
    kernel_println("");
    kernel_set_color(13, 0);
    kernel_println("  UNIT CONVERSIONS:");
    kernel_set_color(7, 0);
    kernel_println("    rad(x) deg(x) f_to_c(x) c_to_f(x)");
    kernel_println("    km_to_mi(x) mi_to_km(x) kg_to_lb(x) lb_to_kg(x)");
    kernel_println("    m_to_ft(x) ft_to_m(x) l_to_gal(x) gal_to_l(x)");
    kernel_println("    in_to_cm(x) cm_to_in(x)");
    kernel_println("");
    kernel_set_color(13, 0);
    kernel_println("  RANDOM NUMBERS:");
    kernel_set_color(7, 0);
    kernel_println("    random(max) rand_range(min,max) srand(seed)");
    kernel_println("");
    kernel_set_color(13, 0);
    kernel_println("  CONSTANTS:");
    kernel_set_color(7, 0);
    kernel_println("    pi e phi gamma tau catalan apery");
    kernel_println("    feigenbaum_d feigenbaum_a");
    kernel_println("    sqrt2 sqrt3 sqrt5 sqrt6 sqrt10 sqrt1_2");
    kernel_println("    ln2 ln10 log2e log10e lnsqrt2pi euler golden");
    kernel_println("");
    kernel_set_color(10, 0);
    kernel_println("  EXAMPLES:");
    kernel_set_color(7, 0);
    kernel_println("    2 + 3 * 4                => 14");
    kernel_println("    sin(pi/4)                => 0.7071067812");
    kernel_println("    solve_quad(1,-3,2)       => Solves x^2 - 3x + 2 = 0");
    kernel_println("    is_perfect(28)           => 1 (true)");
    kernel_println("    moebius(30)              => -1");
    kernel_println("    geometric_mean(1,2,4,8)  => 2.8284271247");
    kernel_println("    cross(1,0,0, 0,1,0)     => Prints (0, 0, 1)");
    kernel_println("  ==================================================================");
}

static void show_about(void) {
    kernel_set_color(10, 0);
    kernel_println("  MATH OS - Mathematical Operating System");
    kernel_set_color(7, 0);
    kernel_println("  Version  : 2.0");
    kernel_println("  Author   : MathOS Project");
    kernel_println("  Arch     : x86 (32-bit)");
    kernel_println("  Kernel   : Multiboot-compliant, protected mode");
    kernel_println("  Features : 150+ math functions, expression parser,");
    kernel_println("             matrix operations, vector ops, statistics,");
    kernel_println("             ASCII graphing, number theory, geometry,");
    kernel_println("             unit conversions, equation solvers,");
    kernel_println("             special functions, wave functions,");
    kernel_println("             variable storage, expression history");
    kernel_println("");
    kernel_println("  Libraries: Custom math library with all functions");
    kernel_println("             implemented from scratch (no libm)");
    kernel_println("  Math Constants: 22 built-in constants");
    kernel_println("  Built-in Functions: 150+ mathematical operations");
    kernel_println("");
    kernel_println("  Boot     : QEMU with -kernel option or GRUB bootloader");
}

static void run_demo(void) {
    kernel_clear_screen();
    kernel_set_color(12, 0);
    kernel_println("  ==============================================");
    kernel_set_color(14, 0);
    kernel_println("         MATH OS v2.0 INTERACTIVE DEMO");
    kernel_set_color(12, 0);
    kernel_println("  ==============================================");
    kernel_set_color(7, 0);

    delay(20000000);

    kernel_set_color(11, 0);
    kernel_println("  [1] CONSTANTS:");
    kernel_set_color(7, 0);
    kernel_printf("      pi = %.10f\n", PI);
    kernel_printf("      e  = %.10f\n", E);
    kernel_printf("      phi = %.10f (golden ratio)\n", PHI);
    kernel_printf("      tau = %.10f\n", TAU);
    kernel_printf("      catalan = %.10f\n", CATALAN);
    kernel_printf("      apery = %.10f (zeta(3))\n", APERY);
    delay(30000000);

    kernel_set_color(11, 0);
    kernel_println("  [2] TRIGONOMETRY:");
    kernel_set_color(7, 0);
    kernel_printf("      sin(pi/4) = %.10f\n", evaluate_expression("sin(pi/4)"));
    kernel_printf("      cos(pi/3) = %.10f\n", evaluate_expression("cos(pi/3)"));
    kernel_printf("      tan(pi/4) = %.10f\n", evaluate_expression("tan(pi/4)"));
    kernel_printf("      versin(pi/3) = %.10f\n", evaluate_expression("versin(pi/3)"));
    kernel_printf("      sinc(pi/4) = %.10f\n", evaluate_expression("sinc(pi/4)"));
    delay(30000000);

    kernel_set_color(11, 0);
    kernel_println("  [3] NUMBER THEORY:");
    kernel_set_color(7, 0);
    kernel_printf("      is_prime(97) = %.0f\n", evaluate_expression("is_prime(97)"));
    kernel_printf("      next_prime(100) = %.0f\n", evaluate_expression("next_prime(100)"));
    kernel_printf("      twin_prime(41) = %.0f\n", evaluate_expression("twin_prime(41)"));
    kernel_printf("      phi(100) = %.0f\n", evaluate_expression("phi(100)"));
    kernel_printf("      moebius(30) = %.0f\n", evaluate_expression("moebius(30)"));
    kernel_printf("      divisor_count(60) = %.0f\n", evaluate_expression("divisor_count(60)"));
    kernel_printf("      carmichael(100) = %.0f\n", evaluate_expression("carmichael(100)"));
    delay(30000000);

    kernel_set_color(11, 0);
    kernel_println("  [4] SPECIAL FUNCTIONS:");
    kernel_set_color(7, 0);
    kernel_printf("      gamma(5) = %.10f\n", evaluate_expression("gamma(5)"));
    kernel_printf("      erf(1) = %.10f\n", evaluate_expression("erf(1)"));
    kernel_printf("      zeta(2) = %.10f (pi^2/6)\n", evaluate_expression("zeta(2)"));
    kernel_printf("      lambertw(1) = %.10f (omega constant)\n", evaluate_expression("lambertw(1)"));
    kernel_printf("      agm(1,2) = %.10f\n", evaluate_expression("agm(1,2)"));
    kernel_printf("      digamma(1) = %.10f = -gamma\n", evaluate_expression("digamma(1)"));
    delay(30000000);

    kernel_set_color(11, 0);
    kernel_println("  [5] STATISTICS:");
    kernel_set_color(7, 0);
    kernel_printf("      mean(1,2,3,4,5,6,7,8,9,10) = %.10f\n", evaluate_expression("mean(1,2,3,4,5,6,7,8,9,10)"));
    kernel_printf("      stddev(1,2,3,4,5,6,7,8,9,10) = %.10f\n", evaluate_expression("stddev(1,2,3,4,5,6,7,8,9,10)"));
    kernel_printf("      skewness(1,2,3,4,5,6,7,8,9,10) = %.10f\n", evaluate_expression("skewness(1,2,3,4,5,6,7,8,9,10)"));
    delay(30000000);

    kernel_set_color(11, 0);
    kernel_println("  [6] GEOMETRY & CONVERSIONS:");
    kernel_set_color(7, 0);
    kernel_printf("      heron(3,4,5) = %.10f (3-4-5 triangle)\n", evaluate_expression("heron(3,4,5)"));
    kernel_printf("      sphere_vol(2) = %.10f\n", evaluate_expression("sphere_vol(2)"));
    kernel_printf("      km_to_mi(100) = %.10f\n", evaluate_expression("km_to_mi(100)"));
    kernel_printf("      f_to_c(212) = %.10f (boiling point)\n", evaluate_expression("f_to_c(212)"));
    delay(30000000);

    kernel_set_color(11, 0);
    kernel_println("  [7] SOLVERS:");
    kernel_set_color(7, 0);
    kernel_printf("      solve_quad(1,-3,2) discriminant = %.10f\n", evaluate_expression("solve_quad(1,-3,2)"));
    delay(10000000);
    kernel_printf("      solve_cubic(1,-6,11,-6) disc = %.10f\n", evaluate_expression("solve_cubic(1,-6,11,-6)"));
    delay(30000000);

    kernel_set_color(12, 0);
    kernel_println("  ==============================================");
    kernel_set_color(10, 0);
    kernel_println("         DEMO COMPLETE! 150+ functions loaded.");
    kernel_println("         Try any function from 'help'!");
    kernel_set_color(12, 0);
    kernel_println("  ==============================================");
    kernel_set_color(7, 0);
}

void kernel_main(unsigned int magic, unsigned int* mb_info) {
    (void)magic;
    (void)mb_info;

    kernel_clear_screen();
    serial_init();

    outb(COM1 + 7, 0xA5);
    unsigned char scratch = inb(COM1 + 7);
    if (scratch == 0xA5) {
        serial_print("SERIAL: UART detected at 0x3F8\r\n");
    } else {
        serial_print("SERIAL: UART NOT FOUND!\r\n");
    }

    serial_print("LSR=");
    unsigned char lsr = inb(COM1 + 5);
    serial_putchar("0123456789ABCDEF"[lsr >> 4]);
    serial_putchar("0123456789ABCDEF"[lsr & 0xF]);
    serial_print(" MCR=");
    unsigned char mcr = inb(COM1 + 4);
    serial_putchar("0123456789ABCDEF"[mcr >> 4]);
    serial_putchar("0123456789ABCDEF"[mcr & 0xF]);
    serial_print(" SCR=");
    serial_putchar("0123456789ABCDEF"[scratch >> 4]);
    serial_putchar("0123456789ABCDEF"[scratch & 0xF]);
    serial_print("\r\n");

    math_engine_init();
    math_srand(12345);
    keyboard_init();
    key_flush_all();
    print_banner();

    char line[MAX_LINE];
    while (1) {
        kernel_set_color(10, 0);
        kernel_print("  math> ");
        kernel_set_color(7, 0);

        kernel_read_line(line, MAX_LINE);

        if (line[0] == 0) continue;

        if (strcmp(line, "exit") == 0 || strcmp(line, "halt") == 0) {
            kernel_set_color(12, 0);
            kernel_println("  Shutting down... Goodbye!");
            kernel_set_color(7, 0);
            outb(0x64, 0xFE);
            while (1) { asm("cli; hlt"); }
        }
        if (strcmp(line, "clear") == 0) {
            kernel_clear_screen();
            print_banner();
            continue;
        }
        if (strcmp(line, "help") == 0) {
            show_help();
            continue;
        }
        if (strcmp(line, "about") == 0) {
            show_about();
            continue;
        }
        if (strcmp(line, "history") == 0) {
            show_history();
            continue;
        }
        if (strcmp(line, "vars") == 0) {
            list_variables();
            continue;
        }
        if (strcmp(line, "demo") == 0) {
            run_demo();
            continue;
        }
        if (strncmp(line, "plot(", 5) == 0) {
            handle_plot(line);
            continue;
        }

        add_history(line);
        double result = evaluate_expression(line);
        if (!error_occurred) {
            kernel_set_color(14, 0);
            kernel_printf("  = %.10f\n", result);
            kernel_set_color(7, 0);
        }
    }
}
