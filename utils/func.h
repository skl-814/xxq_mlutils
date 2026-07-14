#pragma once

#include "smath.h"

// those are prepared if the platform's math.h doesn't provide them

#define mPI 3.14159265358979323846 // pi
#define mPI_2 1.57079632679489661923 // pi/2
#define mPI_4 0.78539816339744830962 // pi/4
#define m1_PI 0.31830988618379067154 // 1/pi
#define m2_PI 0.63661977236758134308 // 2/pi
#define m2_SQRTPI 1.12837916709551257390 // 2/ pi^0.5
#define mSQRT2 1.41421356237309504880 // 2^0.5
#define mSQRT1_2 0.70710678118654752440 // 1/ 2^0.5

double ReLU(const double x);
double grad_ReLU(const double x);


double sigmod(const double x);
double grad_sigmod(const double x);


double GELU(const double x);


double sigmod_GELU(const double x);


double swish(const double x, const double beta);
double grad_swish(const double x, const double beta);


double SiLU(const double x);
double grad_SiLU(const double x);


double hardmax(const VecN vec);
double hardmax_carr(const double* arr, const size_t len);

double softmax(const VecN vec, const size_t i);
double softmax_carr(const double* arr, const size_t len, const double x);

double softmax_M(const VecN vec, const size_t i);
double softmax_M_carr(const double* arr, const size_t len, const double x);
