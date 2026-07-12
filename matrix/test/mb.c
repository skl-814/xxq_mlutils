#include "../matrix.h"
#include <stdio.h>

int main() {
    printf("create Matrixlf2 ma,mb,mc\n");

    Matrixlf2 ma = {
        1,2,
        3,4,
    };
    Matrixlf2 mb = {
        3,4,
        5,6,
    };
    Matrixlf2 mc = {
        0,0,
        0,0,
    };
    puts("ma is:\n");
    print_Matrixlf2(ma);
    puts("mb is:\n");
    print_Matrixlf2(mb);
    puts("mc is:\n");
    print_Matrixlf2(mc);

    puts("Mul ma,mb\n");
    mul_Matrixlf2(ma, mb, &mc);

    puts("mul result (mc)\n");

    print_Matrixlf2(mc);
}