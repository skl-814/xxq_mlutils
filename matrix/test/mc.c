#include "../matrix.h"
#include <stdio.h>
int main() {
    // printf("create Matrixlf2 ma,mb,mc\n");

    // Matrixlf2 ma = {
    //     1,2,
    //     3,4,
    // };
    // Matrixlf2 mb = {
    //     3,4,
    //     5,6,
    // };
    // Matrixlf2 mc = {
    //     0,0,
    //     0,0,
    // };
    // puts("ma is:\n");
    // print_Matrixlf2(ma);
    // puts("mb is:\n");
    // print_Matrixlf2(mb);
    // puts("mc is:\n");
    // print_Matrixlf2(mc);

    // puts("Mul ma,mb\n");
    // mul_Matrixlf2(ma, mb, &mc);

    // puts("mul result (mc)\n");

    // print_Matrixlf2(mc);

    MatrixNN mxnn;
    init_MatrixNN(&mxnn, (Mshape){3,3}, 1.1);
    puts("init the MatrixNN 3x3 filled with 1.1\n");
    print_MatrixNN(mxnn,8);
}