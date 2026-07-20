#pragma once

#include "smath.h"
#include "matrix.h"
#include "geometry.h"

typedef struct {
    char *string;
    size_t len;
} str;

// typedef struct {
//     str name;
//     int index;

// } Label;

typedef str Label;

typedef struct {
    size_t types;
    Label* label;
} Labels;

typedef Vec2 Point2d;



// knn data struct
typedef struct {
    PointNd point;
    int ilabel;
} PointNd_ilabeled;

typedef int iLabel;

typedef struct {
    size_t len;
    iLabel* ilabels;
} iLabels;

typedef struct {
    int min;
    int max;
    int ilabel_counter;
    iLabels ilabels;
} ilabel_info;

typedef struct {
    Point2d point;
    int ilabeltype;

} Point2d_ilabeled;

typedef struct {
    size_t len;
    ilabel_info label_info;
    Point2d_ilabeled points[];

} LPoint2d_ilabeled;
// knn data struct end

typedef struct {
    size_t len;
    int* indexs;
    str* Labels;

} LabelTable;

typedef enum { TASK_REGRESSION, TASK_CLASSIFICATION, TASK_UNLABELED } TaskType;

typedef struct {
    vMatrix data;
    TaskType task;
    union {
        double* y_reg;
        int* y_class;
    } target;
    LabelTable labtable;
    bool normized;

} Dataset;


// helper funcs

double maxlf(double a,double b);
double minlf(double a,double b);

LabelTable* LabelTable_init(LabelTable* labtable, const int* indexs, const str* label_names, const size_t count);
void LabelTable_free(LabelTable* labtable);
void LabelTable_free2(LabelTable* labtable);

str Label_decode(const int ilab, const LabelTable labtable);
int Label_encode(str label, const LabelTable labtable);
int Label_encode_str(const char* label, const LabelTable labtable);

Dataset* Dataset_init(Dataset* ds, const Mshape shape, const TaskType task, const LabelTable labtable);
void Dataset_free(Dataset* ds);

void Dataset_copy(const Dataset src, Dataset* dst);
void Dataset_copy2(const Dataset src, Dataset* dst);

size_t Dataset_to_vLVector2(const Dataset ds, LVector2 lvec);


// normalization for dataset

// Z-score 

typedef struct {
    double ave; // average
    double var; // variance
    double stdvar; // standard deviation
} row_statistics_info;

typedef struct {
    str norm_type;
    int norm_type_id;
    row_statistics_info *_info;
    size_t _info_count;

} norm_info;

int Dataset_norm_Zscore(Dataset* ds, norm_info nconf);
int Dataset_denorm_Zscore(Dataset* ds, norm_info nconf);
double denorm_prediction_Zscore(double normed_val, norm_info nconf, const size_t row);

int predDataset_norm_Zscore(Dataset* ds, const norm_info nconf);
int Dataset_target_norm_Zscore(Dataset* ds, norm_info nconf);

// datset split for train and test

bool Dataset_is_metadata_eq(const Dataset dsa, const Dataset dsb);
int Dataset_split(const Dataset ds, Dataset* ds_train, Dataset* ds_test, const double test_size, const int rseed);
int Dataset_merge(Dataset* ads, Dataset* bds ,Dataset* rt);