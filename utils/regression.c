#include "regression.h"

#include "matrix.h"
#include "smath.h"
#include <stdlib.h>

int sign(const double x) {
    if (fabs(x)<1e-6) return 0;
    if (x<0) return -1;
    if (x>0) return 1;
    return 0;
}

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
    size_t len = exp.dimension<preds.dimension ? exp.dimension : preds.dimension;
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
    double* tmparr = (double*) calloc(src.shape.lines, sizeof(double));
    pred_nd_linear_batch_vMatrix_arr(model, src, tmparr);
    VecN preds = {
        src.shape.lines,
        tmparr
    };
    double sum = 0.0;
    sum += fn_loss_j_VecN(expect, preds);
    double tmp = 0.0;
    for (size_t i=1;i<=model.para.degree;i++) {
        tmp += model.para.k[i] * model.para.k[i];
    }
    return sum / len + lambda * tmp / 2;

}

double fn_loss_j_ridge(const linear_Nd_model model, const double lambda, const double *src, const double* output, const size_t count) {
    double sum1 = 0.0, sum2 = 0.0;
    for (size_t i=0;i<count;i++) {
        sum1 += (output[i] - src[i]) * (output[i] - src[i]);
    }
    for (size_t i=0;i<model.para.degree;i++) {
        sum2 += model.para.k[i] * model.para.k[i];
    }
    return sum1 / count + lambda* sum2;
}

double fn_loss_j_lasso(const linear_Nd_model model, const double lambda, const double *src, const double* output, const size_t count) {
    double sum1 = 0.0, sum2 = 0.0;
    for (size_t i=0;i<count;i++) {
        sum1 += (output[i] - src[i]) * (output[i] - src[i]);
    }
    for (size_t i=0;i<model.para.degree;i++) {
        sum2 += fabs(model.para.k[i]);
    }
    return (sum1 / count + lambda * sum2)/2;
}

double fn_loss_j_en(const linear_Nd_model model, const double lambda, const double alpha, const double *src, const double* output, const size_t count) {
    double sum1 = 0.0, sum2 = 0.0;
    for (size_t i=0;i<count;i++) {
        sum1 += (output[i] - src[i]) * (output[i] - src[i]);
    }
    for (size_t i=0;i<count;i++) {
        sum2 += alpha * fabs(model.para.k[i]) + (1-alpha) * model.para.k[i]*model.para.k[i] /2;
    }
    return sum1 / (count*2) + lambda * sum2;
}

void calc_Nd_linear_grad_loss_j_ridge(const linear_Nd_model* model, const size_t para_id, const vMatrix src, const vVecN expect, const double lambda, const double learn_rate, const size_t max_iter) {
    const size_t count = src.shape.lines;
    double grad_k_tmp[model->para.degree+1];
    for (size_t i=0;i<=model->para.degree;i++) { // init
        grad_k_tmp[i] = 0.0;
    }

    for (size_t iter=0;iter<max_iter;iter++) {
        for (size_t j=0;j<src.shape.lines;j++) {
            // double x = vMatrix_get(src, (Mposition) {j, 0});
            double pred = pred_nd_linear_arr(*model, vMatrix_getline_arr(src, j), model->para.degree);
            double err = expect.vector[j] - pred;

            grad_k_tmp[0] += -err;
            for (size_t i=1;i<=model->para.degree;i++) {
                double x = vMatrix_get(src, (Mposition) {j, i-1});

                grad_k_tmp[i] += -err * x;
            }

        }
        grad_k_tmp[0] /= count;
        model->para.k[0] -= learn_rate * grad_k_tmp[0];
        for (size_t i=1;i<=model->para.degree;i++) {
            grad_k_tmp[i] /= count;
            grad_k_tmp[i] += lambda * model->para.k[i];
            model->para.k[i] -= learn_rate * grad_k_tmp[i];
        }
    }
}

double pred_nd_unitary(const unitary_Nd_model model, const double x) {
    /*
    model.para = b0,b1,b2,b3,b4,b5,
    y = b0*x^0 +b1*x^1 + b2*x^2 + b3*x^3
    */
    double y = 0.0;
    for (size_t i=0;i<model.para.degree +1;i++) {
        y += model.para.k[i] * pow(x, i);
    }
    return y;
}


// return the number that's successfully processed
// process a batch of arr, result written in arr
size_t pred_nd_unitary_batch_arr_arr(const unitary_Nd_model model, const double* inputs, const size_t count, double* output) {
    size_t i=0;
    for (i=0;i<count;i++) {
        output[i] = pred_nd_unitary(model, inputs[i]);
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
    for (size_t i=0;i<model.para.degree;i++) {
        y += model.para.k[i+1] * inputs[i];
    }
    return y;
}

double pred_nd_linear_vecn(const linear_Nd_model model, const VecN inputs) {
    double y = model.para.k[0];
    if (inputs.dimension!=model.para.degree) {
        printf("Debug: (VecN)inputs.dimension (%zu) doesn't match model.para.degree(%zu\n", inputs.dimension, model.para.degree);
        return 0.0;
    }
    for (size_t i=0;i<model.para.degree;i++) {
        y += model.para.k[i+1] * inputs.vector[i];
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

double soft_threshhloding(const double zeta, const double gamma) {
    double tmp = fabs(zeta) - gamma;
    double max = tmp > 0 ? tmp : 0;
    return sign(zeta) * max;
}

// store the expected values in ds.target.y_reg (double[])
void lasso_corrod_drop_iter(linear_Nd_model* model, const Dataset ds,const double learn_rate, const double lambda) {
    const size_t n = ds.data.shape.lines;
    double r[n];
    for (size_t i=0;i<n;i++) {
        r[i] = ds.target.y_reg[i] - model->para.k[0];
    }

    for (size_t i=1;i<=model->para.degree;i++) {
        // each para of model

        double sumrx = 0.0;
        double sumxx = 0.0;
        for (size_t j=0;j<n;j++) {
            // each line of a row corresponding to the model.para.k[i]

            double xi = vMatrix_get(ds.data, (Mposition) {j, i-1});
            sumrx += r[j] * xi;
            sumxx += xi * xi;
        }
        double a_ols = sumrx / sumxx;
        double lambda1 = lambda * n / sumxx;
        double a_new = soft_threshhloding(a_ols, lambda1);
        model->para.k[i] = a_new;

        // update r
        for (size_t j=0;j<n;j++) {
            double xi = vMatrix_get(ds.data, (Mposition) {j, i-1});
            r[j] -= a_new * xi;
        }

    }
    model->para.k[0] = 0.0; // clean the bias as 0 before calc the new one
    double b_new = 0.0;
    for (size_t i=0;i<n;i++) {
        b_new += ds.target.y_reg[i] - pred_nd_linear_arr(*model, vMatrix_getline_arr(ds.data, i), model->para.degree);
    }
    b_new /= n;
    model->para.k[0] = b_new;
    
}

void elasticNet_corrod_drop_iter(linear_Nd_model* model, const Dataset ds, const double lambda, const double alpha) {
    const size_t n = ds.data.shape.lines;
    double r[n];
    for (size_t i=0;i<n;i++) {
        r[i] = ds.target.y_reg[i] - model->para.k[0];
    }

    for (size_t i=1;i<=model->para.degree;i++) {
        // each para of model


        double sumrx = 0.0;
        double sumxx = 0.0;
        for (size_t j=0;j<n;j++) {
            // each line of a row corresponding to the model.para.k[i]

            double xi = vMatrix_get(ds.data, (Mposition) {j, i-1});
            sumrx += r[j] * xi;
            sumxx += xi * xi;
        }

        double a_ols = sumrx / sumxx;
        double sumxx_ave = sumxx / n;
        double lambda1 = lambda * n / sumxx;
        double a_new = soft_threshhloding(a_ols, lambda * alpha / sumxx_ave) /
                                         (1 + lambda * (1 - alpha) / sumxx_ave);
        model->para.k[i] = a_new;

        // update r
        for (size_t j=0;j<n;j++) {
            double xi = vMatrix_get(ds.data, (Mposition) {j, i-1});
            r[j] -= a_new * xi;
        }
    }
    model->para.k[0] = 0.0; // clean the bias as 0 before calc the new one
    double b_new = 0.0;
    for (size_t i=0;i<n;i++) {
        b_new += ds.target.y_reg[i] - pred_nd_linear_arr(*model, vMatrix_getline_arr(ds.data, i), model->para.degree);
    }
    b_new /= n;
    model->para.k[0] = b_new;
    
}

void show_linear_Nd_model(const linear_Nd_model model) {
    printf("\n\tlinear %zuD model\n", model.para.degree);
    printf("y = ");
    for (size_t i=1;i<=model.para.degree;i++) {
        printf("%.6lf * x%zu + ", model.para.k[i], i); // a1*x1 + a2*x3
    }
    printf("%.6lf\n", model.para.k[0]);

}