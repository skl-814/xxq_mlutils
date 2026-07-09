#include <math.h>
#include <stdlib.h>

typedef int bool;

typedef struct {
    double x,y;

} Vec2;

typedef struct {
    double x,y,z;

} Vec3;

typedef struct {
    Vec2* vector;
    unsigned long len;

} LVector2;

typedef struct {
    Vec3* vector;
    unsigned long len;

} LVector3;

typedef struct {
    double mse;
    double r_2;

} model_evaluation;

typedef struct {
    double k,b; // as same as Vec2
} liner2d_para;

typedef struct {
    liner2d_para para; // similar to Vec2
    model_evaluation evaluation;

} liner_2d_model;

typedef struct {
    double average;
    double min;
    double max;
    double sum;
    unsigned long length;

} data_1d_feature;


// function declares
void model_liner2d_para_to_vec2(const liner2d_para* para,Vec2* vec);
void get_data_1d_feature(const double* data,unsigned long len,data_1d_feature* df);
double fn_mse_vec(const LVector2 data);
double fn_mse_model_with_data(const liner_2d_model model,const LVector2 data);
double pred_2d_liner(const liner_2d_model model,double x);
void pred_2d_liner_arr(const liner_2d_model model,const double xdata[],double ydata[],size_t len);
void pred_2d_liner_vec(const liner_2d_model model,LVector2 vecl);
void calc_2d_liner_least_squares(liner_2d_model model,const LVector2 data,const bool need_evaluate);


// data struct helper functions

void model_liner2d_para_to_vec2(const liner2d_para* para,Vec2* vec) {
    vec->x = para->k;
    vec->y = para->b;
}

// end of helper functions

// simple statistics functions

void get_data_1d_feature(const double* data,unsigned long len,data_1d_feature* df) {
    df->length = len;
    df->min = data[0];
    df->max = data[0];
    for (int i=0;i<len;i++) {
        df->sum += data[i];
        if (data[i]>df->max) {
            df->max = data[i];
        }
        if (data[i]<df->min) {
            df->min = data[i];
        }
    }
    df->average = df->sum / df->length;
}

// end

double fn_mse_vec(const LVector2 data) {
    double sum = 0.0;
    for (int i=0;i<data.len;i++) {
        sum += pow(data.vector[i].x-data.vector[i].y,2);
    }
    return sum / data.len;

}

double fn_mse_model_with_data(const liner_2d_model model,const LVector2 data) {
    double sum = 0.0;
    for (int i=0;i<data.len;i++) {
        sum += pow(data.vector[i].y-pred_2d_liner(model,data.vector[i].x),2);
    }
    return sum / data.len;
}

double pred_2d_liner(const liner_2d_model model,double x) {
    double rt = model.para.k *x + model.para.b;
}

void pred_2d_liner_arr(const liner_2d_model model,const double xdata[],double ydata[],size_t len) {
    for (int i=0;i<len;i++) {
        ydata[i] = pred_2d_liner(model, xdata[i]);
    }
}

void pred_2d_liner_vec(const liner_2d_model model,LVector2 vecl){
    for (int i=0;i<vecl.len;i++) {
        vecl.vector[i].y = pred_2d_liner(model,vecl.vector[i].x);
    }
}

void calc_2d_liner_least_squares(liner_2d_model model,const LVector2 data,const bool need_evaluate) {
    double xsum=0.0,ysum=0.0,xysum=0.0,x2sum=0.0;
    double y2sum=0.0; // need for evaluation (R^2)
    double u1=0.0,u2=0.0,d=0.0;
    unsigned long n = data.len;

    for (int i=0;i<data.len;i++) {
        xsum += data.vector[i].x;
        ysum += data.vector[i].y;
        xysum += data.vector[i].x * data.vector[i].y;
        x2sum += data.vector[i].x * data.vector[i].x;

        y2sum += data.vector[i].y * data.vector[i].y;
    }
    u1 = n * xysum - xsum * ysum;
    u2 = ysum * x2sum - xsum * xysum;
    d = n * x2sum - xsum * xsum;

    if (fabs(d)<1e-12) {
        model.para.k = 0;
        model.para.b = ysum / n;
    } else {
        model.para.k = u1 / d;
        model.para.b = u2 / d;
    }
    // finish here if don't need evaluation for model

    if (need_evaluate) {

        // LVector2 e_data;
        // e_data.len = data.len;
        // e_data.vector = (Vec2*)calloc(sizeof(Vec2),e_data.len);

        // calculate for mse
        model.evaluation.mse = fn_mse_model_with_data(model, data);
        // for (int i=0;i<data.len;i++) {
        //     // e_data.vector[i].y = pred_2d_liner(model, e_data.vector[i].x)
            
        // }

        // calculate for R^2
        double Sxx = x2sum - xsum*xsum / n;
        double Syy = y2sum - ysum*ysum / n;
        double Sxy = xysum - xsum*ysum / n;

        model.evaluation.r_2 = Sxy*Sxy / Sxx*Syy;

    }
}