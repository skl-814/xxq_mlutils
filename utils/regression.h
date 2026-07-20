#pragma once

#include "smath.h"
#include "matrix.h"
#include "dataset.h"


typedef struct {
    double* k;
    size_t degree;
} unitary_model_para_Pn;

typedef struct {
    unitary_model_para_Pn para;
    model_evaluation evaluation;
} unitary_Nd_model;




typedef struct {
    double* k;
    size_t degree;
} linear_model_para_Pn;

typedef struct {
    linear_model_para_Pn para;
    model_evaluation evaluation;
} linear_Nd_model;

int sign(const double x);

// loss func for data

double fn_loss_j_VecN(const VecN src, const VecN preds);
double fn_loss_j_carr(const double* exp, const double* preds, const size_t count);

double fn_loss_j_ridge_with_linear_Nd_model(const linear_Nd_model model, const vMatrix src, const vVecN expect, const double lambda);
// for Nd linear model

void calc_Nd_linear_grad_loss_j_ridge(const linear_Nd_model* model, const size_t para_id, const vMatrix src, const vVecN expect, const double lambda, const double learn_rate, const size_t max_iter);

double fn_loss_j_ridge(const linear_Nd_model model, const double lambda, const double *src, const double* output, const size_t count);
double fn_loss_j_lasso(const linear_Nd_model model, const double lambda, const double *src, const double* output, const size_t count);

// pred
double pred_nd_linear_vecn(const linear_Nd_model model, const VecN inputs);
double pred_nd_linear_arr(const linear_Nd_model model, const double* inputs, const size_t count);
size_t pred_nd_linear_batch_arr_arr(const linear_Nd_model model, const double** inputs, const size_t count, double* output);
size_t pred_nd_linear_batch_vMatrix_arr(const linear_Nd_model model, const vMatrix matrix, double* output);

// for non linear unitiary model
// pred
double pred_nd_unitary(const unitary_Nd_model model, const double x);
size_t pred_nd_unitary_batch_arr_arr(const unitary_Nd_model model, const double* inputs, const size_t count, double* output);

// for lasso reg,elatic net reg

double soft_threshhloding(const double zeta, const double gamma);

void lasso_corrod_drop_iter(linear_Nd_model* model, const Dataset ds,const double learn_rate, const double lambda);
void elasticNet_corrod_drop_iter(linear_Nd_model* model, const Dataset ds, const double lambda, const double alpha);

void show_linear_Nd_model(const linear_Nd_model model);