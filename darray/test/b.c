#include "array.h"

#include <stdio.h>
#include <math.h>

DEFINE_VECTOR(double)
DEFINE_VECTOR(int)

int main() {

    
    Array_int array = {0};
    Array_int_init(&array, 16);
    printf("set array as squares.\n");
    for (size_t i=0;i<32;i++) {
        Array_int_push_back(&array, i*i);
    }
    printf("the arrray:\n");
    for (size_t i=0;i<array.size;i++) {
        printf("%d, ", Array_int_at(array, i));
    }
    printf("\n");
    
    Array_int_destroy(&array);


    Array_double lfarray = {0};
    Array_double_init(&lfarray, 16);
    printf("set lfarray.\n");
    for (size_t i=0;i<32;i++) {
        Array_double_push_back(&lfarray, i*i);
    }
    printf("the arrray:\n");
    for (size_t i=0;i<lfarray.size;i++) {
        printf("%lf, ", Array_double_at(lfarray, i));
    }
    printf("\n");
    
    Array_double_destroy(&lfarray);
}