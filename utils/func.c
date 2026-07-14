#include <math.h>
#include <float.h>
#include <stddef.h>

#include "func.h"
// #include "../darray/darray.h"

double ReLU(const double x) {
    if (x>0) return x;
    return 0;
}

double grad_ReLU(const double x) {
    if (x>0) return 1;

    if (x<0) return 0;

    return INFINITY; // if x==0,grad_ReLU(X) = +inf

}

double sigmod(const double x) {
    return 1 / (1 + exp(-x));
}

double grad_sigmod(const double x) {
    double s = exp(-x);
    return s / (1 + s) / (1 + s); //  s/(1+s)^2
}

double GELU(const double x) {
    return 0.5*x * (1 + tanh(( sqrt(m2_PI) * (x+ 0.044715* x*x*x))));
}

double sigmod_GELU(const double x) {
    return x * sigmod(1.702 * x);
}

// note: thsi can't be use by vMatrix_apply_elementwise(),vMatrix_apply_elementwise_rt()
double swish(const double x, const double beta) {
    return x * sigmod(beta * x);
}

double grad_swish(const double x, const double beta) {
    double tmp1 = beta * x;
    double tmp2 = sigmod(tmp1);
    return tmp2 + tmp1 * tmp2 * (1 - tmp2);
}

double SiLU(const double x) {
    return x * sigmod(x);
}

// it's Swish-1
double grad_SiLU(const double x) {
    double s = sigmod(x);
    return s + x * s * (1 - s);
}

// this require for a vector
double hardmax(const VecN vec) {
    double max = -DBL_MAX;
    for (size_t i=0;i<vec.dimension;i++) {
        if (vec.vector[i]>max) {
            max = vec.vector[i];
        }
    }
    return max;
}

double softmax(const VecN vec, const size_t i) {
    double sum = 0.0;
    for (size_t j=0;j<vec.dimension;j++) {
        sum += exp(vec.vector[j]);
    }
    return vec.vector[i] / sum;
}

// this func minus the value with the mmax value to relief double upper overflow
double softmax_M(const VecN vec, const size_t i) {
    double max = hardmax(vec);
    double sum = 0.0;
    for (size_t j=0;j<vec.dimension;j++) {
        sum += exp(vec.vector[j] - max);
    }
    return exp(vec.vector[i] - max) / sum;
}

double hardmax_carr(const double* arr, const size_t len) {
    double max = -DBL_MAX;
    for (size_t i=0;i<len;i++) {
        if (arr[i]>max) {
            max = arr[i];
        }
    }
    return max;
}

double softmax_carr(const double* arr, const size_t len, const double x) {
    double sum = 0.0;
    for (size_t i=0;i<len;i++) {
        sum += exp(arr[i]);
    }
    return exp(x) / sum;
}

// this func minus the value with the mmax value to relief double upper overflow
double softmax_M_carr(const double* arr, const size_t len, const double x) {
    double max = hardmax_carr(arr, len);
    double sum = 0.0;
    for (size_t i=0;i<len;i++) {
        sum += exp(arr[i] - max);
    }
    return exp(x - max) / sum;
}
