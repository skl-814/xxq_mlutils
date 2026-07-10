#pragma once

#include "dataset.h"
#include "geometry.h"


#define KNN_H


typedef struct {
    Point2d_ilabeled point;
    double rdistance;

} Rpoint2d;

typedef struct {
    Rpoint2d* rpl;
    size_t len;

}  LRpoint2d;

typedef struct {
    size_t len;
    iLabels labels;
} species;

typedef struct {
    size_t len;
    Labels labels;
    PointNd_ilabeled *data;

} knndataset;

// double euclidean_distanceVec2(Vec2 pa, Vec2 pb);
// double manhattan_distanceVec2(Vec2 pa, Vec2 pb);
// double chebyshev_distanceVec2(Vec2 pa, Vec2 pb);

// double euclidean_distanceVecN(VecN veca, VecN vecb);
// double manhattan_distanceVecN(VecN veca, VecN vecb);
// double chebyshev_distanceVecN(VecN veca, VecN vecb);

// double Lp_distanceVecN_maths(VecN veca, VecN vecb, double p);

// // this num is defined to decide wtheather it's going to calc chebyshev distance
// #define CHEBYSHEV_BIG_P 1000000000
// double Lp_distanceVecN(VecN veca, VecN vecb, double p);

int compare_distance(double d1, double d2);

LRpoint2d _knn_classify(LPoint2d_ilabeled data, int k, Point2d query);
int knn_classify_ilabel(LRpoint2d rt, ilabel_info ilab_info);