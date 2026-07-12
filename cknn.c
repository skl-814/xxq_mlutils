#include "dataset.h"
#include "matrix.h"
#include "smath.h"
#include "geometry.h"
// #include "plot.h"

// #include "raylib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const int maxcount = 1000;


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
    while(!feof(file) && i < maxcount) {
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

        // process the line
         
    //     databuf->data[i].point = (PointNd){
    //         dimensions,
    //         (double*) calloc(dimensions, sizeof(double))
    //     };
    //     // give value to every dimension of the point

    //     for (size_t j = 0; j < dimensions; ++j) {
    //         if (j == 0) {
    //             databuf->data[i].point.corrod[j] = setosa;
    //         } else if (j == 1) {
    //             databuf->data[i].point.corrod[j] = versi_color;
    //         } else {
    //             databuf->data[i].point.corrod[j] = virginica;
    //         }
    //     }

    //     i++;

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
int knn_classify_2d(Dataset ds, Point2d query, KNN_config kconf) {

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

    Dataset* ds_ptr = Dataset_init(&ds, (Mshape) {150, dim}, TASK_CLASSIFICATION, labtable);
    if (ds_ptr==NULL) {
        printf("Debug: failed to init Dataset,likely yo be a memory issue. exit\n");
        return 0;

    }
    size_t n = readcsv_knndataset("assert/iris.csv", &ds);

    // print_vMatrix(ds.data, 4);

    // Uiconfig uiconf = {0};
    // uiconf.font = GetFontDefault();
    // // uiconf.bg_color = BEIGE;

    // const iVec2 winsize = {1500, 1200};

    // InitWindow(winsize.x, winsize.y, "plot");
    // SetTargetFPS(60);

    // while(!WindowShouldClose()) {
    //     BeginDrawing();
        
    //     // DrawCircle(winsize.x/2, winsize.y/2, 100, RED);
    //     // WaitTime(5);

    //     ClearBackground(RAYWHITE);

    //     if (ds.data.data==NULL) {
    //         EndDrawing();
    //         continue;
    //     }

    // }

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


    
    size_t r[4] = {0, 1, 2, 3};
    KNN_config kconf = {
        4,
        r,
        4
    };
    printf("input the query new point, (%s=, %s=, %s=, %s=): ",
         "sepal length ", "sepal width", "petal length", "petal width");
    double arr[4];
    scanf("%lf,%lf,%lf,%lf",&arr[0], &arr[1], &arr[2], &arr[3]);
    PointNd queryNd = {
        .dimension = 4,
        .corrod = arr
    };
    int ilab = knn_classify_Nd(ds, queryNd, kconf);
    str label = Label_decode(ilab, labtable);
    printf("it is %s (label index=%d)\n", label.string, ilab);

    // free res
    LabelTable_free2(&labtable);
    Dataset_free(&ds);
}