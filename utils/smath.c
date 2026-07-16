#include <math.h>
#include <stdlib.h>

#include "smath.h"
// data struct helper functions

void model_linear2d_para_to_Vector2(const linear2d_para* para,Vec2* vec) {
    vec->x = para->k;
    vec->y = para->b;
}

// void Array2d_init(Array2d* vec,const Vector2 shape) {
//     size_t nx = (size_t)shape.x;
//     size_t ny = (size_t)shape.y;
//     vec->shape = shape;
//     vec->vector = malloc(nx * sizeof(Array));
//     if (vec->vector == NULL) {
//         return;
//     }
//     for (size_t i = 0; i < nx; i++) {
//         vec->vector[i].len = ny;
//         vec->vector[i].array = malloc(ny * sizeof(double));
//         if (vec->vector[i].array == NULL) {
//             for (size_t j = 0; j < i; j++) {
//                 free(vec->vector[j].array);
//             }
//             free(vec->vector);
//             vec->vector = NULL;
//             return;
//         }
//     }
// }

Array2d* Array2d_init(Array2d* vec,const Vec2 shape) {
    size_t x = (size_t)shape.x;
    size_t y = (size_t)shape.y;
    vec->shape = shape;
    vec->vector = (Array*)calloc(x,sizeof(Array));

    if (vec->vector==NULL) {
        return NULL;
    }
    for (size_t i=0;i<x;i++) {
        vec->vector[i].len = y;
        vec->vector[i].array = (double*)calloc(y, sizeof(double));
        if (vec->vector[i].array==NULL) {
            for (size_t j=0;j<i;j++) {
                free(vec->vector[j].array);
            }
            vec->vector = NULL;
            return NULL;
        }
    }
    return vec;
}

void Array2d_init_fill(Array2d vec, Vec2 shape, double fillwith) {}

// end of helper functions

// basic maths helper functions

unsigned long get_deciminal_length(long long num) {
    unsigned long len = 0;
    do {
        len++;
        num /= 10;
    } while(num>0);

    return len;
}

double get_max_Array(Array arr) {
    double max = DBL_MIN;
    for (size_t i=0;i<arr.len;i++) {
        if (arr.array[i] > max) {
            max = arr.array[i];
        }
    }
    return max;
}

double get_min_Array(Array arr) {
    double min = DBL_MAX;
    for (size_t i=0;i<arr.len;i++) {
        if (arr.array[i] < min) {
            min = arr.array[i];
        }
    }
    return min;
}

int _qsort_array_cmp(const void* a, const void* b) {
    // a>b -> 1
    // a<b -> -1
    // a==b -> 0
    double ba = *(double*)a;
    double bb = *(double*)b;
    return (ba>bb) - (ba<bb); //(a>b) || -(a<b); // || 0;
}

int _qsort_array_cmp_rev(const void* a, const void* b) {
    // a>b -> -1
    // a<b -> 1
    // a==b -> 0
    double ba = *(double*)a;
    double bb = *(double*)b;
    return (ba<bb) - (ba>bb); //-(a>b) || (a<b); // || 0;
}
void qsort_Array(Array arr, bool reverse) {//defaultly sort it as max,...,min
    if (reverse) {
        qsort(arr.array, arr.len, sizeof(double), _qsort_array_cmp_rev);
    } else {
        qsort(arr.array, arr.len, sizeof(double), _qsort_array_cmp);
    }
}

// end of basic maths helper function

// data structure I/O helper functions
#ifdef DATA_IO

int print_LVector2(LVector2* lVector2,int prec) {

    unsigned long index_maxlen = get_deciminal_length(lVector2->len);

    char fmtstr[32];
    sprintf(fmtstr,"%%%lu.d  %%%d.%dlf, %%%d.%dlf\n", index_maxlen, 12, prec, 12, prec);
    puts("\tLVector 2D");
    char titleline[32];
    sprintf(titleline, "%%%lus| %%12s| %%12s\n",index_maxlen);
    printf(titleline,"i","X","Y");
    for (size_t i=0;i<lVector2->len;i++) {
        printf(fmtstr, i, lVector2->vector[i].x, lVector2->vector[i].y);
    }
    return lVector2->len;
}

int print_LVector3(LVector3* lvec3,int prec) {

    unsigned long index_maxlen = get_deciminal_length(lvec3->len);

    char fmtstr[32];
    sprintf(fmtstr,"%%%lu.d  %%%d.%dlf, %%%d.%dlf, %%%d.%dlf\n", index_maxlen, 12, prec, 12, prec, 12, prec);
    puts("\tLVector 3D");
    char titleline[32];
    sprintf(titleline, "%%%lus| %%12s| %%12s| %%12s\n",index_maxlen);
    printf(titleline, "i", "X", "Y", "Z");
    for (size_t i=0;i<lvec3->len;i++) {
        printf(fmtstr, i, lvec3->vector[i].x, lvec3->vector[i].y, lvec3->vector[i].z);
    }
    return lvec3->len;
}

int save_vec_to_file(const void* lvec,FILE* file,const int dimension) {
    size_t i=0;
    if (dimension<=1) {
        printf("W:unsupport vector dimension!");
        i = -1;

    } else if(dimension==1) {
        Array* arrptr = (Array*)lvec;
        for (;i<arrptr->len;i++) {
            fprintf(file,"%lf,\n",arrptr->array[i]);
        }
    } else if (dimension==2) {
        LVector2* vecptr = (LVector2*)lvec;
        for (;i<vecptr->len;i++) {
            fprintf(file, "%lf,%lf\n",vecptr->vector[i].x,vecptr->vector[i].y);
        }

    } else if (dimension==3) {
        LVector3* vecptr = (LVector3*)lvec;
        for (;i<vecptr->len;i++) {
            fprintf(file, "%lf,%lf,%lf\n",vecptr->vector[i].x,vecptr->vector[i].y,vecptr->vector[i].z);
        }

    } else {
        printf("W:unsupport vector dimension!");
        i = -1;

    }
    
    return i;
}


#endif
// end of I/O helpere functions

// vector maths operation func

Vec2 Vec2_add(const Vec2 veca, const Vec2 vecb) {
    return (Vec2) {
        veca.x+vecb.x,
        veca.y+vecb.y
    };

}

double Vec2_dot(const Vec2 veca, const Vec2 vecb) {
    return veca.x*vecb.x + veca.y*vecb.y;
}

Vec3 Vec3_add(const Vec3 veca, const Vec3 vecb) {
    return (Vec3) {
        veca.x+vecb.x,
        veca.y+vecb.y,
        veca.z+vecb.z
    };

}

double Vec3_dot(const Vec3 veca, const Vec3 vecb) {
    return veca.x*vecb.x + veca.y*vecb.y +veca.z*vecb.z;
}

// end of vector maths operation func

// simple statistics functions

void getmaxmin_LVector2(LVector2 data, Vec2 *xr,Vec2 *yr) {
    xr->x = data.vector[0].x;
    xr->y = data.vector[0].x;
    yr->x = data.vector[0].y;
    yr->y = data.vector[0].y;

    for (size_t i=0;i<data.len;i++) {
        if (data.vector[i].x<xr->x) {
            xr->x = data.vector[i].x;
        }
        if (data.vector[i].x>xr->y) {
            xr->y = data.vector[i].x;
        }
        if (data.vector[i].y<yr->x) {
            yr->x = data.vector[i].y;
        }
        if (data.vector[i].y>yr->y) {
            yr->y = data.vector[i].y;
        }
    }
}



void get_data_1d_feature(const double* data,unsigned long len,data_1d_feature* df) {
    df->length = len;
    df->min = data[0];
    df->max = data[0];
    for (size_t i=0;i<len;i++) {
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

// error functions
// MSE
double fn_mse_vec(const LVector2 data) {
    double sum = 0.0;
    for (size_t i=0;i<data.len;i++) {
        sum += pow(data.vector[i].x-data.vector[i].y,2);
    }
    return sum / data.len;

}

double fn_mse_model_with_data(const linear_2d_model model,const LVector2 data) {
    double sum = 0.0;
    for (size_t i=0;i<data.len;i++) {
        sum += pow(data.vector[i].y-pred_2d_linear(model,data.vector[i].x),2);
    }
    return sum / data.len;
}

double fn_R_2_model_with_data(const linear_2d_model model,const LVector2 data) {

    double xsum=0.0,ysum=0.0,xysum=0.0,x2sum=0.0;
    double y2sum=0.0; // need for evaluation (R^2)
    double u1=0.0,u2=0.0,d=0.0;
    unsigned long n = data.len;

    double R_2 = 0.0;

    for (size_t i=0;i<data.len;i++) {
        xsum += data.vector[i].x;
        ysum += data.vector[i].y;
        xysum += data.vector[i].x * data.vector[i].y;
        x2sum += data.vector[i].x * data.vector[i].x;
        y2sum += data.vector[i].y * data.vector[i].y;
    }
    u1 = n * xysum - xsum * ysum;
    u2 = ysum * x2sum - xsum * xysum;
    d = n * x2sum - xsum * xsum;

    double Sxx = x2sum - xsum*xsum / n;
    double Syy = y2sum - ysum*ysum / n;
    double Sxy = xysum - xsum*ysum / n;

    if (fabs(Syy)<1e-12) {
        R_2 = 1.0;
    } else {
        R_2 = (Sxy*Sxy) / (Sxx*Syy);
    }
    return R_2;

}
// end of error functions


// for linar 2D model

double pred_2d_linear(const linear_2d_model model,double x) {
    double rt = model.para.k * x + model.para.b;
    return rt;
}

size_t pred_2d_linear_carr(const linear_2d_model model,const double xdata[],double ydata[],size_t len) {
    size_t i=0;
    for (;i<len;i++) {
        ydata[i] = pred_2d_linear(model, xdata[i]);
    }
    return i;
}

size_t pred_2d_linear_arr(const linear_2d_model model,const Array xdata,Array ydata) {
    size_t i=0;
    for (;i<ydata.len;i++) {
        ydata.array[i] = pred_2d_linear(model, xdata.array[i]);
    }
    return i;
}

size_t pred_2d_linear_vec(const linear_2d_model model,LVector2 vecl){
    size_t i=0;
    for (;i<vecl.len;i++) {
        vecl.vector[i].y = pred_2d_linear(model,vecl.vector[i].x);
    }
    return i;
}

void calc_2d_linear_least_squares(linear_2d_model* model,const LVector2 data,const bool need_evaluate) {
    double xsum=0.0,ysum=0.0,xysum=0.0,x2sum=0.0;
    double y2sum=0.0; // need for evaluation (R^2)
    double u1=0.0,u2=0.0,d=0.0;
    unsigned long n = data.len;

    for (size_t i=0;i<data.len;i++) {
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
        model->para.k = 0;
        model->para.b = ysum / n;
    } else {
        model->para.k = u1 / d;
        model->para.b = u2 / d;
    }
    // finish here if don't need evaluation for model

    if (need_evaluate) {

        // LVector2 e_data;
        // e_data.len = data.len;
        // e_data.vector = (Vector2*)calloc(sizeof(Vector2),e_data.len);

        // calculate for mse
        model->evaluation.mse = fn_mse_model_with_data(*model, data);
        // for (size_t i=0;i<data.len;i++) {
        //     // e_data.vector[i].y = pred_2d_linear(model, e_data.vector[i].x)
            
        // }

        // calculate for R^2
        double Sxx = x2sum - xsum*xsum / n;
        double Syy = y2sum - ysum*ysum / n;
        double Sxy = xysum - xsum*ysum / n;

        if (fabs(Syy)<1e-12) {
            model->evaluation.R_2 = 1.0;
        } else {
            model->evaluation.R_2 = (Sxy*Sxy) / (Sxx*Syy);
        }
        
        // calculate for RMSE
        // double sse = y2sum - xysum*xysum / x2sum;
        // model->evaluation.RMSE = sqrt(sse/n);
        model->evaluation.RMSE = sqrt(model->evaluation.mse);

    }
}

void calc_2d_linear_grad_drop_iter(linear_2d_model *model, const LVector2 data, const double learn_rate) {
    
    double dk=0.0, db=0.0;
    double predvalue = 0.0, err = 0.0;
    for (size_t i=0;i<data.len;i++) {
        err = pred_2d_linear(*model, data.vector[i].x) - data.vector[i].y;
        dk += err * data.vector[i].x;
        db += err;
    }
    // update model.para

    model->para.k -= learn_rate * dk;
    model->para.b -= learn_rate * db;
    
}


void evaluate_linear_2d_model(const linear_2d_model model,LVector2 data,model_evaluation* evaluation) {

    // calculate for mse
    evaluation->mse = fn_mse_model_with_data(model, data);

    double xsum=0.0,ysum=0.0,xysum=0.0,x2sum=0.0;
    double y2sum=0.0; // need for evaluation (R^2)
    double u1=0.0,u2=0.0,d=0.0;
    unsigned long n = data.len;

    for (size_t i=0;i<data.len;i++) {
        xsum += data.vector[i].x;
        ysum += data.vector[i].y;
        xysum += data.vector[i].x * data.vector[i].y;
        x2sum += data.vector[i].x * data.vector[i].x;
        y2sum += data.vector[i].y * data.vector[i].y;
    }
    u1 = n * xysum - xsum * ysum;
    u2 = ysum * x2sum - xsum * xysum;
    d = n * x2sum - xsum * xsum;



    // calculate for R^2
    double Sxx = x2sum - xsum*xsum / n;
    double Syy = y2sum - ysum*ysum / n;
    double Sxy = xysum - xsum*ysum / n;

    if (fabs(Syy)<1e-12) {
        evaluation->R_2 = 1.0;
    } else {
        evaluation->R_2 = (Sxy*Sxy) / (Sxx*Syy);
    }

    // calculate for RMSE
    // double sse = y2sum - xysum*xysum / x2sum;
    // evaluation->RMSE = sqrt(sse/n);
    evaluation->RMSE = sqrt(model.evaluation.mse);
}

void show_linear_2d_model_info(const linear_2d_model model) {

    // basic (the model itself)
    printf("\t\t2D linear model\n");
    printf("\ty = %.6lf *x + %.6lf\n",model.para.k, model.para.b);
    // evaluation info
    printf("model evaluation:\n\tmse = %lf\n\tR_2 = %lf\n\tRMSE = %lf\n",model.evaluation.mse,model.evaluation.R_2,model.evaluation.RMSE);

}

// end for linar 2D model

// statistics 

// return the sum of double[]
double sum_carr(const double* arr, const size_t len) {
    double s = 0.0;
    for (size_t i=0;i<len;i++) {
        s += arr[i];
    }
    return s;
}

// return the average of double[]
double average_carr(const double* arr, const size_t len) {
    double s = 0.0;
    for (size_t i=0;i<len;i++) {
        s += arr[i];
    }
    return s / len;
}

// return the variance of double[]
double variance_carr(const double* arr, const size_t len) {
    double ave = average_carr(arr, len);
    double s = 0.0;
    for (size_t i=0;i<len;i++) {
        s += (arr[i]-ave) * (arr[i]-ave);
    }
    return s / len;
}

// another variance_carr() func,but need average of double[] arr to be given.
// this is for performance only
double _variance_carr(const double *arr, const size_t len, const double ave) {
    double s = 0.0;
    for (size_t i=0;i<len;i++) {
        s += (arr[i]-ave) * (arr[i]-ave);
    }
    return s / len;
}

// return the standard deviation of double[]
double std_deviation_carr(const double* arr, const size_t len) {
    return sqrt(variance_carr(arr, len));
}