#include "regression.h"

#include "matrix.h"
#include "smath.h"
#include "dataset.h"
#include <complex.h>
#include <stdlib.h>

/*
vMatrix:
src:
    v1 v2 v3 v4 ... vn
p1 
p2 
preds:
    v1 v2 v3 v4 ... vn
p1 
p2 
*/
double fn_loss_j_VecN(const VecN exp, const VecN preds) {
    double sum = 0.0;
    // get min dim
    size_t len = exp.dimension > preds.dimension ? exp.dimension : preds.dimension;
    double delta = 0.0;
    for (size_t i=0;i<len;i++) {
        delta = preds.vector[i]-exp.vector[i];

        sum += delta * delta; // pow(preds.vector[i]-src.vector[i], 2); // optimise for performance
    }
    return sum / len;
}

double fn_loss_j_carr(const double* exp, const double* preds, const size_t count) {
    double sum = 0.0;
    double delta = 0.0;
    for (size_t i=0;i<count;i++) {
        delta = preds[i] - exp[i];
        sum += delta * delta;
    }
    return sum / count;
}

double fn_loss_j_ridge_with_linear_Nd_model(const linear_Nd_model model, const vMatrix src, const vVecN expect, const double lambda) {
    size_t len = src.shape.lines<expect.dimension ? src.shape.lines : expect.dimension;
    double* tmparr = (double*) calloc(model.para.degree, sizeof(double));
    pred_nd_linear_batch_vMatrix_arr(model, src, tmparr);
    VecN preds = {
        model.para.degree,
        tmparr
    };
    double sum = 0.0;
    sum += fn_loss_j_VecN(expect, preds);
    double tmp = 0.0;
    for (size_t i=0;i<model.para.degree;i++) {
        tmp += model.para.k[i] * model.para.k[i];
    }
    return sum / (2*len) + lambda * tmp / 2;

}

void calc_Nd_linear_grad_loss_j_ridge(const linear_Nd_model* model, const size_t para_id, const vMatrix src, const vVecN expect, const double lambda, const double learn_rate, const size_t max_iter) {
    const size_t count = src.shape.lines;
    double grad_k_tmp[model->para.degree];
    for (size_t i=0;i<model->para.degree;i++) { // init
        grad_k_tmp[i] = 0.0;
    }

    for (size_t iter=0;iter<max_iter;iter++) {
        for (size_t j=0;j<src.shape.lines;j++) {
            double x = vMatrix_get(src, (Mposition) {j, 0});
            double pred = pred_nd_linear_arr(*model, vMatrix_getline_arr(src, 0), model->para.degree);
            double err = expect.vector[0] - pred;
            grad_k_tmp[0] += -err;

            for (size_t i=1;i<model->para.degree;i++) {
                double x = vMatrix_get(src, (Mposition) {j, i});
                double pred = pred_nd_linear_arr(*model, vMatrix_getline_arr(src, i), model->para.degree);
                double err = expect.vector[i] - pred;            
                grad_k_tmp[i] += -err * x;
            }

        }
        grad_k_tmp[0] /= count;
        model->para.k[0] -= learn_rate * grad_k_tmp[0];
        for (size_t i=1;i<model->para.degree;i++) {
            grad_k_tmp[i] /= count;
            grad_k_tmp[i] += lambda * model->para.k[i];
            model->para.k[i] -= learn_rate * grad_k_tmp[i];
        }
    }
}

double pred_nd_unitary_vecn(const unitary_Nd_model model, const VecN inputs) {
    /*
    model.para = b0,b1,b2,b3,b4,b5,
    y = b0*x^0 +b1*x^1 + b2*x^2 + b3*x^3
    */
    double y = 0.0;
    for (size_t i=0;i<model.para.degree +1;i++) {
        y += model.para.k[i] * pow(inputs.vector[i], i);
    }
    return y;
}

double pred_nd_unitary_arr(const unitary_Nd_model model, const double* inputs, const size_t count) {
    double y = 0.0;
    if (count!=model.para.degree) {
        printf("Debug: inputs count(%zu) doesn't match model.para.degree(%zu\n", count, model.para.degree);
        return 0.0;
    }
    for (size_t i=0;i<model.para.degree +1;i++) {
        y += model.para.k[i] * pow(inputs[i], i);
    }
    return y;
}

// return the number that's successfully processed
// process a batch of arr, result written in arr
size_t pred_nd_unitary_batch_arr_arr(const unitary_Nd_model model, const double** inputs, const size_t count, double* output) {
    size_t i=0;
    for (i=0;i<count;i++) {
        output[i] = pred_nd_unitary_arr(model, inputs[i], model.para.degree);
    }
    return i;
}




/*

k0,k1,k2,k3,k4,k5,...
  ,x1,x2,x3,x4,x5,...

*/
double pred_nd_linear_arr(const linear_Nd_model model, const double* inputs, const size_t count) {
    double y = model.para.k[0];
    if (count!=model.para.degree) {
        printf("Debug: inputs count(%zu) doesn't match model.para.degree(%zu\n", count, model.para.degree);
        return 0.0;
    }
    for (size_t i=1;i<model.para.degree +1;i++) {
        y += model.para.k[i] * inputs[i];
    }
    return y;
}

double pred_nd_linear_vecn(const linear_Nd_model model, const VecN inputs) {
    double y = model.para.k[0];
    if (inputs.dimension!=model.para.degree) {
        printf("Debug: (VecN)inputs.dimension (%zu) doesn't match model.para.degree(%zu\n", inputs.dimension, model.para.degree);
        return 0.0;
    }
    for (size_t i=1;i<model.para.degree +1;i++) {
        y += model.para.k[i] * inputs.vector[i];
    }
    return y;
}




// return the number that's successfully processed
// process a batch of arr, result written in arr
size_t pred_nd_linear_batch_arr_arr(const linear_Nd_model model, const double** inputs, const size_t count, double* output) {
    size_t i=0;
    for (i=0;i<count;i++) {
        output[i] = pred_nd_linear_arr(model, inputs[i], model.para.degree);
    }
    return i;
}

// process a vMatrix of value, result written in arr
size_t pred_nd_linear_batch_vMatrix_arr(const linear_Nd_model model, const vMatrix matrix, double* output) {
    size_t i=0;
    for (i=0;i<matrix.shape.lines;i++) {
        output[i] = pred_nd_linear_arr(model, vMatrix_getline_arr(matrix, i), model.para.degree);
    }
    return i;
}

