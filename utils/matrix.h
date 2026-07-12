#pragma once

#include "smath.h"
#include <stddef.h>

#define MSHAPE
// avoid repeat define Mshape
typedef struct {
    size_t lines,rows;
} Mshape;

typedef struct {
    size_t line,row;
} Mposition;

typedef struct {
    double* data;
    Mshape shape;
} vMatrix;

typedef VecN vVecN;

/*
   row0,roq1,row2,row3
line0 0,   0,   0,   0, ...
line1 0,   0,   0,   0, ...
...

*/

vMatrix* vMatrix_init(vMatrix* m, Mshape shape);
void vMatrix_free(vMatrix* m);

double* vMatrix_set(vMatrix m, const Mposition pos, const double value);

double vMatrix_get(const vMatrix m, const Mposition pos);

double* vMatrix_getline_arr(const vMatrix m, size_t line);
vVecN vMatrix_getline(const vMatrix m, size_t line);

double* vMatrix_getrow_arr(const vMatrix m, size_t row);
VecN vMatrix_getrow(const vMatrix m, size_t row);

size_t vMatrix_line_from_arr(vMatrix matrix, const double* arr, size_t line);
size_t vMatrix_line_from_VecN(vMatrix matrix, const VecN vec, size_t line);

size_t vMatrix_row_from_arr(vMatrix matrix, const double* arr, size_t row);
size_t vMatrix_row_from_VecN(vMatrix matrix, const VecN vec, size_t row);

// helper func
VecN vVecN_to_VecN(VecN dst, const vVecN src);
size_t vMatrix_to_LVector2(const vMatrix m, LVector2 lvec);
size_t vMatrix_line_to_LVector2(const vMatrix m, LVector2* lvec, size_t line1, size_t line2);
size_t vMatrix_row_to_LVector2(const vMatrix m, LVector2* lvec, size_t row1, size_t row2);
void print_vMatrix(const vMatrix matrix,int prec);