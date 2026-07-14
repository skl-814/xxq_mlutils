#include "dataset.h"
#include "matrix.h"
#include "smath.h"
#include "geometry.h"
#include "plot.h"

#include "raylib.h"

#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// config

const iVec2 winsize = {1000, 1000};


const int tabbar_height = 60;

iVec2 plotsize = {winsize.x-20, winsize.y-tabbar_height-20};

// /*
//                     (centre)plot title
// ytitle     ----------------------------------------
// ymax       |      |       |       |       |       |
//            |---------------------------------------
//            |      |       |       |       |       |
//            |---------------------------------------
//            |      |       |       |       |       |
//            |---------------------------------------
//            |      |       |       |       |       |
//            |---------------------------------------
//            |      |       |       |       |       |
// ymin/ xmin |---------------------------------------
//                                                         xmax xtitle

// */

const int pnum = 50;

const int knn_maxcount = 200;

const int km_maxcount = 200;


/*


            LR


*/


double randint2(Vec2 range) {
    double span = range.y - range.x;
    if (span <= 0.0) {
        return range.x;
    }
    return range.x + ((double)rand() / (double)RAND_MAX) * span;
}


int gen_test_data_linear_2d_f(int num,Vec2 xrange,Vec2 yrange,Vec2 bias,FILE* file) {
    // srand(time(NULL));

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
    // srand(time(NULL));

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

int show_lr() {
    // FILE *file = NULL;
    // fopen_s(&file, "testdata.txt", "w");
    // gen_test_data_linear_2d_f(100, (Vec2){0,100}, (Vec2){2,50}, (Vec2) {0.01,0.5}, file);
    // puts("generated test data");
    LVector2 data;
    data.len = pnum;
    data.vector = (Vec2*) calloc(pnum,sizeof(Vec2));

    gen_test_data_linear_2d_vec(pnum, (Vec2){0,100}, (Vec2){2,50}, (Vec2) {0.1,0.5}, data);

    puts("generated test data\nthe data:\n");
    print_LVector2(&data, 4);

    linear_2d_model model;

    calc_2d_linear_least_squares(&model, data, 1);

    show_linear_2d_model_info(model);

    Uiconfig uiconf = {0};
    uiconf.font = GetFontDefault();
    // uiconf.bg_color = BEIGE;

    // const iVec2 winsize = {1000, 1000};

    // InitWindow(1000, 1000, "plot");
    // SetTargetFPS(60);

    while(!WindowShouldClose()) {
        BeginDrawing();
        
        // DrawCircle(winsize.x/2, winsize.y/2, 100, RED);
        // WaitTime(5);

        ClearBackground(RAYWHITE);

        // PlotScatter(data, (iVec2){10, 10}, (iVec2){800,600}, "test data", "X", "Y",uiconf);
        // _PlotScatter(data, (iVec2){10,10}, (iVec2){800, 600}, uiconf);
        PlotScatter_with_2d_linear_model_pred(model, data, (iVec2){10, 10}, plotsize, "test data", "X", "Y",uiconf);

        EndDrawing();
    }

    // CloseWindow();
    
    // clean
    free(data.vector);

    return 0;
}






/*


            KNN 


*/
// note: need provide a inited dataset with labelTable given
size_t readcsv_knndataset(const char* filename, Dataset* dataset) {
    // config
    const int dim = 5; // read 4 rows of double and the last(4th) is a label(will be encoded to int)
    // end config

    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        perror("fopen");
        exit(-1);
    }

    char linebuf[64];
    // fgets(linebuf, sizeof(linebuf), file); // emit the first line
    double setosa, versi_color, virginica, petal_width;
    char label_buf[32];

    size_t i = 0;
    double data_arr[dim];
    while(!feof(file) && i < knn_maxcount) {
        if (fgets(linebuf, sizeof(linebuf), file) == NULL) {
            break;
        }

        int st = sscanf(linebuf, "%lf,%lf,%lf,%lf,%31s",
                        &setosa,&versi_color,&virginica,&petal_width,
                        label_buf);
        
        if (st != 5) {
            printf("Debug: error parse csv file\n");
            continue;
        }
        data_arr[0] = setosa;
        data_arr[1] = versi_color;
        data_arr[2] = virginica;
        data_arr[3] = petal_width;
        data_arr[4] = Label_encode_str(label_buf, dataset->labtable);
        if (fabs(-1 - data_arr[4])<1e-6) {
            printf("Debug: failed to encode label: |%s| to int\n", label_buf);
        }

        // set to dataset.data (vMatrix)

        st = vMatrix_line_from_arr(dataset->data, data_arr, i);
        if (st!= 5){
            printf("Debug: error set line of dataset.data (vMatrix_line_from_arr() failed)\n");
            continue;
        }

        i++;
    }

    // databuf->len = i;
    printf("Info: read %zu lines\n\tsuccessfully loaded the data\n\n", i);
    fclose(file);
    return i;
}

typedef struct {
    double distance;
    size_t idx;
} DistIndex;

typedef struct {
    unsigned int k;
    size_t* rows;
    size_t sum_rows;
} KNN_config;

int cmp_DistIndex(const void* a, const void* b) {
    const DistIndex* da = (const DistIndex*) a;
    const DistIndex* db = (const DistIndex*) b;

    if (da->distance < db->distance) return -1;
    if (da->distance > db->distance) return 1;
    return 0;
}

// note: please specifiy the rows that is used (only 2 in total)
// return encoded Label (int)
int knn_classify_2d(Dataset ds, Point2d query, KNN_config kconf ,LabelTable labtab) {

    // verify that dataset has correct TaskType
    if (ds.task != TASK_CLASSIFICATION) {
        printf("Debug: wrong TaskType of dataset: ds.task != TASK_CLASSIFICATION\n");
        return -1;
    }
    // verify that kconf is valid
    for (size_t i=0;i<kconf.sum_rows;i++) {
        if (kconf.rows[i]<ds.data.shape.rows) {
            ; // pass
        } else {
            return -1;
        }
    }

    const int sample_count = ds.data.shape.lines;
    // calc and store all distance
    DistIndex* rdarr = (DistIndex*) calloc(sample_count, sizeof(DistIndex));
    for (size_t i=0;i<ds.data.shape.lines;i++) {
        Point2d p = {
            vMatrix_get(ds.data, (Mposition) {i, kconf.rows[0]}),
            vMatrix_get(ds.data, (Mposition) {i, kconf.rows[1]})
        };
        rdarr[i] = (DistIndex) {
            euclidean_distanceVec2(p, query),
            i
        };
    }

    qsort(rdarr, sample_count, sizeof(DistIndex), cmp_DistIndex);

    const size_t label_col = ds.data.shape.rows - 1;
    const int encoded_label = (int) vMatrix_get(ds.data, (Mposition) {rdarr[0].idx, label_col});

    for (size_t i=0;i<kconf.k;i++) {
        int encoded_label = (int) vMatrix_get(ds.data, (Mposition) {rdarr[i].idx, label_col});
        
        printf(" NO.%zu candiate: %s ",i+1, Label_decode(encoded_label, labtab).string);

    }
    printf("\n");
    
    // free res
    free(rdarr);

    return encoded_label;
}

// return encoded Label (int)
int knn_classify_Nd(Dataset ds, PointNd query, KNN_config kconf) {

    // verify that dataset has correct TaskType
    if (ds.task != TASK_CLASSIFICATION) {
        printf("Debug: wrong TaskType of dataset: ds.task != TASK_CLASSIFICATION\n");
        return -1;
    }
    // verify that kconf is valid
    for (size_t i=0;i<kconf.sum_rows;i++) {
        if (kconf.rows[i]<ds.data.shape.rows) {
            ; // pass
        } else {
            return -1;
        }
    }

    const int sample_count = ds.data.shape.lines;
    // calc and store all distance
    DistIndex* rdarr = (DistIndex*) calloc(sample_count, sizeof(DistIndex));

    PointNd pn = {
        kconf.sum_rows,
        (double*) calloc(kconf.sum_rows, sizeof(double))
    };
    if (pn.corrod==NULL) {
        printf("Debug: failed to calloc memory for temp PointNd\n");
        return -1;
    }
        for (size_t i=0;i<ds.data.shape.lines;i++) {
            for (size_t j=0;j<kconf.sum_rows;j++) {
                pn.corrod[j] = vMatrix_get(ds.data, (Mposition) {i, kconf.rows[j]});
            }
        rdarr[i] = (DistIndex) {
            euclidean_distancePointNd(pn, query),
            i
        };
    }

    qsort(rdarr, sample_count, sizeof(DistIndex), cmp_DistIndex);

    const size_t label_col = ds.data.shape.rows - 1;
    const int encoded_label = (int) vMatrix_get(ds.data, (Mposition) {rdarr[0].idx, label_col});
    
    // free res
    free(rdarr);
    free(pn.corrod);

    return encoded_label;
}

int show_knn() {

        const int dim = 5;

    LabelTable labtable = {0};
    int indexs[3] = {0,1,2};
    // str label_names[3] = {
    //     (str) {"setosa", strlen("setosa")},
    //     (str) {"versi_color", strlen("versi_color")},
    //     (str) {"virginica", strlen("virginica")}
    // };
    str label_names[3] = {
        (str) {"Iris-setosa", strlen("Iris-setosa")},
        (str) {"Iris-versicolor", strlen("Iris-versicolor")},
        (str) {"Iris-virginica", strlen("Iris-virginica")}
    };
    LabelTable_init(&labtable, indexs, label_names, 3);
    
    Dataset ds = {0};

    Dataset* ds_ptr = Dataset_init(&ds, (Mshape) {knn_maxcount, dim}, TASK_CLASSIFICATION, labtable);
    if (ds_ptr==NULL) {
        printf("Debug: failed to init Dataset,likely to be a memory issue. exit\n");
        return 0;

    }
    size_t n = readcsv_knndataset("assert/iris.csv", &ds);

        
    size_t r[4] = {0, 1, 2, 3};
    KNN_config kconf = {
        4,
        r,
        4
    };

    Uiconfig uiconf = {0};
    uiconf.font = GetFontDefault();
    // uiconf.bg_color = BEIGE;

    // const iVec2 winsize = {1500, 1200};

    // InitWindow(winsize.x, winsize.y, "plot");
    // SetTargetFPS(60);

    while(!WindowShouldClose()) {
        BeginDrawing();
        
        // DrawCircle(winsize.x/2, winsize.y/2, 100, RED);
        // WaitTime(5);

        ClearBackground(RAYWHITE);

        LVector2 points = {
            (Vec2*) calloc(ds.data.shape.lines, sizeof(Vec2)),
            ds.data.shape.lines
        };
        if (points.vector==NULL) {
            printf("Debug: cannot calloc enough memory for prepration of plot: create (LVector2) points\n");
            EndDrawing();
            CloseWindow();
            
            return -1;
        }
        vMatrix_row_to_LVector2(ds.data, &points, 0, 1);
        // print_LVector2(&points, 3);
        Rectangle plotarea = PlotScatter_nocut(points, (iVec2){10, 10}, plotsize, "iris knn", "sepal length ", "sepal width", uiconf);
        if (CheckCollisionPointRec(GetMousePosition(), plotarea)) {//mouse ptr in plot
            Vector2 pos = GetMousePosition();


            // calc the real position of points
            Vec2 xr, yr;
            getmaxmin_LVector2(points, &xr, &yr);
            double x = xr.x + (pos.x - plotarea.x) / plotarea.width * (xr.y - xr.x);
            double y = yr.y - (pos.y - plotarea.y) / plotarea.height * (yr.y - yr.x);

            Point2d point = {x, y};
            int ilab = knn_classify_2d(ds, point, kconf, labtable);
            str label = Label_decode(ilab, labtable);

            char a[128];

            sprintf(a, "on screen at (%d, %d), it's (%.2lf, %.2lf)", (int)pos.x, (int)pos.y, x, y);
            Vector2 size1 = MeasureTextEx(uiconf.font, a, 20, 1.0);
            DrawTextEx(uiconf.font, a, (Vector2){20, 10+800+20}, 20, 1.0, BLUE);
        
            char b[128];
            sprintf(b, "classified as %s", label.string);
            Vector2 size2 = MeasureTextEx(uiconf.font, a, 20, 1.0);
            DrawTextEx(uiconf.font, b, (Vector2) {20, 10+800+20+size1.y+30}, 20, 1.0, BLUE);
        }
        // _PlotScatter(data, (iVec2){10,10}, (iVec2){800, 600}, uiconf);
        
        EndDrawing();
    }

    // CloseWindow();


    // printf("input the query new point, (%s=, %s=, %s=, %s=): ",
    //      "sepal length ", "sepal width", "petal length", "petal width");
    // double arr[4];
    // scanf("%lf,%lf,%lf,%lf",&arr[0], &arr[1], &arr[2], &arr[3]);
    // PointNd queryNd = {
    //     .dimension = 4,
    //     .corrod = arr
    // };
    // int ilab = knn_classify_Nd(ds, queryNd, kconf);
    // str label = Label_decode(ilab, labtable);
    // printf("it is %s (label index=%d)\n", label.string, ilab);

    // free res
    LabelTable_free(&labtable);
    Dataset_free(&ds);
    return 0;
}



/*



            k-means



*/

// note: need provide a inited dataset with labelTable given
size_t readcsv_kmeansdataset(const char* filename, Dataset* dataset) {
    // config
    const int dim = 8; // read 4 rows of double and the last(4th) is a label(will be encoded to int)
    // end config

    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        perror("fopen");
        exit(-1);
    }

    char linebuf[256];
    fgets(linebuf, sizeof(linebuf), file); // emit the first line
    double study_hours,attendance,sleep_hours,internet_usage,assignments_completed,previous_score,exam_score;

    // it store placement_status now
    char label_buf[32];

    size_t i = 0;
    double data_arr[dim+1];
    while(!feof(file) && i < km_maxcount) {
        if (fgets(linebuf, sizeof(linebuf), file) == NULL) {
            break;
        }

        int st = sscanf(linebuf, "%lf,%lf,%lf,%lf,%lf,%lf,%lf,%31[^\n]",
                        &study_hours,
                        &attendance,
                        &sleep_hours,
                        &internet_usage,
                        &assignments_completed,
                        &previous_score,
                        &exam_score,
                        label_buf);
        
        if (st != 8) {
            printf("Debug: error parse csv file: read %d rows\n", st);
            continue;
        }
        data_arr[0] = study_hours;
        data_arr[1] = attendance;
        data_arr[2] = sleep_hours;
        data_arr[3] = internet_usage;
        data_arr[4] = assignments_completed;
        data_arr[5] = previous_score;
        data_arr[6] = exam_score;
        data_arr[7] = Label_encode_str(label_buf, dataset->labtable);
        data_arr[8] = 0;
        if (fabs(-1 - data_arr[7])<1e-6) {
            printf("Debug: failed to encode label: |%s| to int\n", label_buf);
        }

        // set to dataset.data (vMatrix)
        
        // this for debug
        // printf("line %zu: %.1lf, %.1lf, %.1lf, %.1lf, %.1lf, %.1lf, %.1lf, %.1lf\n", i,
        //     data_arr[0], data_arr[1], data_arr[2], data_arr[3], data_arr[4], data_arr[5], data_arr[6], data_arr[7]);
        st = vMatrix_line_from_arr(dataset->data, data_arr, i);
        if (st!= dim+1){
            printf("Debug: error set line of dataset.data (vMatrix_line_from_arr() failed)\n");
            // printf("%d\n", st);
            continue;
        }

        i++;
    }

    // databuf->len = i;
    printf("Info: read %zu lines\n\t%s the data: expected read %d lines,get %zu lines\n\n", i, (km_maxcount==i)? "successfully loaded" : "failed to load", km_maxcount, i);
    fclose(file);
    return i;
}

double arr_min(const double* arr, size_t len) {
    double min = arr[0];
    for (size_t i=0;i<len;i++) {
        if (arr[i] < min) {
            min = arr[i];
        }
    }
    return min;
}
size_t arr_min_id(const double* arr, size_t len) {
    size_t minid = 0;
    for (size_t i=0;i<len;i++) {
        if (arr[i] < arr[minid]) {
            minid = i;
        }
    }
    return minid;
}

double arr_max(const double* arr, size_t len) {
    double max = arr[0];
    for (size_t i=0;i<len;i++) {
        if (arr[i] > max) {
            max = arr[i];
        }
    }
    return max;
}
size_t arr_max_id(const double* arr, size_t len) {
    size_t maxid = 0;
    for (size_t i=0;i<len;i++) {
        if (arr[i] > arr[maxid]) {
            maxid = i;
        }
    }
    return maxid;
}

/*

dimension   0     1     2,    ... n
            row0, row1, row2, ... rown

line0       0,    0,    0,    ... cluster index
(point 0)

line1       0,    0,    0,    ... cluster index
(point 1)

line2       0,    0,    0,    ... cluster index
(point 2)

*/

typedef struct {
    Point2d corrod;
    size_t count;
    double sum_distance;
} Cluster2d;

typedef struct {
    unsigned int k;
    size_t* rows;
    size_t sum_rows;
    double epsilon; // 1e-4;
    long max_iter; // max num of iter. -1 for continue until there's no update of cluster
} KMeans_config;

int cmp_ClusterIndex(const void* a, const void* b) {
    const Cluster2d* da = (const Cluster2d*) a;
    const Cluster2d* db = (const Cluster2d*) b;

    if (da->count < db->count) return -1;
    if (da->count > db->count) return 1;
    return 0;
}

int irandrg(const int min, const int max) {
    return rand() % (max-min) + min;
}

// please call "srand(time(NULL))" before use it
Cluster2d* init_centroids_2d(const Dataset ds, const KMeans_config kmconf) {
    
    Cluster2d* clus = (Cluster2d*) calloc(kmconf.k, sizeof(Cluster2d));
    if (clus==NULL) {
        printf("Debug: calloc for init the cluster2d fialed, likely to be a memory issue\n");
        return NULL;
    }
    // randomly init clusters
    bool flg = false;
    Point2d pn;
    for (size_t i=0;i<kmconf.k;i++) {
        do {
            int r = irandrg(0, ds.data.shape.lines-1);
            pn = (Point2d) {
                vMatrix_get(ds.data, (Mposition) {r, kmconf.rows[0]}),
                vMatrix_get(ds.data, (Mposition) {r, kmconf.rows[1]})
            };
            for (size_t j=0;j<i;j++) { //check if there's repeat point
                if (clus[j].corrod.x==pn.x&&clus[j].corrod.y==pn.y) {
                    flg = true;
                    break;
                } else {
                    flg = false;
                }
            }
        } while (flg);
        clus[i].corrod = pn;
    }
    return clus;
}

size_t assign_clusters(Dataset* ds, Cluster2d* clus, const KMeans_config kmconf) {
    unsigned int k = kmconf.k;

    double* rdarr = (double*) calloc(k, sizeof(double));
    if (rdarr==NULL) {
        printf("Debug: failed to calloc memory for temp store the points' distance to cluster\n");
        return 0;
    }
    for (size_t i=0;i<ds->data.shape.lines;i++) {
        // a point
        Point2d p = {
                    vMatrix_get(ds->data, (Mposition) {i, kmconf.rows[0]}),
                    vMatrix_get(ds->data, (Mposition) {i, kmconf.rows[1]})
                };
        
        size_t bst = 0;
        double min_d = DBL_MAX;
        for (size_t j=0;j<kmconf.k;j++) {
            double d = euclidean_distanceVec2(p, clus[j].corrod);
            if (d<min_d) {
                bst = j;
                min_d = d;
            }
        }
        // size_t bstc = clus[0].idx;
        // double min_d = DBL_MAX;
        // for (size_t j=0;j<k;j++) {
        //     Point2d n = (Vec2) {
        //             vMatrix_get(ds->data, (Mposition) {clus[j].idx, kmconf.rows[0]}),
        //             vMatrix_get(ds->data, (Mposition) {clus[j].idx, kmconf.rows[1]}),
        //         };
        //     double d = euclidean_distanceVec2(p, n);
        //     if (d<min_d) {
        //         min_d = d;
        //         bstc = clus[j].idx;
        //     }

        // }
        
        clus[bst].count++;
        vMatrix_set(ds->data, (Mposition) {i, ds->data.shape.rows-1}, bst);
    }
    return kmconf.k;
}

double update_centroids(Dataset* ds, Cluster2d* clus, const KMeans_config kmconf) {

    Cluster2d n_clus[kmconf.k];
    for (size_t i=0;i<kmconf.k;i++) {
        n_clus[i].corrod = (Point2d) {0.0, 0.0};
        n_clus[i].count = 0;
        n_clus[i].sum_distance = 0.0;
    }

    for (size_t i=0;i<ds->data.shape.lines;i++) {
        size_t clus_idx = (size_t) vMatrix_get(ds->data, (Mposition) {i, ds->data.shape.rows-1});

        Point2d p = {
            vMatrix_get(ds->data, (Mposition) {i, kmconf.rows[0]}),
            vMatrix_get(ds->data, (Mposition) {i, kmconf.rows[1]})
        };
        n_clus[clus_idx].corrod.x += p.x;
        n_clus[clus_idx].corrod.y += p.y;
        n_clus[clus_idx].count++;
    }

    double max_move = 0.0;
    for (size_t i=0;i<kmconf.k;i++) {
        if (n_clus[i].count > 0) {
            n_clus[i].corrod.x /= (double) n_clus[i].count;
            n_clus[i].corrod.y /= (double) n_clus[i].count;
        }

        double d_move = euclidean_distanceVec2(clus[i].corrod, n_clus[i].corrod);
        if (d_move > max_move) {
            max_move = d_move;
        }
    }

    memcpy(clus, n_clus, kmconf.k * sizeof(Cluster2d));
    return max_move;
}

bool is_converged(const double max_move, const KMeans_config kmconf) {
    return max_move<kmconf.epsilon;
}

Cluster2d* kmeans(Dataset* ds, Cluster2d* clus, KMeans_config kmconf) {
    clus = init_centroids_2d(*ds, kmconf);
    assign_clusters(ds, clus, kmconf);
    for (size_t i=0;i<kmconf.max_iter;i++) {
        double max_move = update_centroids(ds, clus, kmconf);
        assign_clusters(ds, clus, kmconf);
        if (is_converged(max_move, kmconf)) {
            printf("INFO: converged after %zu iteration\n", i+1);
            break;
        }
    }
    return clus;
}

double kmeans_iter(Dataset* ds, Cluster2d* clus, KMeans_config kmconf) {
    
    double max_move = update_centroids(ds, clus, kmconf);
    assign_clusters(ds, clus, kmconf);
    return max_move;

}


int show_kmeans() {


    // srand(time(NULL));

    const int dim = 8;

    LabelTable labtable = {0};
    int indexs[2] = {0,1,};
     str label_names[3] = {
        (str) {"Placed", strlen("Placed")},
        (str) {"Not Placed", strlen("Not Placed")}, // our csv reader cannot process with this kind of column: "Not Placed" got "Not"
        // (str) {"Not", strlen("Not")},
    };

    LabelTable_init(&labtable, indexs, label_names, 2);
    
    Dataset ds = {0};

    Dataset* ds_ptr = Dataset_init(&ds, (Mshape) {km_maxcount, dim+1}, TASK_CLASSIFICATION, labtable);
    // using 'dim+1' to store which the cluster the point is belonged to

    if (ds_ptr==NULL) {
        printf("Debug: failed to init Dataset,likely to be a memory issue. exit\n");
        return 0;

    }
    size_t n = readcsv_kmeansdataset("assert/b.csv", &ds);

    // print_vMatrix(ds.data, 1);

    // size_t rows[2] = {0,1};
    // KNN_config kconf = {
    //     3,
    //     rows,
    //     2
    // };
    // printf("input the query new point, (%s=, %s=): ", "a", "b");
    // double a,b;
    // scanf("%lf,%lf",&a, &b);
    // Point2d query = {a, b};
    // int ilab = knn_classify_2d(ds, query, kconf);
    // str label = Label_decode(ilab, labtable);
    // printf("it is %s\n", label.string);
    size_t rows[2] = {0,1};
    KMeans_config kmconf = {
        3,
        rows,
        2,
        1e-6,
        100
    };
    Cluster2d *clus = NULL;
    // kmeans(&ds, clus,  kmconf);

    clus = init_centroids_2d(ds, kmconf);
    assign_clusters(&ds, clus, kmconf);
    bool converged = false;


    Uiconfig uiconf = {0};
    uiconf.font = GetFontDefault();
    // uiconf.bg_color = BEIGE;
    Color point_colors[] = {
        BLUE,
        GREEN,
        YELLOW,
        RED,
        MAGENTA
    };


    // const iVec2 winsize = {1500, 1200};

    // InitWindow(winsize.x, winsize.y, "plot");
    // SetTargetFPS(60);


    size_t i=0;
    while(!WindowShouldClose()) {
        BeginDrawing();

        ClearBackground(RAYWHITE);

        // LVector2 points = {
        //     (Vec2*) calloc(ds.data.shape.lines, sizeof(Vec2)),
        //     ds.data.shape.lines
        // };
        // if (points.vector==NULL) {
        //     printf("Debug: cannot calloc enough memory for prepration of plot: create (LVector2) points\n");
        //     EndDrawing();
        //     CloseWindow();
            
        //     return -1;
        // }

        // vMatrix_row_to_LVector2(ds.data, &points, 0, 1);
        // print_LVector2(&points, 3);
        // Rectangle plotarea = PlotScatter_nocut(points, (iVec2){10, 10}, (iVec2){1000,800}, "iris knn", "sepal length ", "sepal width", uiconf);
        // if (CheckCollisionPointRec(GetMousePosition(), plotarea)) {//mouse ptr in plot
        //     Vector2 pos = GetMousePosition();


        //     // calc the real position of points
        //     Vec2 xr, yr;
        //     getmaxmin_LVector2(points, &xr, &yr);
        //     double x = xr.x + (pos.x - plotarea.x) / plotarea.width * (xr.y - xr.x);
        //     double y = yr.y - (pos.y - plotarea.y) / plotarea.height * (yr.y - yr.x);

        double max_move = DBL_MAX;
            if (i<kmconf.max_iter &&! converged) {
                max_move = kmeans_iter(&ds, clus, kmconf);
                printf("kmeans iter: %zu, max_move=%lf\n",i+1, max_move);

                if (is_converged(max_move, kmconf)) {
                    printf("INFO: converged after %zu iteration\n", i+1);
                    converged = true;
                }
            }
            
        // draw 
        Point2d clus_centers[kmconf.k];
            for (size_t i=0;i<kmconf.k;i++) {
                clus_centers[i] = clus[i].corrod;
            }
            
            // draw 
        PlotScatter_with_clusters(
            ds,
            0, 1,
            ds.data.shape.rows-1,
            (iVec2) {10, 10},
            (iVec2) {800, 800},
            "kmeans", "X", "Y",
            uiconf,
            point_colors,
            3,
            clus_centers,
            kmconf.k
            );
        
        EndDrawing();
        i++;
        WaitTime(0.25);
    }

    // CloseWindow();


    // free res
    printf("\nfree res\n");
    LabelTable_free(&labtable);
    Dataset_free(&ds);

    return 0;
}



// main


typedef enum {
    TAB_COVER=0,
    TAB_LR,
    TAB_KNN,
    TAB_KM,
} Tabs;
const int tabcount = 4;


void cover_draw(void) {
    Font f = GetFontDefault();
    const char* title = "ML Algorithms Demo";
    Vector2 ts = MeasureTextEx(f, title, 50, 1.0);
    DrawTextEx(f, title,
        (Vector2){(winsize.x - ts.x)/2, 150}, 50, 1.0, BLACK);

    const char* sub = "Linear Regression  |  K-Means  |  KNN Classification";
    Vector2 ss = MeasureTextEx(f, sub, 25, 1.0);
    DrawTextEx(f, sub,
        (Vector2){(winsize.x - ss.x)/2, 230}, 25, 1.0, DARKGRAY);

    const char* hint = "Click tabs below to navigate";
    Vector2 hs = MeasureTextEx(f, hint, 20, 1.0);
    DrawTextEx(f, hint,
        (Vector2){(winsize.x - hs.x)/2, 300}, 20, 1.0, GRAY);
}


void draw_tab_bar(Tabs* current) {
    Rectangle bar = {0, winsize.y - tabbar_height, winsize.x, tabbar_height};
    DrawRectangleRec(bar, (Color){230, 230, 230, 255});
    DrawLine(0, winsize.y - tabbar_height, winsize.x, winsize.y - tabbar_height, BLACK);

    const char* names[tabcount] = {
        "Cover", "Linear Regression", "K-Means", "KNN"
    };
    float bw = winsize.x / (float)tabcount;
    Font f = GetFontDefault();
    for (int i = 0; i < tabcount; i++) {
        Rectangle btn = {i * bw, winsize.y - tabbar_height, bw, tabbar_height};
        bool hover = CheckCollisionPointRec(GetMousePosition(), btn);
        Color bg = (i == *current)
            ? (Color){100, 150, 255, 255}
            : (hover ? (Color){210, 210, 210, 255}
                     : (Color){240, 240, 240, 255});
        DrawRectangleRec(btn, bg);
        DrawRectangleLinesEx(btn, 1, BLACK);
        Vector2 ts = MeasureTextEx(f, names[i], 20, 1.0);
        DrawTextEx(f, names[i],
            (Vector2){btn.x + (btn.width - ts.x)/2,
                      btn.y + (btn.height - ts.y)/2},
            20, 1.0, BLACK);
        if (hover && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
            *current = (Tabs)i;
        }
    }
}

int main() {
    srand(time(NULL));

    Tabs currenttab = TAB_COVER;
    
    InitWindow(winsize.x, winsize.y, "ML demo");
    SetTargetFPS(60);

    while(!WindowShouldClose()) {
        BeginDrawing();

        ClearBackground(RAYWHITE);

        switch (currenttab) {
            case TAB_COVER: {
                cover_draw();
                // currenttab = TAB_COVER;
                break;
            }
            case TAB_LR: {
                show_lr();
                currenttab = TAB_COVER;
                break;
            }
            case TAB_KNN: {
                show_knn();
                currenttab = TAB_COVER;
                break;
            }
            case TAB_KM: {
                show_kmeans();
                currenttab = TAB_COVER;
                break;
            }
        }

        draw_tab_bar(&currenttab);
        EndDrawing();
    }
    CloseWindow();
}