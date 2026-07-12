#pragma once

#include "smath.h"
#include "matrix.h"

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

typedef struct {
    size_t dimension;
    double* corrod;
} PointNd;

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
size_t Dataset_to_vLVector2(const Dataset ds, LVector2 lvec);