#pragma once

#include <math.h>
#include <stdio.h>
#include <stddef.h>
#include <stdbool.h> // provide bool
#include <float.h> // provide DBL_MIN

#define true 1
#define false 0

#define DATA_IO

// typedef int bool;

typedef struct {
    double x,y;

} Vec2;

typedef struct {
    long x,y;

} iVec2;

typedef struct {
    double x,y,z;

} Vec3;

typedef struct {
    size_t dimension;
    double *vector;

} VecN; // similiar to Array

typedef struct {
    Vec2* vector;
    size_t len;

} LVector2;

typedef struct {
    Vec3* vector;
    size_t len;

} LVector3;

typedef struct {
    double* array;
    size_t len;

} Array;

typedef struct {
    Array* vector;
    Vec2 shape;
} Array2d;

typedef struct {
    double mse;
    double R_2;
    double R_2_adj; // this is for linear model only, r_2_adj = 1 - (1-r_2)
    double RMSE;

} model_evaluation;

typedef struct {
    double k,b; // as same as Vector2
} linear2d_para;

typedef struct {
    linear2d_para para; // similar to Vector2
    model_evaluation evaluation;

} linear_2d_model;

typedef struct {
    double average;
    double min;
    double max;
    double sum;
    unsigned long length;

} data_1d_feature;


// function declares
void model_linear2d_para_to_Vector2(const linear2d_para* para,Vec2* vec);

Array2d* Array2d_init(Array2d* vec,const Vec2 shape);

void getmaxmin_LVector2(LVector2 data, Vec2 *xr,Vec2 *yr);
double get_max_Array(Array arr);
double get_min_Array(Array arr);
void qsort_Array(Array arr, bool reverse);

void get_data_1d_feature(const double* data,unsigned long len,data_1d_feature* df);

// calc for vector
Vec2 Vec2_add(const Vec2 veca, const Vec2 vecb);
double Vec2_dot(const Vec2 veca, const Vec2 vecb);
Vec3 Vec3_add(const Vec3 veca, const Vec3 vecb);
double Vec3_dot(const Vec3 veca, const Vec3 vecb);


double fn_mse_vec(const LVector2 data);
double fn_mse_model_with_data(const linear_2d_model model,const LVector2 data);
double fn_R_2_model_with_data(const linear_2d_model model,const LVector2 data);



double pred_2d_linear(const linear_2d_model model,double x);
size_t pred_2d_linear_carr(const linear_2d_model model,const double xdata[],double ydata[],size_t len);
size_t pred_2d_linear_arr(const linear_2d_model model,const Array xdata,Array ydata);
size_t pred_2d_linear_vec(const linear_2d_model model,LVector2 vecl);

void calc_2d_linear_least_squares(linear_2d_model* model,const LVector2 data,const bool need_evaluate);
void calc_2d_linear_grad_drop_iter(linear_2d_model *model, const LVector2 data, const double learn_rate);

#ifdef DATA_IO

int print_LVector2(LVector2* lVector2,int prec);
int print_LVector3(LVector3* lvec3,int prec);
int save_vec_to_file(const void* lvec,FILE* file,const int dimension);

#endif

void show_linear_2d_model_info(const linear_2d_model model);


// statistics maths

double sum_carr(const double* arr, const size_t len);
double average_carr(const double* arr, const size_t len);
double variance_carr(const double* arr, const size_t len);
double _variance_carr(const double *arr, const size_t len, const double ave);
double std_deviation_carr(const double* arr, const size_t len);