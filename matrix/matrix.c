#include "matrix.h"

#include <stdio.h>
#include <stdlib.h>

size_t get_integer_length(long long num) {
    size_t len = 0;
    do {
        len++;
        num /= 10;
    } while(num>0);

    return len;
}

void print_Matrixlf2(Matrixlf2 m) {
    printf("%lf,%lf\n%lf,%lf\n", m.a11, m.a12, m.a21, m.a22);

}

void mul_Matrixlf2(const Matrixlf2 ma,const Matrixlf2 mb,Matrixlf2* mrt) {
    // Matrixlf2 mc;
    mrt->a11 = ma.a11*mb.a11 + ma.a12*mb.a21;
    mrt->a12 = ma.a11*mb.a12 + ma.a12*mb.a22;
    mrt->a21 = ma.a21*mb.a11 + ma.a22*mb.a21;
    mrt->a22 = ma.a21*mb.a12 + ma.a22*mb.a22;
    // for (int i=0;i<2;i++) {
    //     for (int j=0;j<2;j++) {
    //         //mc.
    //     }
    // }
}


// init the MatrixNN anf fill the MatrixNN with the valude of" fillwith".
// return NULL when the malloc failed
MatrixNN* init_MatrixNN(MatrixNN* mptr,const Mshape shape,const double fillwith) {
    if (mptr == NULL) {
        return NULL; // malloc failed
    }

    mptr->shape = shape;
    mptr->matrix = (double**)calloc(shape.lines, sizeof(double*));
    if (mptr->matrix == NULL) {
        return NULL;
    }

    for (size_t i=0;i<shape.lines;i++) {
        mptr->matrix[i] = (double*)calloc(shape.rows, sizeof(double));
        if (mptr->matrix[i] == NULL) {
            for (size_t j=0;j<i;j++) {
                free(mptr->matrix[j]);
            }
            free(mptr->matrix);
            mptr->matrix = NULL;
            return NULL;
        }
        for (size_t j=0;j<shape.rows;j++) {
            mptr->matrix[i][j] = fillwith; // fill the new MatrixNN with the valude of "fillwith"
        }
    }
    return mptr;
}

void MatrixNN_free(MatrixNN matrix) {
    for (size_t i=0;i<matrix.shape.lines;i++) {
        free(matrix.matrix[i]);
    }
    free(matrix.matrix);
    matrix.matrix = NULL;
    matrix.shape = (Mshape) {0, 0};
}

int MatrixNN_set(MatrixNN matrix, const position pos, const double v) {
    if (pos.line<matrix.shape.lines&&pos.row<matrix.shape.rows) {
        matrix.matrix[pos.line][pos.row] = v;
        return 0;
    }
    printf("Debug: insert position out of range: (line= %zu, row= %zu)\n", pos.line, pos.row);
    return -1;

}

// default return 0 if the acquired position is out of range
double MatrixNN_get(MatrixNN matrix, const position pos) {
    if (pos.line<matrix.shape.lines&&pos.row<matrix.shape.rows) {
        return matrix.matrix[pos.line][pos.row];
    }
    printf("Debug: get a value given position out of range: (line= %zu, row= %zu)\n",pos.line,pos.row);
    return 0.0;
}

void print_MatrixNN(const MatrixNN matrix,int prec) {
    if (matrix.matrix == NULL) {
        puts("(null matrix)");
        return;
    }

    size_t lines = matrix.shape.lines;
    size_t rows = matrix.shape.rows;

    printf("Matrix %zu x %zu\n", lines, rows);
    printf("   ");
    for (size_t j=0;j<rows;j++) {
        printf(" %*zu", 12, j);
    }
    putchar('\n');

    for (size_t i=0;i<lines;i++) {
        printf("%2zu |", i);
        for (size_t j=0;j<rows;j++) {
            printf(" %.*f", prec, matrix.matrix[i][j]);
        }
        putchar('\n');
    }
}