#include "smath.h"

double euclidean_distanceVec2(Vec2 pa, Vec2 pb);
double manhattan_distanceVec2(Vec2 pa, Vec2 pb);
double chebyshev_distanceVec2(Vec2 pa, Vec2 pb);

double euclidean_distanceVecN(VecN veca, VecN vecb);
double manhattan_distanceVecN(VecN veca, VecN vecb);
double chebyshev_distanceVecN(VecN veca, VecN vecb);

double Lp_distanceVecN_maths(VecN veca, VecN vecb, double p);

// this num is defined to decide wtheather it's going to calc chebyshev distance
#define CHEBYSHEV_BIG_P 1000000000
double Lp_distanceVecN(VecN veca, VecN vecb, double p);