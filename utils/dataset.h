#pragma once

#include "smath.h"
#include "matrix.h"

typedef struct {
    char *string;
    size_t len;
} str;

typedef struct {
    str name;
    int index;

} Label;

typedef struct {
    size_t types;
    Label* label;
} Labels;

typedef struct {
    MatrixNN* data;
    data_1d_feature **datafeature;
    Array dimensions;
} dataset;

typedef Vec2 Point2d;

typedef struct {
    size_t dimension;
    double* corrod;
} PointNd;

typedef struct {
    PointNd point;
    int ilabel;
} PointNd_ilabeled;

typedef struct {
    size_t len;
    int* ilabels;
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

// helper funcs

double maxlf(double a,double b);
double minlf(double a,double b);