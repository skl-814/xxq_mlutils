#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "matrix.h"
#include "smath.h"

// #include "random.h"

// helper func

static inline size_t _get_integer_length(long long num) {
    size_t len = 0;
    do {
        len++;
        num /= 10;
    } while(num>0);

    return len;
}

// return the init Matrix's ptr. if failed,return NULL.
vMatrix* _vMatrix_init(vMatrix* m, Mshape shape) {
    m->shape = shape;
    m->data = (double*) calloc(shape.lines*shape.rows, sizeof(double));
    if (m->data==NULL) {
        printf("Debug: cannot calloc memory for init the Matrix\n");
        return NULL;
    }
    return m;
}

// return the init Matrix's ptr. if failed,return NULL.
vMatrix* vMatrix_init(vMatrix* m, Mshape shape) {
    if (m==NULL) {
        printf("Debug: empty pointer used for vMatrix_init;\n");
        return NULL;
    }
    m->shape = shape;

    if (m->data!=NULL) {
        free(m->data);
    }
    m->data = (double*) calloc(shape.lines*shape.rows, sizeof(double));
    if (m->data==NULL) {
        printf("Debug: cannot calloc memory for init the Matrix\n");
        return NULL;
    }
    return m;
}

void _vMatrix_free(vMatrix* m) {
    free(m->data);
    m->shape = (Mshape) {0, 0};
    m->data = NULL;
}

void vMatrix_free(vMatrix* m) {
    if (m==NULL) {
        return;
    }
    free(m->data);
    m->shape = (Mshape) {0, 0};
    m->data = NULL;
}

static inline double* _vMatrix_set(vMatrix m, const Mposition pos, const double value) {
    m.data[m.shape.rows*pos.line + pos.row] = value;
    return &m.data[m.shape.rows*pos.line + pos.row];

}

static inline void _vMatrix_set_only(vMatrix m, const Mposition pos, const double value) {
    m.data[m.shape.rows*pos.line + pos.row] = value;
}

// return the ptr of the element that is set. return NULL if failed
double* vMatrix_set(vMatrix m, const Mposition pos, const double value) {
    if (pos.line<m.shape.lines&&pos.row<m.shape.rows) {
        m.data[m.shape.rows*pos.line + pos.row] = value;
        return &m.data[m.shape.rows*pos.line + pos.row];
    }
    return NULL;
}

static inline double _vMatrix_get(const vMatrix m, const Mposition pos) {
    return m.data[m.shape.rows*pos.line + pos.row];
}

// if failed, return 0 as default
double vMatrix_get(const vMatrix m, const Mposition pos) {
    if (pos.line<m.shape.lines&&pos.row<m.shape.rows) {
        return m.data[m.shape.rows*pos.line + pos.row];
    }
    printf("Debug: acquired position of value is out of range: (line=%zu, row=%zu)\n", pos.line, pos.row);
    return 0;
}

double* vMatrix_getline_arr(const vMatrix m, size_t line) {
    if (line<m.shape.lines) {
        return m.data + m.shape.rows*line;
    }
    printf("Debug: the acquired line=%zu is out of range\n", line);

    return NULL;
}

// return a view of a line, avoid deep copy
vVecN vMatrix_getline(const vMatrix m, size_t line) {
    if (line<m.shape.lines) {
        return (vVecN) {
            m.shape.rows,
            m.data + m.shape.rows*line,
        };
            //m.data + m.shape.lines*line

    }
    printf("Debug: the acquired line=%zu is out of range\n", line);

    return (VecN) {
        0,
        NULL
    };
}

// return a double array of a line, but deep copy
// note: for common use of getting a value,use vMatrix_get() instead as this cannot create a view of a row of matrix,it copys data to a new mem
double* vMatrix_getrow_arr(const vMatrix m, size_t row) {
    if (row<m.shape.rows) {
        double* arr = (double*) calloc(m.shape.lines, sizeof(double));
        if (arr==NULL) {
            printf("Debug: cannot calloc memory to store the acquired row\n");
            return NULL;
        }
        for (size_t i=0;i<m.shape.lines;i++) {
            arr[i] = m.data[m.shape.rows*i + row];
        }
        return arr;
    }
    printf("Debug: the acquired row=%zu is out of range\n", row);
    return NULL;
}

// return a VecN of a line, but deep copy
// note: use vMatrix_get() instead as this cannot create a view of a row of matrix,it copys data to a new mem
VecN vMatrix_getrow(const vMatrix m, size_t row) {
    if (row<m.shape.rows) {
        double* arr = (double*) calloc(m.shape.lines, sizeof(double));
        if (arr==NULL) {
            printf("Debug: cannot calloc memory to store the acquired row\n");
            return (VecN) {
                0,
                NULL
            };
        }
        for (size_t i=0;i<m.shape.lines;i++) {
            arr[i] = m.data[m.shape.rows*i + row];
        }
        return (VecN) {
            m.shape.lines,
            arr
        };
    }
    printf("Debug: the acquired row=%zu is out of range\n", row);
    return (VecN) {
        0,
        NULL
    };
}

// note: you should use vMatrix_init() to allocate mem for matrix first, then you can ues it to fill a line fo the matrix
// this function use memcpy
// return the number of elements that were filled (matrix.shape.rows)
size_t vMatrix_line_from_arr(vMatrix matrix, const double* arr, size_t line) {
    double* dst = matrix.data+matrix.shape.rows*line;
    memcpy(dst, arr, matrix.shape.rows* sizeof(double));
    return matrix.shape.rows;
}

// note: you should use vMatrix_init() to allocate mem for matrix first, then you can ues it to fill a line fo the matrix
// this function use memcpy
// return the number of elements that were filled (min of matrix.shape.rows and vec.dimension)
size_t vMatrix_line_from_VecN(vMatrix matrix, const VecN vec, size_t line) {
    double* dst = matrix.data+matrix.shape.rows*line;
    // get the min len
    size_t len = matrix.shape.rows<vec.dimension ? matrix.shape.rows:vec.dimension;
    memcpy(dst, vec.vector, len* sizeof(double));
    return len;
}


// note: you should use vMatrix_init() to allocate mem for matrix first, then you can ues it to fill a line fo the matrix
// return the number of elements that were filled (should be matrix.shape.lines)
size_t vMatrix_row_from_arr(vMatrix matrix, const double* arr, size_t row) {
    size_t i=0;
    for (i=0;i<matrix.shape.lines;i++) {
        matrix.data[matrix.shape.rows*i + row] = arr[i];
    }
    return i;
}

// note: you should use vMatrix_init() to allocate mem for matrix first, then you can ues it to fill a line fo the matrix
// return the number of elements that were filled (min ofmatrix.shape.lines and vec.dimension)
size_t vMatrix_row_from_VecN(vMatrix matrix, const VecN vec, size_t row) {
    size_t len = matrix.shape.lines<vec.dimension ? matrix.shape.lines : vec.dimension;
    for (size_t i=0;i<len;i++) {
        matrix.data[matrix.shape.rows*i + row] = vec.vector[i];
    }
    return len;
}

void print_vMatrix(const vMatrix matrix,int prec) {
    if (matrix.data == NULL) {
        puts("(null matrix)");
        return;
    }

    size_t lines = matrix.shape.lines;
    size_t rows = matrix.shape.rows;

    printf("Matrix %zu x %zu\n", rows, lines);
    printf("   ");
    for (size_t j=0;j<rows;j++) {
        printf(" %*zu", 12, j);
    }
    putchar('\n');

    char line_indexfmt[16];
    sprintf(line_indexfmt, "%%%zuzu |", _get_integer_length(lines));
    // puts(line_indexfmt);
    for (size_t i=0;i<lines;i++) {
        // printf("%zu |", i);
        printf(line_indexfmt, i);
        for (size_t j=0;j<rows;j++) {
            printf(" %12.*f", prec, matrix.data[matrix.shape.rows*i + j]);
        }
        putchar('\n');
    }
}

// copy a matrix to another, or more exactly,make a copy of it,
// the target vMatrix will be set as same as the source.
// be careful when use it
vMatrix* vMatrix_copy(const vMatrix src, vMatrix* dst) {
    if (dst==NULL) {
        printf("Debug: dst is NULL.return NULL instead do anything.\n");
        return NULL;
    }
    if (!Mshape_eq(src.shape, dst->shape)) {
        _vMatrix_free(dst);
        if ( _vMatrix_init(dst, src.shape) == NULL) {
            printf("Debug: failed to malloc memory for new matrix.\n");
            return NULL;
        }
    }
    
    memcpy(dst->data, src.data, dst->shape.lines*dst->shape.rows * sizeof(double));
    return dst;
}

// deep copy form a view to a VecN, support modify tha don't influence the source matrix
VecN vVecN_to_VecN(VecN dst, const vVecN src) {
    dst.dimension = src.dimension;
    if (dst.vector==NULL) {// malloc for memory
        dst.vector = (double*) calloc(dst.dimension, sizeof(double));
    }
    memcpy(dst.vector, src.vector, dst.dimension* sizeof(double));
    return dst;
}

// this func is designed for linear regression(smath.h) only
// return how many Vec2 were assigned with value
size_t vMatrix_to_LVector2(const vMatrix m, LVector2 lvec) {
    if (m.shape.lines==2&&lvec.len==m.shape.rows) {
        size_t i=0;
        for (i=0;i<m.shape.rows;i++) {
            // sassign (x, y)
            lvec.vector[i] = (Vec2) {m.data[m.shape.rows*0 + i], m.data[m.shape.rows*1 + i]};
        }
        return i;

    } else {
        printf("Debug: un-paired shape of vMatrix(shape=(lines=%zu, rows=%zu)) and LVector2 (len=%zu\n", m.shape.lines, m.shape.rows, lvec.len);
        return 0;
        
    }
}

// vMatrix[line1] tox,vMatrix[line2] to y
// return how many Vec2 were assigned with value
size_t vMatrix_line_to_LVector2(const vMatrix m, LVector2* lvec, size_t line1, size_t line2) {
    if (lvec->len==m.shape.rows) {
        size_t i=0;
        for (i=0;i<m.shape.rows;i++) {
            // sassign (x, y)
            lvec->vector[i] = (Vec2) {m.data[m.shape.rows*line1 + i], m.data[m.shape.rows*line2 + i]};
        }
        return i;

    } else {
        printf("Debug: un-paired shape of vMatrix(shape=(lines=%zu, rows=%zu)) and LVector2 (len= %zu)\n", m.shape.lines, m.shape.rows, lvec->len);
        return 0;
        
    }
}
// vMatrix[row1] tox,vMatrix[row2] to y
// return how many Vec2 were assigned with value
size_t vMatrix_row_to_LVector2(const vMatrix m, LVector2* lvec, size_t row1, size_t row2) {
    if (lvec->len==m.shape.lines) {
        size_t i=0;
        for (i=0;i<m.shape.lines;i++) {
            // sassign (x, y)
            lvec->vector[i] = (Vec2) {m.data[m.shape.rows*i + row1], m.data[m.shape.rows*i + row2]};
        }
        return i;

    } else {
        printf("Debug: un-paired shape of vMatrix(shape=(lines=%zu, rows=%zu)) and LVector2 (len= %zu)\n", m.shape.lines, m.shape.rows, lvec->len);
        return 0;
        
    }
}



// Matrix maths

// return (vMatrix*) mb
// return NULL if ma and mb have different shape.
vMatrix* vMatrix_transpose(const vMatrix ma, vMatrix* mb) {
    if (mb==NULL) {
        printf("Debug: mb is NULL.return NULL.\n");
        return NULL;
    }
    if (ma.shape.lines==mb->shape.rows&&ma.shape.rows==mb->shape.lines) {
        for (size_t i=0;i<ma.shape.lines;i++) {
            for (size_t j=0;j<ma.shape.rows;j++) {
                mb->data[mb->shape.rows*j + i] = ma.data[ma.shape.rows*i + j];
            }
        }
        return mb;
    }
    printf("Debug: wrong matrix shape.cannot transposen.\n");
    return NULL;
}

// another version of vMatrix_transpose, return a new vMatrix* as result. please remember to free the result after use it
vMatrix* vMatrix_transpose_rt(const vMatrix ma) {
    vMatrix* mb = (vMatrix*) malloc(sizeof(vMatrix));
    if (mb==NULL) {
        printf("Debug: malloc for result matrix failed.\n");
        return NULL;
    }

    if (_vMatrix_init(mb, (Mshape) {ma.shape.rows, ma.shape.lines})==NULL) {
        printf("Debug: error to init the result vMatrix,likely to be calloc failed\n");
        free(mb);
        return NULL;
    }
    for (size_t i=0;i<ma.shape.lines;i++) {
        for (size_t j=0;j<ma.shape.rows;j++) {
            mb->data[mb->shape.rows*j + i] = ma.data[ma.shape.rows*i + j];
        }
    }
    return mb;
}

// return 0 if succeed, -2 if mc is NULL, 1 if ma,mb have same shape but mc is different.other situation returns -1.
int vMatrix_add(const vMatrix ma, const vMatrix mb, vMatrix* mc) {
    if (mc==NULL) {
        return -2;
    }
    // check if matrix has the same shape
    if ( Mshape_eq(ma.shape, mb.shape)&&Mshape_eq(mb.shape,mc->shape)&&Mshape_eq(ma.shape, mc->shape) ) {
        for (size_t i=0;i<ma.shape.lines;i++) {
            for (size_t j=0;j<ma.shape.rows;j++) {
                mc->data[ma.shape.rows*i + j] = ma.data[ma.shape.rows*i + j] + mb.data[ma.shape.rows*i + j];
            }
        }
        return 0;
    } else if ( Mshape_eq(ma.shape, mb.shape) ){
        return 1;
    } 
    return -1;
}

// another version of vMatrix_add, return a new vMatrix* as result. please remember to free the result after use it
// return the ptr of result vMatrix,
// return NULL if failed (the shape of ma and me is different, or failed to init the new vMatrix )
vMatrix* vMatrix_add_rt(const vMatrix ma, const vMatrix mb) {
    vMatrix* mc = (vMatrix*) malloc(sizeof(vMatrix));
    if (mc==NULL) {
        printf("Debug:failed to malloc for result matrix.\n");
        return NULL;
    }
    if ( Mshape_eq(ma.shape, mb.shape) ) {

        if (_vMatrix_init(mc, ma.shape)==NULL) {
            printf("Debug: error to init the result vMatrix,likely to be calloc failed\n");
            free(mc);
            return NULL;
        }
        for (size_t i=0;i<ma.shape.lines;i++) {
            for (size_t j=0;j<ma.shape.rows;j++) {
                mc->data[ma.shape.rows*i + j] = ma.data[ma.shape.rows*i + j] + mb.data[ma.shape.rows*i + j];
            }
        }
        return mc;
    }

    free(mc);
    return NULL;
}

// require mb.shape.lines = 1
// return 0 if succeed, 1 if ma,mb have required shape but mc is different.other situation returns -1
int vMatrix_add_broadcast_lines(const vMatrix ma, const vMatrix mb, vMatrix* mc) {
    if (mc==NULL) {
        printf("Debug: mc is NULL,cannot use as result container.\n");
        return -1;
    }

    // check if matrix has the same shape
    if (ma.shape.rows==mb.shape.rows&&mb.shape.lines==1&&Mshape_eq(ma.shape, mc->shape)) {
        for (size_t i=0;i<ma.shape.lines;i++) {
            for (size_t j=0;j<ma.shape.rows;j++) {
                mc->data[ma.shape.rows*i + j] = ma.data[ma.shape.rows*i + j] + mb.data[0 + j];
            }
        }
        return 0;
    } else if ( ma.shape.rows==mb.shape.rows&&mb.shape.lines==1 ){
        return 1;
    } 
    return -1;
}

// int vMatrix_mul_dot(const vMatrix ma, const vMatrix mb, vMatrix* mc)

// return 0 if succeed, 1 if m and rt have different shape, -1 for others,like rt == NULL
int vMatrix_scalar_mul(const vMatrix m, const double scalar, vMatrix* rt) {
    if (rt==NULL) {
        return -1;
    }
    if (Mshape_eq(m.shape, rt->shape) ) {
        for (size_t i=0;i<m.shape.lines;i++) {
            for (size_t j=0;j<m.shape.rows;j++) {
                rt->data[m.shape.rows*i + j] = scalar * m.data[m.shape.rows*i + j];
            }
        }
        return 0;
    }
    return 1;
}

// another version of vMatrix_scalar_mul, return a new vMatrix* as result. please remember to free the result after use it
// return NULL if failed to init the new vMatrix
vMatrix* vMatrix_scalar_mul_rt(const vMatrix m, const double scalar) {
    vMatrix* rt = (vMatrix*) malloc(sizeof(vMatrix));
    
    if (rt==NULL) {
        printf("Debug: error to init the result vMatrix,likely to be calloc failed\n");
        return NULL;
    }
    if (_vMatrix_init(rt, m.shape)==NULL) {
        // alloc mem for matrix failed
        free(rt);
        return NULL;
    }

    for (size_t i=0;i<m.shape.lines;i++) {
        for (size_t j=0;j<m.shape.rows;j++) {
            rt->data[m.shape.rows*i + j] = scalar * m.data[m.shape.rows*i + j];
        }
    }
    return rt;

}

// return 0 if succeed, 1 if m and rt have different shape, -1 for others,like rt == NULL
int vMatrix_handmard_mul(const vMatrix ma, const vMatrix mb, vMatrix* mc) {
    if (mc==NULL) {
        return -1;
    }
    if (Mshape_eq(ma.shape, mb.shape)&&Mshape_eq(ma.shape, mc->shape)) {
        for (size_t i=0;i<ma.shape.lines;i++) {
            for (size_t j=0;j<ma.shape.rows;j++) {
                mc->data[ma.shape.rows*i + j] = ma.data[ma.shape.rows*i + j] * mb.data[ma.shape.rows*i + j];
            }
        }
        return 0;
    }
    return 1;
}

// another version of vMatrix_handmard_mul, return a new vMatrix* as result. please remember to free the result after use it
// return NULL if failed to init the new vMatrix
vMatrix* vMatrix_handmard_mul_rt(const vMatrix ma, const vMatrix mb) {
    if (Mshape_eq(ma.shape, mb.shape)) {
        vMatrix* mc = (vMatrix*) malloc(sizeof(vMatrix));
        
        if (mc==NULL) {
            printf("Debug: error to init the result vMatrix,likely to be calloc failed\n");
            free(mc);
            return NULL;
        }
        if (_vMatrix_init(mc, ma.shape)==NULL) {
            // failed to alloc mem for matrix
            free(mc);
            return NULL;
        }

        for (size_t i=0;i<ma.shape.lines;i++) {
            for (size_t j=0;j<ma.shape.rows;j++) {
                mc->data[ma.shape.rows*i + j] = ma.data[ma.shape.rows*i + j] * mb.data[ma.shape.rows*i + j];
            }
        }
        return mc;
        
    }
    printf("Debug: ma.shape and mb.shape isn't the same\n");
    return NULL;
}


/*
example

ma
m1: (3x4)
a11,a12,a13,a14
a21,a22,a23,a24
a31,a32,a33,a34

mb
m2: (5x3)
b11,b12,b13
b21,b22,b23
b31,b32,b33
b41,b42,b43
b51,b52,b53
counter = 4

c_ij = a_ik * b_kj

*/


// // return 0 if succeeded, 1 if ma.shape and mb.shape dismatch, other situation return -1
// int vMatrix_mul(const vMatrix ma, const vMatrix mb, vMatrix* mc) {
//     const vMatrix* m1;
//     const vMatrix* m2;

//     size_t counter = 0;
//     if (ma.shape.lines==mb.shape.rows) {
//         m1 = &ma;
//         m2 = &mb;

//         counter = ma.shape.lines;
//     } else if (mb.shape.lines==ma.shape.rows) {
//         m1 = &mb;
//         m2 = &ma;

//         counter = mb.shape.lines;
//     } else {
//         return 1;
//     }
//     if ( !(mc->shape.rows==m1->shape.rows&&mc->shape.lines==m2->shape.lines) ) {
//         return -1;
//     }
//     for (size_t i=0;i<mc->shape.lines;i++) {
//         for (size_t j=0;j<mc->shape.rows;j++) {
//             double tmp = 0.0;
//             for (size_t k=0;k<counter;k++) {
//                 tmp += vMatrix_get(*m2, (Mposition) {j, k}) * vMatrix_get(*m1, (Mposition) {k, i});
//             }
//             mc->data[mc->shape.rows*i + j] = tmp;
//         }
//     }
//     return 0;

// }

// return 0 if succeeded, 1 if ma.shape and mb.shape dismatch, return 2 if mc is NULL, other situation return -1
int vMatrix_mul(const vMatrix ma, const vMatrix mb, vMatrix* mc) {
    if (mc == NULL) {
        return 2;
    }
    if (ma.shape.rows != mb.shape.lines) {
        return 1;
    }
    if (!Mshape_eq(mc->shape, (Mshape) {ma.shape.lines, mb.shape.rows})) {
        return -1;
    }
    size_t M = ma.shape.lines;
    size_t K = ma.shape.rows;
    size_t N = mb.shape.rows;

    for (size_t i=0;i<M;i++) {
        for (size_t j=0;j<N;j++) {
            double tmp = 0.0;
            for (size_t k=0;k<K;k++) {
                tmp += ma.data[K*i+k] * mb.data[N*k+j];
                // tmp += _vMatrix_get(ma, (Mposition) {i, k}) * _vMatrix_get(mb, (Mposition) {k, j});
            }
            _vMatrix_set_only(*mc, (Mposition) {i, j}, tmp);

        }
    }
    return 0;
}

// return 0 if succeeded, 1 if ma.shape and mb.shape dismatch, return 2 if mc is NULL, other situation return -1
int vMatrix_mul2(const vMatrix ma, const vMatrix mb, vMatrix* mc) {
    if (mc == NULL) {
        return 2;
    }
    if (ma.shape.rows != mb.shape.lines) {
        return 1;
    }
    if (!Mshape_eq(mc->shape, (Mshape) {ma.shape.lines, mb.shape.rows})) {
        return -1;
    }
    size_t M = ma.shape.lines;
    size_t K = ma.shape.rows;
    size_t N = mb.shape.rows;

    memset(mc->data, 0, M*N*sizeof(double));
    for (size_t i=0;i<M;i++) {
        double* restrict c_row = mc->data + N*i;
        for (size_t k=0;k<K;k++) {
            const double a_ik = ma.data[K*i+k];
            const double* restrict b_row = mb.data + N*k;
            for (size_t j=0;j<N;j++) {
                c_row[j] += a_ik * b_row[j];
            }
        }
    }

    // for (size_t i=0;i<M;i++) {
    //     for (size_t j=0;j<N;j++) {
    //         double tmp = 0.0;
    //         for (size_t k=0;k<K;k++) {
    //             tmp += ma.data[K*i+k] * mb.data[N*k+j];
    //             // tmp += _vMatrix_get(ma, (Mposition) {i, k}) * _vMatrix_get(mb, (Mposition) {k, j});
    //         }
    //         _vMatrix_set(*mc, (Mposition) {i, j}, tmp);

    //     }
    // }
    return 0;
}

// // return NULL if failed.
// vMatrix* vMatrix_mul_rt(const vMatrix ma, const vMatrix mb) {
    
//     const vMatrix* m1;
//     const vMatrix* m2;

//     size_t counter = 0;
//     if (ma.shape.lines==mb.shape.rows) {
//         m1 = &ma;
//         m2 = &mb;

//         counter = ma.shape.lines;
//     } else if (mb.shape.lines==ma.shape.rows) {
//         m1 = &mb;
//         m2 = &ma;

//         counter = mb.shape.lines;
//     } else {
//         printf("Debug: mismatch shape for ma,mb: those two matrix cannot mul\n");
//         return NULL;
//     }

//     vMatrix* mc = (vMatrix*) malloc(sizeof(vMatrix));
//     if (mc==NULL) {
//         printf("Debug: error to malloc for the result vMatrix,likely to be malloc failed\n");
//         return NULL;
//     }
//     vMatrix_init(mc, (Mshape) {m2->shape.lines, m1->shape.rows});

//     if (mc->data==NULL) {
//         printf("Debug: error to init the result vMatrix,likely to be calloc failed\n");
//         return NULL;
//     }

//     for (size_t i=0;i<mc->shape.lines;i++) {
//         for (size_t j=0;j<mc->shape.rows;j++) {
//             double tmp = 0.0;
//             for (size_t k=0;k<counter;k++) {
//                 tmp += vMatrix_get(*m2, (Mposition) {j, k}) * vMatrix_get(*m1, (Mposition) {k, i});
//             }
//             mc->data[mc->shape.rows*i + j] = tmp;
//         }
//     }
//     return mc;

// }

// return NULL if failed.
vMatrix* vMatrix_mul_rt(const vMatrix ma, const vMatrix mb) {
    if (ma.shape.rows != mb.shape.lines) {
        return NULL;
    }

    size_t M = ma.shape.lines;
    size_t K = ma.shape.rows;
    size_t N = mb.shape.rows;

    vMatrix* mc = (vMatrix*) malloc(sizeof(vMatrix));
    if (mc==NULL) {
        printf("Debug: error to malloc for the result vMatrix,likely to be malloc failed\n");
        return NULL;
    }
    
    if (_vMatrix_init(mc, (Mshape) {M, N}) == NULL) {
        printf("Debug: error to init for the result vMatrix,likely to be calloc failed\n");
        free(mc);
        return NULL;
    }

    for (size_t i=0;i<M;i++) {
        for (size_t j=0;j<N;j++) {
            double tmp = 0.0;
            for (size_t k=0;k<K;k++) {
                tmp += ma.data[K*i+k] * mb.data[N*k+j];
                // tmp += _vMatrix_get(ma, (Mposition) {i, k}) * _vMatrix_get(mb, (Mposition) {k, j});
            }
            _vMatrix_set_only(*mc, (Mposition) {i, j}, tmp);

        }
    }
    return mc;
}

// return NULL if failed.
vMatrix* vMatrix_mul_rt2(const vMatrix ma, const vMatrix mb) {
    if (ma.shape.rows != mb.shape.lines) {
        return NULL;
    }

    size_t M = ma.shape.lines;
    size_t K = ma.shape.rows;
    size_t N = mb.shape.rows;

    vMatrix* mc = (vMatrix*) malloc(sizeof(vMatrix));
    if (mc==NULL) {
        printf("Debug: error to malloc for the result vMatrix,likely to be malloc failed\n");
        return NULL;
    }
    if (_vMatrix_init(mc, (Mshape) {M, N}) == NULL) {
        printf("Debug: error to init for the result vMatrix,likely to be calloc failed\n");
        free(mc);
        return NULL;
    }
    memset(mc->data, 0, M*N*sizeof(double));
    for (size_t i=0;i<M;i++) {
        double* restrict c_row = mc->data + N*i;
        for (size_t k=0;k<K;k++) {
            const double a_ik = ma.data[K*i+k];
            const double* restrict b_row = mb.data + N*k;
            for (size_t j=0;j<N;j++) {
                c_row[j] += a_ik * b_row[j];
            }
        }
    }

    // for (size_t i=0;i<M;i++) {
    //     for (size_t j=0;j<N;j++) {
    //         double tmp = 0.0;
    //         for (size_t k=0;k<K;k++) {
    //             tmp += ma.data[K*i+k] * mb.data[N*k+j];
    //             // tmp += _vMatrix_get(ma, (Mposition) {i, k}) * _vMatrix_get(mb, (Mposition) {k, j});
    //         }
    //         _vMatrix_set(*mc, (Mposition) {i, j}, tmp);

    //     }
    // }
    return mc;
}


// return 0.0 if failed,like when the matrix doesn't has shape of N*N
double vMatrix_trace(const vMatrix m) {
    double sum = 0.0;
    if (m.shape.lines==m.shape.rows) {
        for (size_t i=0;i<m.shape.lines;i++) {
            sum += m.data[m.shape.rows*i + i];
        }
    } else {
        printf("the matrix doesn't has the shape of N*N,return 0.0 defaultly.\n");
    }
    return sum;
}

// return 0 if succeeded, 1 if wrong shape, -1 for other case
int vMatrix_cofactor(const vMatrix m, const Mposition pos, vMatrix* rt) {
    if (rt == NULL) {
        printf("Debug: rt is NULL,not a inited vMatrix.ruturn NULL.\n");
        return -1;
    }
    if (
        rt->shape.lines==m.shape.lines-1&&rt->shape.rows==m.shape.rows-1
        &&rt->shape.lines==rt->shape.rows
        &&rt->shape.lines>1&&rt->shape.rows>1
    ) {
        // size_t l = m.shape.lines-1;
        size_t r = m.shape.rows-1;
        int l_bias=0;
        int r_bias=0;
        for (size_t i=0;i<m.shape.lines-1;i++) {
            r_bias = 0; // reset for a new i
            if (i==pos.line) {
                l_bias++;
            }
            for (size_t j=0;j<m.shape.rows-1;j++) {
                if (j==pos.row) {
                    r_bias++;
                }
                rt->data[r*i + j] = m.data[m.shape.rows*(i + l_bias) + (j+r_bias)];
            }
        }
        return 0;
    }
    printf("Debug: unsutable shape for rt\n");
    return 1;
}

// return 0 if succeeded, 1 if wrong shape, -1 for other case
int vMatrix_algebraic_cofactor(const vMatrix m, const Mposition pos, vMatrix* rt) {
    if (rt == NULL) {
        printf("Debug: rt is NULL,not a inited vMatrix.ruturn NULL.\n");
        return -1;
    }

    if (
        rt->shape.lines==m.shape.lines-1&&rt->shape.rows==m.shape.rows-1
        &&rt->shape.lines==rt->shape.rows
        &&rt->shape.lines>1&&rt->shape.rows>1
    ) {
        // size_t l = m.shape.lines-1;
        size_t r = m.shape.rows-1;
        int l_bias=0;
        int r_bias=0;
        
        int element_sign=1;
        if ((pos.line+1+pos.row+1)%2==0) {
            element_sign=1;
        } else {
            element_sign = -1;
        }

        for (size_t i=0;i<m.shape.lines-1;i++) {
            r_bias = 0; // reset for a new i
            if (i==pos.line) {
                l_bias++;
            }
            for (size_t j=0;j<m.shape.rows-1;j++) {
                if (j==pos.row) {
                    r_bias++;
                }
                rt->data[r*i + j] = element_sign * m.data[(i+l_bias)*m.shape.rows + (j+r_bias)];
                // rt->data[r*i + j] = m.data[r*m.shape.rows + (j+r_bias)];

            }
        }
        // // add sign
        // int i = 0;
        // for (size_t j=0;j<rt->shape.rows;j++) {
        //     rt->data[r*i+j] = element_sign * rt->data[r*i+j];
        // }
        return 0;
    }
    printf("Debug: unsuitable shape for rt\n");
    return 1;
}

/*
a11,a12,
a21,a22,
*/
// for 2*2 vMatrix. return 0.0 if has wrong shape
double vMatrix_det_22(const vMatrix m) {
    if (m.shape.lines==2&&m.shape.rows==2) {
        double a11,a12,a21,a22;
        a11 = m.data[0];
        a12 = m.data[1];
        a21 = m.data[2];
        a22 = m.data[3];

        return a22*a11 - a21*a12;
    }
    return 0.0;
}

/*
a11,a12,a13,
a21,a22,a23,
a31,a32,a33,
*/
// for 3*3 vMatrix. return 0.0 if has wrong shape
double vMatrix_det_33(const vMatrix m) {
    if (m.shape.lines==3&&m.shape.rows==3) {
        double a11,a12,a13,
            a21,a22,a23,
            a31,a32,a33;
        
        a11 = m.data[0];
        a12 = m.data[1];
        a13 = m.data[2];

        a21 = m.data[3];
        a22 = m.data[4];
        a23 = m.data[5];

        a31 = m.data[6];
        a32 = m.data[7];
        a33 = m.data[8];
        
        double a = a11*a22*a33 + a31 *a12*a23 + a13 *a21*a32;
        double b = a31*a22*a13 + a11 *a32*a23 + a33 *a21*a12;
        return a - b;
    }
    return 0.0;
}

// should has n>=3
double _vMatrix_det_recursive(const vMatrix m, const size_t n) {

    // n==3: no need for 
    // NOTE: this for 3x3 aims to prevent input matrix of n<=3

    if (n==3) {
        return vMatrix_det_33(m);
    }

    // n > 3: need recursive
    vMatrix adets[n];
    double rt = 0.0;
    for (size_t i=0;i<n;i++) {
        Mposition pos = {0, i};
        // init & error handling
        if (_vMatrix_init(&adets[i], (Mshape) {n-1, n-1})==NULL) {
            printf("Debug: failed to alloc mem for algerbaic cofactor: calculating det\n");
            // clean trash
            for (size_t j=0;j<i;j++) {
                _vMatrix_free(&adets[j]);
            }
            return 0.0;
        }

        // rt += m.data[m.shape.rows*0 + i] * _vMatrix_det_recursive(adets[i], n-1);
        // get refactor
        vMatrix_cofactor(m, pos, &adets[i]);
        double sign = (i%2==0)? 1.0 : -1.0;
        // call self
        rt += sign * m.data[m.shape.rows*0 + i] * _vMatrix_det_recursive(adets[i], n-1);
    }
    
    // free mem
    for (size_t i=0;i<n;i++) {
        _vMatrix_free(&adets[i]);
    }
    return rt;
}

// note: this func might save some memory when recurse. should has n>=3
double _vMatrix_det_recursive2(const vMatrix m, const size_t n) {

    // n==3: no need for recursive
    // NOTE: this for 3x3 aims to prevent input matrix of n<=3
    if (n==3) {
        return vMatrix_det_33(m);
    }

    // n > 3: need recursive
    vMatrix adets;
    double rt = 0.0;
    for (size_t i=0;i<n;i++) {
        Mposition pos = {0, i};
        // init & error handling
        if (_vMatrix_init(&adets, (Mshape) {n-1, n-1})==NULL) {
            printf("Debug: failed to alloc mem for algerbaic cofactor: calculating det\n");
            return 0.0;
        }
        
        // get refactor
        vMatrix_cofactor(m, pos, &adets);
        // call self
        double sign = (i%2==0)? 1.0 : -1.0;
        rt += sign* m.data[m.shape.rows*0+i] * _vMatrix_det_recursive2(adets, n-1);
        
        // free mem
        _vMatrix_free(&adets);
    }
    

    return rt;
}

// for any n*n vMatrix. return 0.0 if has wrong shape
// use vMatrix_det_33() or vMatrix_det_22() in specific case for better performance
double vMatrix_det_recursive(const vMatrix m) {
    if (m.shape.lines==m.shape.rows) {
        size_t n = m.shape.lines;
        if (n>3) {
            return _vMatrix_det_recursive(m, n);
        } else if (n==3) {
            return vMatrix_det_33(m);
        } else if (n==2) {
            return vMatrix_det_22(m);
        } else if (n==1) {
            // only a value in a 1*1 matrix
            return m.data[0];
        }
    }
    // mathematically, empty matrix's det is 1
    return 1.0;
}

// // init the vMatrix and fill it with random value
// // return the init Matrix's ptr. if failed,return NULL.
// vMatrix* vMatrix_random_init(vMatrix* m, Mshape shape) {
//     m->shape = shape;
//     m->data = (double*) calloc(shape.lines*shape.rows, sizeof(double));
//     if (m->data==NULL) {
//         printf("Debug: cannot calloc memory for init the Matrix\n");
//         return NULL;
//     }
//     for (size_t i=0;i<m->shape.lines;i++) {
//         for (size_t j=i;j<m->shape.rows;j++) {
//             m->data[m->shape.rows*i + j] = randlf(-DBL_MAX, DBL_MAX);
//         }
//     }
//     return m;
// }

// apply func on every elememt of a vMatrix
// return 0 if succeed, 1 if the shape of m and rt is different
int vMatrix_apply_elementwise(const vMatrix m, vMatrix* rt, double(*func)(double) ) {
    if (rt==NULL) {
        printf("Debug: rt is NULL.return -1.\n");
        return -1;
    }

    if(Mshape_eq(m.shape, rt->shape)) {
        for (size_t i=0;i<m.shape.lines;i++) {
            for (size_t j=0;j<m.shape.rows;j++) {
                rt->data[m.shape.rows*i + j] = func( m.data[m.shape.rows*i + j] );
            }
        } 
        return 0;
    }
    return 1;
}

// apply func on every elememt of a vMatrix
// return 0 if succeed, 1 if the shape of m and rt is different
// this version cope with func that's has 2 arg,like the PReLU(x, learning_rate)
int vMatrix_apply_elementwise2(const vMatrix m, vMatrix* rt, double(*func)(double, double), const double val) {
    if (rt==NULL) {
        printf("Debug: mb is NULL.return NULL.\n");
        return -1;
    }

    if(Mshape_eq(m.shape, rt->shape)) {
        for (size_t i=0;i<m.shape.lines;i++) {
            for (size_t j=0;j<m.shape.rows;j++) {
                rt->data[m.shape.rows*i + j] = func( m.data[m.shape.rows*i + j], val);
            }
        } 
        return 0;
    }
    return 1;
}

// apply func on every elememt of a vMatrix
// return 0 if succeed, 1 if the shape of m and rt is different
vMatrix* vMatrix_apply_elementwise_rt(const vMatrix m, double(*func)(double) ) {
    vMatrix* rt = (vMatrix*) malloc(sizeof(vMatrix));
    if (rt==NULL) {
        printf("Debug: error to init the result vMatrix,likely to be calloc failed\n");
        return NULL;
    }
    
    if ( _vMatrix_init(rt, m.shape)==NULL ) {
        free(rt);
        return NULL;
    }
    if(Mshape_eq(m.shape, rt->shape)) {
        for (size_t i=0;i<m.shape.lines;i++) {
            for (size_t j=0;j<m.shape.rows;j++) {
                rt->data[m.shape.rows*i + j] = func( m.data[m.shape.rows*i + j] );
            }
        } 
        return rt;
    }
    return NULL;
}

double vMatrix_sum(const vMatrix m) {
    double sum = 0.0;
    for (size_t i=0;i<m.shape.lines;i++) {
        for (size_t j=0;j<m.shape.rows;j++) {
            sum += m.data[m.shape.rows*i + j];
        }
    }
    return sum;
}

// return the sum of a row of a vMatrix
double vMatrix_sum_row(const vMatrix m, const size_t row) {
    double sum = 0.0;
    for (size_t i=0;i<m.shape.lines;i++) {
        sum += m.data[m.shape.rows*i + row];
    }
    return sum;
}

// return the average of a row of a vMatrix
double vMatrix_ave_row(const vMatrix m, const size_t row) {
    return vMatrix_sum_row(m, row) / m.shape.lines;
}

Vec2 vMatrix_minmax_row(const vMatrix m, const size_t row) {
    double min = DBL_MAX;
    double max = -DBL_MAX;
    for (size_t i=0;i<m.shape.lines;i++) {
        double tmp = m.data[m.shape.rows*i + row];
        if (tmp>max) {
            max = tmp;
        }
        if (tmp<min) {
            min = tmp;
        }
    }
    Vec2 rt = {min, max};
    return rt;
}

double vMatrix_variance_row(const vMatrix m, const size_t row) {
    double ave = vMatrix_ave_row(m, row);
    double delta = 0.0;
    double sum = 0.0;
    for (size_t i=0;i<m.shape.lines;i++) {
        delta = m.data[m.shape.rows*i + row] - ave;
        sum += delta * delta;
    }
    return sum / m.shape.lines;
}
double vMatrix_std_deviation_row(const vMatrix m, const size_t row) {
    return sqrt(vMatrix_variance_row(m, row));
}

// return the sum of a line of a vMatrix
double vMatrix_sum_line(const vMatrix m, const size_t line) {
    double sum = 0.0;
    for (size_t i=0;i<m.shape.rows;i++) {
        sum += m.data[m.shape.rows*line + i];
    }
    return sum;
}

// return the average of a line of a vMatrix
double vMatrix_ave_line(const vMatrix m, const size_t line) {
    return vMatrix_sum_line(m, line) / m.shape.rows;
}

// statistics func.

// use Z-score to normize a row of a vMatrix
size_t vMatrix_norm_Zscore_row_arr(const vMatrix m, double* rt, const size_t row) {
    double ave = vMatrix_ave_row(m, row);
    double stdvar = vMatrix_std_deviation_row(m, row);

    size_t i=0;
    if (stdvar<1e-12) { // the std is 0,set data as all 0
        for (;i<m.shape.lines;i++) {
            rt[i] = 0.0;
        }
        return i; // should be m.shape.lines
        
    }

    for (i=0;i<m.shape.lines;i++) {
        rt[i] = (m.data[m.shape.rows*i + row] - ave) / stdvar;
    }
    return i;
    
}

// norm a row of a vMatrix
// `vec` should be a newly declared pointer with no memory allcated with it,as this func will alloc mem to it,this will return -2
// return 0 if succeeded, 1 if the vec.dimension and m.shape.lines os different, -1 if calloc failed, -2 if vec is NULL
int vMatrix_norm_Zscore_row_vecn(const vMatrix m, VecN* vec, const size_t row) {
    if (vec == NULL) {
        printf("Debug: vec is NULL.\n");
        return -2;
    }
    if (vec->dimension == m.shape.lines) {
        if (vec->vector != NULL) {
            printf("Debug: `vec` should be a newly declared pointer with no memory allcated with it,as this func will alloc mem to it.reject to do anything.\n");
            return -2;
        }
        vec->vector = (double*) calloc(m.shape.lines, sizeof(double));
        if (vec->vector==NULL) {
            printf("Debug: error to init the result vector,likely to be calloc failed\n");
            return -1;
        }

        double ave = vMatrix_ave_row(m, row);
        double stdvar = vMatrix_std_deviation_row(m, row);

        if (stdvar<1e-12) { // the std is 0,set data as all 0
            for (size_t i=0;i<m.shape.lines;i++) {
                vec->vector[i] = 0.0;
            }
            return 0; // should be m.shape.lines
            
        }

        for (size_t i=0;i<m.shape.lines;i++) {
            vec->vector[i] = (m.data[m.shape.rows*i + row] - ave) / stdvar;
        }
        return 0;
    } else {
        return 1;
    }
}

// another version of vMatrix_norm_Zscore_row_vecn, return a new VecN* as result. please remember to free the result after use it
VecN* vMatrix_norm_Zscore_row_vecn_rt(const vMatrix m, const size_t row) {
    VecN* vec = (VecN*) malloc(sizeof(VecN));
    if (vec == NULL) {
        printf("Debug: failed to malloc memory for result vector.\n");
        return NULL;
    }

    vec->dimension = m.shape.lines;
    vec->vector = (double*) calloc(m.shape.lines, sizeof(double));
    if (vec->vector==NULL) {
        printf("Debug: error to init the result vMatrix,likely to be calloc failed\n");
        free(vec);
        return NULL;
    }

    double ave = vMatrix_ave_row(m, row);
    double stdvar = vMatrix_std_deviation_row(m, row);

    size_t i=0;
    if (stdvar<1e-12) { // the std is 0,set data as all 0
        for (;i<m.shape.lines;i++) {
            vec->vector[i] = 0.0;
        }
        return vec; // should be m.shape.lines
        
    }

    for (i=0;i<m.shape.lines;i++) {
        vec->vector[i] = (m.data[m.shape.rows*i + row] - ave) / stdvar;
    }
    return vec;
    
}

// norm a vMatrix
// return 0 if succeeded, 1 if the m.shape and rt.shape os different, -1 if rt is NULL
int vMatrix_norm_Zscore_batch_vMatrix(const vMatrix m, vMatrix* rt) {
    if (rt==NULL) {
        printf("Debug: mb is NULL.return NULL.\n");
        return -1;
    }
    if (Mshape_eq(m.shape, rt->shape)) {
        for (size_t j=0;j<m.shape.rows;j++) {
            // each row
            double ave = vMatrix_ave_row(m, j);
            double stdvar  = vMatrix_std_deviation_row(m, j);
            // set all the row to 0 if stdvar is 0
            if (stdvar<1e-12) {
                for (size_t i=0;i<m.shape.lines;i++) {
                    rt->data[m.shape.rows*i + j] = 0;
                }
                continue;
            }

            for (size_t i=0;i<m.shape.lines;i++) {
                rt->data[m.shape.rows*i + j] = (m.data[m.shape.rows*i + j] - ave) / stdvar;
            }
        }
        return 0;
    }
    return 1;
}

// norm a vMatrix, and the change is write to itself
// return 0 if succeeded, 1 if the m.shape and rt.shape os different, -1 if m is NULL
int vMatrix_norm_Zscore_batch_self(vMatrix* m) {
    if (m==NULL) {
        printf("Debug: mb is NULL.return -1.\n");
        return -1;
    }
    for (size_t j=0;j<m->shape.rows;j++) {
        // each row
        double ave = vMatrix_ave_row(*m, j);
        double stdvar  = vMatrix_std_deviation_row(*m, j);
        
        // set all the row to 0 if stdvar is 0
        if (stdvar<1e-12) {
            for (size_t i=0;i<m->shape.lines;i++) {
                m->data[m->shape.rows*i + j] = 0;
            }
            continue;
        }

        for (size_t i=0;i<m->shape.lines;i++) {
            m->data[m->shape.rows*i + j] = (m->data[m->shape.rows*i + j] - ave) / stdvar;
        }
    }
    return 0;
}