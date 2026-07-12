#pragma once

#include "smath.h"

typedef struct {
    size_t dimension;
    double* corrod;
} PointNd;

typedef struct {
    size_t len;
    PointNd* points;
} LPointNd;

double euclidean_distanceVec2(Vec2 pa, Vec2 pb);
double manhattan_distanceVec2(Vec2 pa, Vec2 pb);
double chebyshev_distanceVec2(Vec2 pa, Vec2 pb);

double euclidean_distanceVecN(VecN veca, VecN vecb);
double manhattan_distanceVecN(VecN veca, VecN vecb);
double chebyshev_distanceVecN(VecN veca, VecN vecb);

double euclidean_distancePointNd(PointNd pa, PointNd pb);
double manhattan_distancePointNd(PointNd pa, PointNd pb);
double chebyshev_distancePointNd(PointNd pa, PointNd pb);

double Lp_distanceVecN_maths(VecN veca, VecN vecb, double p);

// this num is defined to decide wtheather it's going to calc chebyshev distance
#define CHEBYSHEV_BIG_P 1000000000
double Lp_distanceVecN(VecN veca, VecN vecb, double p);