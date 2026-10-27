#include "darray.h"
#include <stddef.h>
#include <stdio.h>

int main() {
    Arraylf array={0};
    arraylf_init(&array, 16);

    for (size_t i=0;i<16;i++) {
        arraylf_push_back(&array, (i+1)*(i+1));
    }
    printf("has set array\n");
    for (size_t i=0;i<array.size;i++) {
        printf("%.2lf,",arraylf_at(array, i));
    }
    printf("\n");
    arraylf_destory(&array);
    return 0;
}