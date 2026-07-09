#include "smath.h"

#include <stdlib.h>
#include <stdio.h>

const int len = 20;

int main() {
    LVector2 lvec;
    lvec.len = len;
    lvec.vector = (Vec2*)calloc(len, sizeof(Vec2));
    for (int i=0;i<len;i++) {
        lvec.vector[i].x = i;
        lvec.vector[i].y = i+2;
    }
    printf("created a LVector2\n");
    print_LVector2(&lvec,8);

    linear_2d_model model;

    calc_2d_linear_least_squares(&model, lvec, true);

    // printf("\n\t model trained.\ny = %.2lf *x + %.2lf\n",model.para.k, model.para.b);
    // printf("model evaluation:\n\tmse = %lf\n\tR_2 = %lf\n",model.evaluation.mse,model.evaluation.R_2);
    printf("\n\t model trained\n");
    show_linear_2d_model_info(model);
    free(lvec.vector);
}