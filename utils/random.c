#include <stdlib.h>

#include <time.h>

#include "random.h"

// use "srand(time(NULL))" before use it
int randint(const int min, const int max) {
    // srand(time(NULL));
    // int r = 0;
    // while(r==0) {
    //     r = rand(); // avoid get zero
    // }
    // int rt = (double)(max - min) / r + min;
    int rt = min + (int)( (double)rand() / (RAND_MAX + 1.0) * (max-min+1) ); 
    return rt;
}

// use "srand(time(NULL))" before use it
size_t randsize_t(const size_t min, const size_t max) {
    // // srand(time(NULL));
    // int r = 0;
    // while(r==0) {
    //     r = rand(); // avoid get zero
    // }
    // size_t rt = (double)(max - min) / r + min;
    size_t rt = min + (size_t)( (double)rand() / (RAND_MAX + 1.0) * (max-min+1) );
    return rt;
}

// use "srand(time(NULL))" before use it
double randlf(const double min, const double max) {
    // int r = rand();
    // if (r==0&&min<0&&max>0) {
    //     return r;
    // }
    // while (r==0) {
    //     r = rand();
    // }
    // double rt = (max - min) /r + min;
    double rt = min + (double)rand() / (RAND_MAX + 1.0) * (max-min);
    return rt;
}

// use "srand(time(NULL))" before use it
long double randllf(const long double min, const long double max) {
    // int r = rand();
    // if (r==0&&min<0&&max>0) {
    //     return r;
    // }
    // while (r==0) {
    //     r = rand();
    // }
    // long double rt = (max - min) /r + min;
    long double rt = min + (double)rand() / (RAND_MAX + 1.0) * (max-min);
    return rt;
}

// use "srand(time(NULL))" before use it
float randf(const float min, const float max) {
    // int r = rand();
    // if (r==0&&min<0&&max>0) {
    //     return r;
    // }
    // while (r==0) {
    //     r = rand();
    // }
    // float rt = (max - min) /r + min;
    float rt = min + (double)rand() / (RAND_MAX + 1.0) * (max-min);
    return rt;
}
