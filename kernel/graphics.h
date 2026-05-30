#ifndef GRAPHICS_H
#define GRAPHICS_H

#define PLOT_WIDTH 60
#define PLOT_HEIGHT 20

typedef double (*math_func)(double);

void plot_function(math_func f, double xmin, double xmax, int width, int height);
void plot_function2(math_func f1, math_func f2, double xmin, double xmax, int width, int height);
void plot_bar_chart(double* data, int n, int max_height);

#endif
