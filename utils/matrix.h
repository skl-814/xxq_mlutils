#pragma once

#include "smath.h"
#include <stddef.h>
#include <stdbool.h>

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

static inline double* _vMatrix_getline_arr(const vMatrix m, size_t line) {
    return m.data + m.shape.rows*line;
}
double* vMatrix_getline_arr(const vMatrix m, size_t line);
vVecN vMatrix_getline(const vMatrix m, size_t line);

double* vMatrix_getrow_arr(const vMatrix m, size_t row);
VecN vMatrix_getrow(const vMatrix m, size_t row);

size_t vMatrix_line_from_arr(vMatrix matrix, const double* arr, size_t line);
size_t vMatrix_line_from_VecN(vMatrix matrix, const VecN vec, size_t line);

size_t vMatrix_row_from_arr(vMatrix matrix, const double* arr, size_t row);
size_t vMatrix_row_from_VecN(vMatrix matrix, const VecN vec, size_t row);

vMatrix* vMatrix_copy(const vMatrix src, vMatrix* dst);

// helper func
VecN vVecN_to_VecN(VecN dst, const vVecN src);
size_t vMatrix_to_LVector2(const vMatrix m, LVector2 lvec);
size_t vMatrix_line_to_LVector2(const vMatrix m, LVector2* lvec, size_t line1, size_t line2);
size_t vMatrix_row_to_LVector2(const vMatrix m, LVector2* lvec, size_t row1, size_t row2);
void print_vMatrix(const vMatrix matrix,int prec);

static inline bool Mshape_eq(const Mshape msa, const Mshape msb) {
    if (msa.lines==msb.lines&&msa.rows==msb.rows) {
        return true;
    }
    return false;
}
// matrix maths

vMatrix* vMatrix_transpose(const vMatrix ma, vMatrix* mb);
vMatrix* vMatrix_transpose_rt(const vMatrix ma);

int vMatrix_add(const vMatrix ma, const vMatrix mb, vMatrix* mc);
vMatrix* vMatrix_add_rt(const vMatrix ma, const vMatrix mb);

// this is for artificial neuro network
int vMatrix_add_broadcast_lines(const vMatrix ma, const vMatrix mb, vMatrix* mc);

int vMatrix_scalar_mul(const vMatrix m, const double scalar, vMatrix* rt);
vMatrix* vMatrix_scalar_mul_rt(const vMatrix m, const double scalar);

int vMatrix_handmard_mul(const vMatrix ma, const vMatrix mb, vMatrix* mc);
vMatrix* vMatrix_handmard_mul_rt(const vMatrix ma, const vMatrix mb);

int vMatrix_mul(const vMatrix ma, const vMatrix mb, vMatrix* mc);
vMatrix* vMatrix_mul_rt(const vMatrix ma, const vMatrix mb);

double vMatrix_trace(const vMatrix m);


// this is for determinant
int vMatrix_cofactor(const vMatrix m, const Mposition pos, vMatrix* rt);
int vMatrix_algebraic_cofactor(const vMatrix m, const Mposition pos, vMatrix* rt);

double vMatrix_det_22(const vMatrix m);
double vMatrix_det_33(const vMatrix m);
double vMatrix_det_recursive(const vMatrix m);


// this is for artificial neuro network

// vMatrix* vMatrix_random_init(vMatrix* m, Mshape shape);
int vMatrix_apply_elementwise(const vMatrix m, vMatrix* rt, double(*func)(double) );
vMatrix* vMatrix_apply_elementwise_rt(const vMatrix m, double(*func)(double) );

int vMatrix_apply_elementwise2(const vMatrix m, vMatrix* rt, double(*func)(double, double), const double val);



// statistics funcs

double vMatrix_sum_row(const vMatrix m, const size_t row);
double vMatrix_ave_row(const vMatrix m, const size_t row);
Vec2 vMatrix_minmax_row(const vMatrix m, const size_t row);
double vMatrix_variance_row(const vMatrix m, const size_t row);
double vMatrix_std_deviation_row(const vMatrix m, const size_t row);
double vMatrix_sum_line(const vMatrix m, const size_t line);
double vMatrix_ave_line(const vMatrix m, const size_t line);

// Z score normalize

typedef struct {
    double ave; // average
    double var; // variance
    double stdvar; // standard deviation
} vMatrix_statistics_info;

size_t vMatrix_norm_Zscore_row_arr(const vMatrix m, double* rt, const size_t row);
int vMatrix_norm_Zscore_row_vecn(const vMatrix m, VecN* vec, const size_t row);
VecN* vMatrix_norm_Zscore_row_vecn_rt(const vMatrix m, const size_t row);
int vMatrix_norm_Zscore_batch_vMatrix(const vMatrix m, vMatrix* rt);
int vMatrix_norm_Zscore_batch_self(vMatrix* m);