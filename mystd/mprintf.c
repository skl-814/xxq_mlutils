#include <__stdarg_va_list.h>
#include <stdio.h>
#include <stdarg.h>

void myprintf(const char* fmt, ...) {
    va_list vl;
    va_start(vl, fmt);
    while (*fmt) {
        if (*fmt=='%' && *(fmt+1)) {
            fmt++;
            switch (*fmt) {
                case 'd': {
                    int d = va_arg(vl, int);

                    printf("%d", d);
                    break;
                }
                case 'f': {
                    double d = va_arg(vl, double);
                    
                    printf("%lf", d);
                    break;
                }
                case 's': {
                    char* s = va_arg(vl, char*);

                    fputs(s, stdout);
                    break;
                }

                default: {
                    putchar(*fmt);
                    break;
                }
            }
        } else {
            putchar(*fmt);
        }
        fmt++;
    }
}

int main() {
    myprintf("hello, %s at %d.%d.%d", "skl", 2026, 7, 12);
}