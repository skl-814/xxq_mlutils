#pragma once

#include <stddef.h> // provide size_t

#ifndef MSHAPE

#define MSHAPE
typedef struct {
    size_t lines,rows;
} Mshape;

#endif

typedef struct {
    double
    a11,a12,
    a21,a22;

} Matrixlf2;

typedef struct {
    double** matrix;
    Mshape shape;
} MatrixNN; // similiar to Array2d of smath.h

typedef struct {
    size_t line, row;
} position;

// helper functions
size_t get_integer_length(long long num);
void print_Matrixlf2(Matrixlf2 m);
void print_MatrixNN(const MatrixNN matrix,int prec);

// init functions
MatrixNN* init_MatrixNN(MatrixNN* mptr,const Mshape shape,const double fillwith);


// Matrix claculate

// for Matrixlf2
void mul_Matrixlf2(const Matrixlf2 ma,const Matrixlf2 mb,Matrixlf2* mrt);