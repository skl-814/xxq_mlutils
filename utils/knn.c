
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "smath.h"

#include "knn.h"

// double euclidean_distanceVec2(Vec2 pa, Vec2 pb) {
//     double dx = pa.x - pb.x;
//     double dy = pa.y - pb.y;

//     return sqrt(dx*dx + dy*dy);
// }

// double euclidean_distanceVecN(VecN veca, VecN vecb) {
//     long double sum = 0.0;

//     // size_t len = 0.0;
//     // if (veca.len != vecb.len) {
//     //     len = maxlf(veca.len, vecb.len);
//     // }
//     size_t dimension = maxlf(veca.dimension, vecb.dimension);

//     for (size_t i=0;i<dimension;i++) {
//         sum += (veca.vector[i] - vecb.vector[i]) * (veca.vector[i] - vecb.vector[i]);
//     }
//     double d = sqrt(sum);
//     return d;
// }

// double manhattan_distanceVec2(Vec2 pa, Vec2 pb) {
//     double dx = pa.x - pb.x;
//     double dy = pa.y - pb.y;

//     return fabs(dx) + fabs(dy);
// }

// double manhattan_distanceVecN(VecN veca, VecN vecb) {
//     double sum = 0.0;

//     // size_t len = 0.0;
//     // if (veca.len != vecb.len) {
//     //     len = maxlf(veca.len, vecb.len);
//     // }
//     size_t dimension = maxlf(veca.dimension, vecb.dimension);

//     for (size_t i=0;i<dimension;i++) {
//         sum += fabs(veca.vector[i] - vecb.vector[i]);
//     }
//     return sum;
// }

// double chebyshev_distanceVec2(Vec2 pa, Vec2 pb) {
//     double dx = pa.x - pb.x;
//     double dy = pa.y - pb.y;

//     return maxlf(fabs(dx), fabs(dy));
// }

// double chebyshev_distanceVecN(VecN veca, VecN vecb) {
//     double d = 0.0;
//     double deltan = 0.0;

//     // size_t len = 0.0;
//     // if (veca.len != vecb.len) {
//     //     len = maxlf(veca.len, vecb.len);
//     // }
//     size_t dimension = maxlf(veca.dimension, vecb.dimension);

//     for (size_t i=0;i<dimension;i++) {
//         deltan = fabs(veca.vector[i] - vecb.vector[i]);
//         if (deltan > d) {
//             d = deltan;
//         }
//     }
//     return d;
// }

// /* 
// this function provides a maths right implement of Lp.
// p=1, it's manhattan_distanceVecN()
// p=2, it's euclidean_distanceVecN()
// p->+infinity, it's chebyshev_distanceVecN()

// for better performance,please consider Lp_distanceVecN() instead.
// it mignt cannot process a enough big p
//  */
// double Lp_distanceVecN_maths(VecN veca, VecN vecb, double p) {
//     double sum = 0.0;
//     size_t dimension = maxlf(veca.dimension, vecb.dimension);

//     for (size_t i=0;i<dimension;i++) {
//         sum += pow( fabs(veca.vector[i] - vecb.vector[i]), p);
//     }

//     double d = pow(sum, 1/p);
//     return d;
// }

// double Lp_distanceVecN(VecN veca, VecN vecb, double p) {
//     double d = 0.0;

//     if (p==1) {
//         d = manhattan_distanceVecN(veca, vecb);

//     } else if (p==2) {
//         d = euclidean_distanceVecN(veca, vecb);

//     } else if(p>CHEBYSHEV_BIG_P) {
//         d = chebyshev_distanceVecN(veca, vecb);

//     }

//     return d;
// }

int compare_distance(double d1, double d2) {
    // d1>d2 -> 1
    // d1<d2 -> -1
    // d1==d2 -> 0

    return (d1>d2) - (d1<d2); //(d1>d2) || -(d1<d2); // || 0;
}

int compare_distance_Rpoint2d_void(const void* rpa, const void* rpb) {
    double d1 = ((Rpoint2d*)rpa)->rdistance;
    double d2 = ((Rpoint2d*)rpb)->rdistance;

    // same as compare_distance()
    return (d1>d2)-(d1<d2); //(d1>d2) || -(d1<d2); // || 0; 
}


LRpoint2d _knn_classify(LPoint2d_ilabeled data, int k, Point2d query) {
    // sort the points of data

    //
    LRpoint2d rdistances = {
        (Rpoint2d*) calloc(data.len, sizeof(Rpoint2d)),
        data.len,
        
    };
    if (rdistances.rpl==NULL) {
        printf("Debug: cannot calloc the mem to store the relative distances\n");
        LRpoint2d rt = {NULL, 0};
        return rt;
    }

    // calc relative distances for all points in data

    for (size_t i=0;i<data.len;i++) {
        rdistances.rpl[i].point = data.points[i];
        rdistances.rpl[i].rdistance = euclidean_distanceVec2(query, data.points[i].point);
    }
    // sort the data
    qsort(rdistances.rpl, data.len, sizeof(Rpoint2d), compare_distance_Rpoint2d_void);

    // int ilabel_min = data.label_info.min;
    // int ilabel_max = data.label_info.max;
    // Array class_count = {
    //     (double*)calloc(ilabel_max-ilabel_min + 1, sizeof(double)), // instead of ilabel_max to save some memory
    //     data.label_info.max
    // };
    

    // for (size_t i=0;i<k;i++) {
    //     int ilabel = data.points[i].ilabeltype;
    //     if (ilabel >= data.label_info.min && ilabel <= data.label_info.max) { // check if ilabel is legal
    //         class_count.array[ilabel-ilabel_min]++; // add the counter of this class
    //     }
    // }

    LRpoint2d query_result = {
        (Rpoint2d*) calloc(k, sizeof(Rpoint2d)),
        k,
    };

    if (query_result.rpl==NULL) {
        printf("Debug: cannot calloc the mem to store the query_result\n");
        free(rdistances.rpl);
        LRpoint2d rt = {NULL, 0};
        return rt;
    }
    
    // qsort_Array(class_count, false);
    // int point_index = -1;
    // for (int i=0;i<k;i++) {
    //     point_index = (int)class_count.array[i];
    //     query_result.rpl[i] = (Rpoint2d) {
    //         data.points[ point_index ],
    //         rdistances.rpl[ point_index ].rdistance
    //     };
    // }

    for (size_t i=0;i<k && i<data.len;i++) {
        query_result.rpl[i] = rdistances.rpl[i];
    }

    // free the memory
    free(rdistances.rpl);
    // free(class_count.array);

    return query_result;
}


int knn_classify_ilabel(LRpoint2d rt, ilabel_info ilab_info) {
    int ilabel_min = ilab_info.min;
    int ilabel_max = ilab_info.max;

    int ilabel = 0.0;

    Array class_count = {
        (double*) calloc(ilabel_max-ilabel_min + 1, sizeof(double)),
        ilabel_max - ilabel_min + 1
    };


    for (size_t i=0;i<rt.len;i++) {
        ilabel = rt.rpl[i].point.ilabeltype;

        if (ilabel>=ilabel_min&&ilabel<=ilabel_max) {
            class_count.array[ilabel-ilabel_min]++;
        }
        
    }
    int t_ilabel = 0;
    for (size_t i=0;i<ilabel_max;i++) {
        if (class_count.array[i] > class_count.array[t_ilabel]) {
            t_ilabel = i;
        }
    }

    // free the mem
    free(class_count.array);

    return t_ilabel + ilabel_min;

}