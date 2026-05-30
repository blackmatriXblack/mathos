#include "graphics.h"
#include "constants.h"
#include "math_functions.h"

extern void kernel_print(const char* str);
extern void kernel_println(const char* str);
extern void kernel_printf(const char* fmt, ...);
extern void kernel_set_color(int fg, int bg);

#define GW 60
#define GH 20

void plot_function(math_func f, double xmin, double xmax, int width, int height) {
    if (width > GW) width = GW;
    if (height > GH) height = GH;
    double values[GW];
    int i;

    for (i = 0; i < width; i++) {
        double x = xmin + (xmax - xmin) * i / (width - 1);
        values[i] = f(x);
    }

    double ymin = INF, ymax = NEGINF;
    for (i = 0; i < width; i++) {
        if (values[i] < INF && values[i] > NEGINF) {
            if (values[i] < ymin) ymin = values[i];
            if (values[i] > ymax) ymax = values[i];
        }
    }
    if (ymax - ymin < 1e-10) { ymin -= 0.5; ymax += 0.5; }

    int axis_y = -1;
    if (ymin <= 0 && ymax >= 0)
        axis_y = (int)(ymax / (ymax - ymin) * (height - 1));

    char line[GW + 1];
    line[GW] = 0;

    for (int row = height - 1; row >= 0; row--) {
        for (i = 0; i < width; i++) line[i] = ' ';

        int plotted = 0;
        for (i = 0; i < width; i++) {
            int y = (int)((ymax - values[i]) / (ymax - ymin) * (height - 1));
            if (y == row) { line[i] = '*'; plotted = 1; }
        }

        if (axis_y == row) {
            for (i = 0; i < width; i++)
                if (line[i] == ' ') line[i] = '-';
            if (plotted) for (i = 0; i < width; i++) if (line[i] == '-') line[i] = '+';
        }

        kernel_set_color(10, 0);
        kernel_printf("  |");
        kernel_set_color(7, 0);
        kernel_print(line);
        kernel_println("");
    }

    kernel_set_color(10, 0);
    kernel_print("  +-");
    kernel_set_color(7, 0);
    for (i = 0; i < width - 2; i++) kernel_print("-");
    kernel_println("--");
    kernel_set_color(8, 0);
    kernel_printf(" %.2f%*c%.2f\n", xmin, width - 7, ' ', xmax);
}

void plot_bar_chart(double* data, int n, int max_height) {
    if (n > GW) n = GW;
    if (max_height > GH) max_height = GH;
    double max_val = NEGINF, min_val = INF;
    int i;
    for (i = 0; i < n; i++) {
        if (data[i] > max_val) max_val = data[i];
        if (data[i] < min_val) min_val = data[i];
    }
    if (max_val - min_val < 1e-10) { max_val = min_val + 1.0; min_val = min_val - 1.0; }
    char line[GW + 1];
    line[GW] = 0;
    int row;
    for (row = max_height; row >= 0; row--) {
        for (i = 0; i < n; i++) line[i] = ' ';
        double threshold = min_val + (max_val - min_val) * row / max_height;
        for (i = 0; i < n; i++) {
            if (data[i] >= threshold) line[i] = '#';
        }
        kernel_set_color(11, 0);
        kernel_printf("  |");
        kernel_set_color(7, 0);
        for (i = 0; i < n; i++) kernel_printf("%c", line[i]);
        kernel_println("");
    }
    kernel_set_color(11, 0);
    kernel_print("  +");
    for (i = 0; i < n; i++) kernel_print("-");
    kernel_println("");
    kernel_set_color(8, 0);
    kernel_printf("  min=%.2f  max=%.2f\n", min_val, max_val);
    kernel_set_color(7, 0);
}

void plot_function2(math_func f1, math_func f2, double xmin, double xmax, int width, int height) {
    if (width > GW) width = GW;
    if (height > GH) height = GH;
    double v1[GW], v2[GW];
    double ymin = INF, ymax = NEGINF;
    int i;

    for (i = 0; i < width; i++) {
        double x = xmin + (xmax - xmin) * i / (width - 1);
        v1[i] = f1(x); v2[i] = f2(x);
        if (v1[i] < INF && v1[i] > NEGINF) { if (v1[i] < ymin) ymin = v1[i]; if (v1[i] > ymax) ymax = v1[i]; }
        if (v2[i] < INF && v2[i] > NEGINF) { if (v2[i] < ymin) ymin = v2[i]; if (v2[i] > ymax) ymax = v2[i]; }
    }
    if (ymax - ymin < 1e-10) { ymin -= 0.5; ymax += 0.5; }

    char line[GW + 1];
    line[GW] = 0;

    for (int row = height - 1; row >= 0; row--) {
        for (i = 0; i < width; i++) line[i] = ' ';
        for (i = 0; i < width; i++) {
            int y1 = (int)((ymax - v1[i]) / (ymax - ymin) * (height - 1));
            int y2 = (int)((ymax - v2[i]) / (ymax - ymin) * (height - 1));
            if (y1 == row && y2 == row) line[i] = '%';
            else if (y1 == row) line[i] = '*';
            else if (y2 == row) line[i] = '#';
        }
        kernel_set_color(10, 0);
        kernel_printf("  |");
        kernel_set_color(7, 0);
        kernel_print(line);
        kernel_println("");
    }

    kernel_set_color(10, 0);
    kernel_print("  +-");
    kernel_set_color(7, 0);
    for (i = 0; i < width - 2; i++) kernel_print("-");
    kernel_println("--");
}
