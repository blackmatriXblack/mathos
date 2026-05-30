#ifndef KERNEL_H
#define KERNEL_H

void kernel_print(const char* str);
void kernel_println(const char* str);
void kernel_printf(const char* fmt, ...);
void kernel_clear_screen(void);
void kernel_set_color(int fg, int bg);
char kernel_read_char(void);
void kernel_read_line(char* buf, int max_len);
void kernel_main(unsigned int magic, unsigned int* mb_info);

#endif
