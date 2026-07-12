#include "util.h"

double max(double a, double b) {
    return (a>b ? a: b);
}
double min(double a,double b) {
    return (a<b ? a: b);
}

size_t get_integer_length(long long num) {
    size_t len = 0;
    do {
        len++;
        num /= 10;
    } while(num>0);

    return len;
}