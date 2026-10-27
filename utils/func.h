#pragma once

#include "smath.h"
#include "matrix.h"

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

double leaky_ReLU(const double x);
double grad_leaky_ReLU(const double x);

double PReLU(double x, double alpha);
double grad_PReLU(double x, double alpha);

double sigmoid(const double x);
double grad_sigmoid(const double x);


double GELU(const double x);


double sigmoid_GELU(const double x);
double grad_sigmoid_GELU(const double x);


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

// for tanh(), see math.h
double grad_tanh(const double x);


// active func apply on vMatrix

int vMatrix_ReLU(const vMatrix input, vMatrix* output);

int vMatrix_leaky_ReLU(const vMatrix input, vMatrix* output);

int vMatrix_sigmoid(const vMatrix input, vMatrix* output);

int vMatrix_tanh(const vMatrix input, vMatrix* output);

int vMatrix_sigmoid_GELU(const vMatrix input, vMatrix* output);

int vMatrix_SiLU(const vMatrix input, vMatrix* output);

int vMatrix_softmax_row(const vMatrix input, vMatrix* output);
int vMatrix_softmax_M_row(const vMatrix input, vMatrix* output, double* maxnums);

// for BP
int vMatrix_grad_mul(const vMatrix X, const vMatrix W, const vMatrix dZ, vMatrix* dW, vMatrix* dX, vMatrix* dB);
int vMatrix_grad_activation(const vMatrix dA, const vMatrix Z, double (*grad_func)(double), vMatrix* dZ);
int vMatrix_grad_activation2(const vMatrix dA, const vMatrix Z,double (*grad_func2)(double, double), vMatrix* dZ, const double learning_rate);

double vMatrix_loss_mse(const vMatrix m, const vMatrix target);
double vMatrix_grad_loss_mse(const vMatrix m, const vMatrix target, vMatrix* grad);