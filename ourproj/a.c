#include "regression.h"
#include <stdio.h>
#include <stdlib.h>

int main() {
    const int dim = 5;
    linear_Nd_model model;
    model.para.k = (double*) calloc(dim, sizeof(double));
    model.para.degree = dim + 1;

    printf("hello elastic net\n");
}