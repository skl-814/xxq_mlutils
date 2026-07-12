#include "geometry.h"

// double max(double a, double b) {
//     return (a>b ? a: b);
// }
// double min(double a, double b) {
//     return (a<b ? a: b);
// }
double _max(double a, double b) {
    return (a>b ? a: b);
}
double _min(double a,double b) {
    return (a<b ? a: b);
}

double euclidean_distanceVec2(Vec2 pa, Vec2 pb) {
    double dx = pa.x - pb.x;
    double dy = pa.y - pb.y;

    return sqrt(dx*dx + dy*dy);
}

double euclidean_distanceVecN(VecN veca, VecN vecb) {
    long double sum = 0.0;

    // size_t len = 0.0;
    // if (veca.len != vecb.len) {
    //     len = maxlf(veca.len, vecb.len);
    // }
    size_t dimension = _max(veca.dimension, vecb.dimension);

    for (size_t i=0;i<dimension;i++) {
        sum += (veca.vector[i] - vecb.vector[i]) * (veca.vector[i] - vecb.vector[i]);
    }
    double d = sqrt(sum);
    return d;
}

double manhattan_distanceVec2(Vec2 pa, Vec2 pb) {
    double dx = pa.x - pb.x;
    double dy = pa.y - pb.y;

    return fabs(dx) + fabs(dy);
}

double manhattan_distanceVecN(VecN veca, VecN vecb) {
    double sum = 0.0;

    // size_t len = 0.0;
    // if (veca.len != vecb.len) {
    //     len = maxlf(veca.len, vecb.len);
    // }
    size_t dimension = _max(veca.dimension, vecb.dimension);

    for (size_t i=0;i<dimension;i++) {
        sum += fabs(veca.vector[i] - vecb.vector[i]);
    }
    return sum;
}

double chebyshev_distanceVec2(Vec2 pa, Vec2 pb) {
    double dx = pa.x - pb.x;
    double dy = pa.y - pb.y;

    return _max(fabs(dx), fabs(dy));
}

double chebyshev_distanceVecN(VecN veca, VecN vecb) {
    double d = 0.0;
    double deltan = 0.0;

    // size_t len = 0.0;
    // if (veca.len != vecb.len) {
    //     len = maxlf(veca.len, vecb.len);
    // }
    size_t dimension = _max(veca.dimension, vecb.dimension);

    for (size_t i=0;i<dimension;i++) {
        deltan = fabs(veca.vector[i] - vecb.vector[i]);
        if (deltan > d) {
            d = deltan;
        }
    }
    return d;
}

/* 
this function provides a maths right implement of Lp.
p=1, it's manhattan_distanceVecN()
p=2, it's euclidean_distanceVecN()
p->+infinity, it's chebyshev_distanceVecN()

for better performance,please consider Lp_distanceVecN() instead.
it mignt cannot process a enough big p
 */
double Lp_distanceVecN_maths(VecN veca, VecN vecb, double p) {
    double sum = 0.0;
    size_t dimension = _max(veca.dimension, vecb.dimension);

    for (size_t i=0;i<dimension;i++) {
        sum += pow( fabs(veca.vector[i] - vecb.vector[i]), p);
    }

    double d = pow(sum, 1/p);
    return d;
}

double Lp_distanceVecN(VecN veca, VecN vecb, double p) {
    double d = 0.0;

    if (p==1) {
        d = manhattan_distanceVecN(veca, vecb);

    } else if (p==2) {
        d = euclidean_distanceVecN(veca, vecb);

    } else if(p>CHEBYSHEV_BIG_P) {
        d = chebyshev_distanceVecN(veca, vecb);

    }

    return d;
}