#include <stdlib.h>
#include <time.h>

#include "testdata.h"

double randint2(Vec2 range) {
    // srand(time(NULL));
    int r = 0;
    while (r==0) {
        r = rand(); // avoid get zero
    }
    double rt = (double)(range.y-range.x) / r + range.x;
    return rt;
}


int gen_test_data_linear_2d_f(int num,Vec2 xrange,Vec2 yrange,Vec2 bias,FILE* file) {
    srand(time(NULL));

    double k = randint2((Vec2){0.01,50});
    double b = randint2((Vec2){0.01,100});
    double x = xrange.x;
    double step = (xrange.y - xrange.x) / num;
    double y = 0.0;
    for (int i=0;i<num;i++,x+=step) {
        y = k * x + b + randint2(bias);
        fprintf(file, "%lf,%lf\n",x,y);
    }
    return num;
}

int gen_test_data_linear_2d_vec(int num,Vec2 xrange,Vec2 yrange,Vec2 bias,LVector2 data) {
    srand(time(NULL));

    double k = randint2((Vec2){0.01,50});
    double b = randint2((Vec2){0.01,100});
    double x = xrange.x;
    double step = (xrange.y - xrange.x) / num;
    double y = 0.0;
    int i=0;
    for (;i<num;i++,x+=step) {
        data.vector[i].x = x;
        y = k * x + b + randint2(bias);
        data.vector[i].y = y;
    }
    return i;
}