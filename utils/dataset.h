#pragma once

#include "smath.h"
#include "matrix.h"

typedef struct {
    char *string;
    size_t len;
} str;

typedef struct {
    str *names;
    // size_t 
} Label;

typedef struct {
    MatrixNN* data;
    data_1d_feature **datafeature;
    Array dimensions;
} dataset;

// helper funcs

double maxlf(double a,double b);
double minlf(double a,double b);