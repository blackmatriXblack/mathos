#ifndef MATH_ENGINE_H
#define MATH_ENGINE_H

#define MAX_HISTORY 200

extern int error_occurred;
extern char history[MAX_HISTORY][MAX_LINE];
extern int hist_count;

void math_engine_init(void);
double evaluate_expression(const char* input);
void add_history(const char* expr);
void list_variables(void);
void handle_plot(const char* input);

#endif
