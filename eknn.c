#include "dataset.h"
#include "matrix.h"
#include "smath.h"
#include "geometry.h"
#include "plot.h"

#include "raylib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const int knn_maxcount = 150;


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
VecN knn_classify_Nd(Dataset ds, PointNd query, KNN_config kconf, const LabelTable labtab) {

    // verify that dataset has correct TaskType
    if (ds.task != TASK_CLASSIFICATION) {
        printf("Debug: wrong TaskType of dataset: ds.task != TASK_CLASSIFICATION\n");
        return (VecN) {
            0,
            NULL
        };
    }
    // verify that kconf is valid
    for (size_t i=0;i<kconf.sum_rows;i++) {
        if (kconf.rows[i]<ds.data.shape.rows) {
            ; // pass
        } else {
            return (VecN) {
                0,
                NULL
            };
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
        return (VecN) {
            0,
            NULL
        };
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
    VecN rt = {
        kconf.k,
        (double*) calloc(kconf.k, sizeof(double))
    };
    qsort(rdarr, sample_count, sizeof(DistIndex), cmp_DistIndex);

    const size_t label_col = ds.data.shape.rows - 1;
    for (size_t i=0;i<kconf.k;i++) {
        int encoded_label = (int) vMatrix_get(ds.data, (Mposition) {rdarr[i].idx, label_col});
        
        printf(" NO.%zu candiate: %s ",i+1, Label_decode(encoded_label, labtab).string);

    }
    printf("");
    // free res
    free(rdarr);
    free(pn.corrod);

    return rt;
}

int main() {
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

    const iVec2 winsize = {1500, 1200};

    InitWindow(winsize.x, winsize.y, "plot");
    SetTargetFPS(60);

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
        Rectangle plotarea = PlotScatter_nocut(points, (iVec2){10, 10}, (iVec2){1000,800}, "iris knn", "sepal length ", "sepal width", uiconf);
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

    CloseWindow();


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

    // // free res
    // LabelTable_free2(&labtable);
    // Dataset_free(&ds);
}