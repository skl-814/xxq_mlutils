#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#include "matrix.h"
// #include "raylib.h"
// #include "smath.h"
#include "dataset.h"
#include "regression.h"
#include "smath.h"

const int maxcount = 10000;

const int mineral_dim = 12+1;
const int artificial_dim = 14;

// note: need provide a inited dataset with labelTable given
size_t readcsv_mineraldataset(const char* filename, Dataset* dataset) {
    // config
    const int dim = mineral_dim; 
    // end config

    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        perror("fopen");
        exit(-1);
    }

    char linebuf[256];
    fgets(linebuf, sizeof(linebuf), file); // emit the first line
    double id,Hardness,allelectrons_Total,density_Total,allelectrons_Average,val_e_Average,atomicweight_Average,ionenergy_Average,el_neg_chi_Average,R_vdw_element_Average,R_cov_element_Average,zaratio_Average,density_Average;
    char label_buf[32];

    size_t i = 0;
    double data_arr[dim];
    while(!feof(file) && i < maxcount) {
        if (fgets(linebuf, sizeof(linebuf), file) == NULL) {
            break;
        }

        int st = sscanf(linebuf, "%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf",
                        &id,
                        &Hardness,
                        &allelectrons_Total,
                        &density_Total,
                        &allelectrons_Average,
                        &val_e_Average,
                        &atomicweight_Average,
                        &ionenergy_Average,
                        &el_neg_chi_Average,
                        &R_vdw_element_Average,
                        &R_cov_element_Average,
                        &zaratio_Average,
                        &density_Average
        );
        
        if (st != dim) {
            printf("Debug: error parse csv file: expect read %d rows but get %d rows\n", dim+1, st);
            continue;
        }
        data_arr[0] = id;
        data_arr[1] = Hardness;
        data_arr[2] = allelectrons_Total;
        data_arr[3] = density_Total;
        data_arr[4] = allelectrons_Average;
        data_arr[5] = val_e_Average;
        data_arr[6] = atomicweight_Average;
        data_arr[7] = ionenergy_Average;
        data_arr[8] = el_neg_chi_Average;
        data_arr[9] = R_vdw_element_Average;
        data_arr[10] = R_cov_element_Average;
        data_arr[11] = zaratio_Average;
        data_arr[12] = density_Average;

        // Label_encode_str(label_buf, dataset->labtable);
        // if (fabs(-1 - data_arr[4])<1e-6) {
        //     printf("Debug: failed to encode label: |%s| to int\n", label_buf);
        // }

        // set to dataset.data (vMatrix)
        st = vMatrix_line_from_arr(dataset->data, data_arr+2, i); // note: use data_arr+1 to skip the row 'id','hardness' to be add to ds.data
        if (st!= dim-2){
            printf("Debug: error set line of dataset.data (vMatrix_line_from_arr() failed)\n");
            continue;
        }

        dataset->target.y_reg[i] = data_arr[1];
        i++;
    }

    // databuf->len = i;
    printf("Info: read %zu lines\n\tsuccessfully loaded the data\n\n", i);
    fclose(file);
    return i;
}

// char* strtoken(char* str) {
//     while (*str!=',' && *str!=0) {
//         ;
//     }
//     return str;
// }

// // this try to detect the line of the csv
// // return lines,write back rows,if has title line
// size_t csv_detector(const char* filename, size_t* rows, bool* hastitle) {
//     char buf[64];
//     int count = 0;

//     char linebuf[512];
//     FILE* file = fopen(filename, "r");

//     if (file==NULL) {
//         perror("fopen");
//         return 0;
//     }
//     // detect the first line
//     if (!feof(file) && fgets(linebuf, 511, file)) {
//         //
//     }

// }

size_t getfilelines(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (file==NULL) {
        perror("fopen");
        return 0;
    }
    size_t i=0;
    char buf[4096];
    while (!feof(file) && fgets(buf, 4095, file)) {
        i++;
    }
    return i;
}

double calc_mse_carr(const double* a, const double* b, const size_t count) {
    double s = 0.0;
    for (size_t i=0;i<count;i++) {
        s += (a[i]-b[i]) * (a[i]-b[i]);
    }
    return s / count;
}

int main() {
    const char data1_filename[] = "ourproj/data/Mineral_Dataset_Supplementary_Info.csv";

    size_t lines = getfilelines(data1_filename);

    LabelTable labtable;
    LabelTable_init(&labtable, NULL, NULL, 0);

    Dataset mds;
    Dataset_init(&mds, (Mshape) {lines-1, mineral_dim-2}, TASK_REGRESSION, labtable);

    readcsv_mineraldataset(data1_filename, &mds);
    // printf("before print matrix\n");
    // print_vMatrix(mds.data, 4);
    // printf("end\n");

    linear_Nd_model model = {
        (linear_model_para_Pn) {
            calloc(mineral_dim - 1, sizeof(double)),
            mineral_dim - 2
        },
        0
    };

    // normalize the raw data
    row_statistics_info* rownorminfos = (row_statistics_info*) calloc(mineral_dim-2+1, sizeof(row_statistics_info));
    norm_info nconf = {
        (str) {"zscore",strlen("zscore")},
        1,
        rownorminfos,
        mineral_dim-2 // +1 for store the norm info for target.y_reg
    };

    Dataset_norm_Zscore(&mds, nconf);

    Dataset_target_norm_Zscore(&mds, nconf);

    // print_vMatrix(mds.data, 6);
    // for (size_t i=0;i<mds.data.shape.lines;i++) {
    //     printf("%.4lf\n", mds.target.y_reg[i]);
    // }


    // training 
    int rseed = time(NULL);

    int max_iter = 200;

    double lambda = 0.0;
    double alpha = 0.0;
    size_t N_repeat = 20;

    

    double possible_alpha[15] = {0.010, 0.020, 0.025, 0.030, 0.040, 0.05, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 1.0};
    double possible_lambda[8] = {0.00001, 0.0001, 0.001, 0.01, 0.1, 1.0 ,10.0, 100.0};
    const int num_of_possible_alpha = 15;
    const int num_of_possible_lambda = 8;

    // show train info
    puts("=============================train info==========================");
    printf("max_iter= %d\n", max_iter);
    printf("N_repeat= %zu\n", N_repeat);
    printf("possible alpha: ");
    for (int i=0;i<num_of_possible_alpha;i++) {
        printf("%.6lf, ", possible_alpha[i]);
    }
    printf("\npossible lambda: ");
    for (size_t i=0;i<num_of_possible_lambda;i++) {
        printf("%.6lf, ", possible_lambda[i]);
    }
    puts("\n===============================================================");

    Dataset ds_train={0}, ds_test={0};

    // statistics for test the best lambda,alpha
    double min_mse = DBL_MAX;
    double best_alpha = 0.0;
    double best_lambda = 0.0;

    for (size_t i_alpha=0;i_alpha<num_of_possible_alpha;i_alpha++) {
        printf("\nalpha α =%.8lf\n", alpha);

    for (size_t i_lambda=0;i_lambda<num_of_possible_lambda;i_lambda++) {   
        alpha = possible_alpha[i_alpha];
        lambda = possible_lambda[i_lambda];
        printf("lambda λ =%.8lf\t", lambda);

        double mse_sum = 0.0;

        for (size_t rp_i=0;rp_i<N_repeat;rp_i++) {
        // clean model.para.k
            for (size_t i=0;i<model.para.degree;i++) {
                model.para.k[i] = 0.0;
            }

            Dataset_split(mds, &ds_train, &ds_test, 0.2, rseed);
            // printf("training\n");
            for (size_t iter=0;iter<max_iter;iter++) {
                // printf(" ...iter %zu",iter+1);
                elasticNet_corrod_drop_iter(&model, ds_train, lambda, alpha);
            }
            // show_linear_Nd_model(model);



            double bias_sum = 0.0;
            double output[ds_test.data.shape.lines];
            pred_nd_linear_batch_vMatrix_arr(model, ds_test.data, output);
            char buf[8];
            for (size_t i=0;i<ds_test.data.shape.lines;i++) {
                double t = ds_test.target.y_reg[i];
                double p = output[i];
                // sprintf(buf, "#%zu", i);
                // printf("test dataset %4s: exp: %.6lf, pred: %.6lf, r: %.6lf\n", buf, t, p, p-t);
                bias_sum += p-t;
            }
            // printf("average bias: %.6lf\t", bias_sum/ds_test.data.shape.lines);
            // calc mse
            double mse = calc_mse_carr(ds_test.target.y_reg, output, ds_test.data.shape.lines);
            mse_sum += mse;
            // printf("(%zu)mse = %.6lf\n", rp_i, mse);
    
        }
        double ave_mse = mse_sum/N_repeat;
        printf("average MSE (alpha=%.8lf, lambda=%.8lf): %.6lf\n", alpha, lambda, ave_mse);
        if (ave_mse < min_mse) { // updata mse,alpha,lambda
            min_mse = ave_mse;
            best_alpha = alpha;
            best_lambda = lambda;
        }
    }

    }
    
    printf("\nbest alpha α =%.8lf, lambda λ =%.8lf\n", best_alpha, best_lambda);

    // free the memory of ds_train, ds_test
    Dataset_free(&ds_train);
    Dataset_free(&ds_test);  

    // have got best hyper-para
    for (size_t iter=0;iter<max_iter;iter++) {
        elasticNet_corrod_drop_iter(&model, mds, best_lambda, best_alpha);
    }
    
    printf("\n\n the trained model:\n");
    show_linear_Nd_model(model);

    double output[mds.data.shape.lines];
    pred_nd_linear_batch_vMatrix_arr(model, mds.data, output);
    double mse = calc_mse_carr(mds.target.y_reg, output, mds.data.shape.lines);
    model.evaluation.mse = mse;
    double rmse = sqrt(mse);
    model.evaluation.RMSE = rmse;
    printf("MSE = %.8lf\n", mse);
    printf("RMSE = %.6lf\n",rmse);

    double j_ridge = fn_loss_j_ridge(model, best_lambda, mds.target.y_reg, output, mds.data.shape.lines);
    double j_lasso = fn_loss_j_lasso(model, best_lambda, mds.target.y_reg, output, mds.data.shape.lines);
    printf("J_ridge = %.6lf\n", j_ridge);
    printf("J_Lasso = %.6lf\n", j_lasso);
    double elastic_loss = 

    printf("\nfree memory\n");
    
    Dataset_free(&mds);

    free(model.para.k);
    model.para.degree = 0;
}