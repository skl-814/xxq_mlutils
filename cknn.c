#include "dataset.h"
#include "matrix.h"
#include "smath.h"
#include "plot.h"

#include "raylib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const int maxcount = 1000;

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
//     while(!feof(file) && i < maxcount) {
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
    printf("read %zu lines\n\tsuccessfully loaded the data into mem\n\n", i);
    fclose(file);
    return i;
}

int main() {
    const int dim = 5;

    LabelTable labtable = {0};
    int indexs[3] = {0,1,2};
    str label_names[3] = {
        (str) {"setosa", strlen("setosa")},
        (str) {"versi_color", strlen("versi_color")},
        (str) {"virginica", strlen("virginica")}
    };
    LabelTable_init(&labtable, indexs, label_names, 3);
    
    Dataset ds = {0};
    Dataset_init(&ds, (Mshape) {150, 5}, TASK_CLASSIFICATION, labtable);

    size_t n = readcsv_knndataset("assert/iris.csv", &ds);

    print_vMatrix(ds.data, 4);
    
}