#include "matrix.h"
#include "geometry.h"
#include "smath.h"
#include "dataset.h"
#include "plot.h"
#include "raylib.h"

#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>


const int km_maxcount = 200;

// size_t readcsv_2d(const char* filename,LVector2* databuf) {
//     FILE* file = fopen(filename, "r");
//     if (file == NULL) {
//         perror("fopen");
//         exit(-1);
//     }

//     char linebuf[256];
//     fgets(linebuf, sizeof(linebuf), file); // emit the first line
//     double study_hours,attendance,sleep_hours,internet_usage,assignments_completed,previous_score,exam_score;
//     char placement_status[16];
//     size_t i = 0;
//     while (!feof(file) && i < km_maxcount) {
//         if (fgets(linebuf, sizeof(linebuf), file) == NULL) {
//             break;
//         }

//         int st = sscanf(linebuf, "%lf,%lf,%lf,%lf,%lf,%lf,%lf,%15s",
//                         &study_hours,&attendance,&sleep_hours,&internet_usage,
//                         &assignments_completed,&previous_score,&exam_score,
//                         placement_status);

//         if (st != 8) {
//             printf("errror parse csv file\n");
//             continue;
//         }
//         // process the line
//         databuf->vector[i] = (Vec2){study_hours, exam_score};
//         i++;
//     }

//     databuf->len = i;
//     printf("read %zu lines\n\tsuccessfully loaded the data into mem\n\n", i);
//     fclose(file);
//     return i;
// }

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



int main() {
    
    srand(time(NULL));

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


    const iVec2 winsize = {1500, 1200};

    InitWindow(winsize.x, winsize.y, "plot");
    SetTargetFPS(60);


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
            // prepare for showing cluster centroids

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

    CloseWindow();


    // free res
    printf("\nfree res\n");
    LabelTable_free2(&labtable);
    Dataset_free(&ds);

    return 0;
}