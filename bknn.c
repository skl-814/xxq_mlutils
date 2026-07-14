#include "dataset.h"
#include "smath.h"
#include "knn.h"
#include "plot.h"

#include "raylib.h"

#include <stdio.h>
#include <stdlib.h>

// LVector2 data;

const int knn_maxcount = 1000;

size_t readcsv_2d(const char* filename,LVector2* databuf) {
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        perror("fopen");
        exit(-1);
    }

    char linebuf[256];
    fgets(linebuf, sizeof(linebuf), file); // emit the first line
    double study_hours,attendance,sleep_hours,internet_usage,assignments_completed,previous_score,exam_score;
    char placement_status[16];
    size_t i = 0;
    while(!feof(file) && i < knn_maxcount) {
        if (fgets(linebuf, sizeof(linebuf), file) == NULL) {
            break;
        }

        int st = sscanf(linebuf, "%lf,%lf,%lf,%lf,%lf,%lf,%lf,%15s",
                        &study_hours,&attendance,&sleep_hours,&internet_usage,
                        &assignments_completed,&previous_score,&exam_score,
                        placement_status);

        if (st != 8) {
            printf("errror parse csv file\n");
            continue;
        }
        // process the line
        databuf->vector[i] = (Vec2){study_hours, exam_score};
        i++;
    }

    databuf->len = i;
    printf("read %zu lines\n\tsuccessfully loaded the data into mem\n\n", i);
    fclose(file);
    return i;
}

// note: currently we CANNOT auto read data using the dataset.labels
size_t readcsv_knndataset(const char* filename,knndataset* databuf) {
    // config

    const int dimensions = 3;

    // end config

    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        perror("fopen");
        exit(-1);
    }

    char linebuf[256];
    // fgets(linebuf, sizeof(linebuf), file); // emit the first line
    double setosa, versi_color, virginica, petal_width;
    char label_str[32];

    size_t i = 0;
    while(!feof(file) && i < knn_maxcount) {
        if (fgets(linebuf, sizeof(linebuf), file) == NULL) {
            break;
        }

        int st = sscanf(linebuf, "%lf,%lf,%lf,%lf,%31s",
                        &setosa,&versi_color,&virginica,&petal_width,
                        label_str);

        if (st != 5) {
            printf("errror parse csv file\n");
            continue;
        }
        // process the line
         
        databuf->data[i].point = (PointNd){
            dimensions,
            (double*) calloc(dimensions, sizeof(double))
        };
        // give value to every dimension of the point

        for (size_t j = 0; j < dimensions; ++j) {
            if (j == 0) {
                databuf->data[i].point.corrod[j] = setosa;
            } else if (j == 1) {
                databuf->data[i].point.corrod[j] = versi_color;
            } else {
                databuf->data[i].point.corrod[j] = virginica;
            }
        }

        i++;
    }

    databuf->len = i;
    printf("read %zu lines\n\tsuccessfully loaded the data into mem\n\n", i);
    fclose(file);
    return i;
}

// int Label_to_ilabel(Labels labels,iLabels ilabs) {
//     //
//     if (labels.types!=ilabs.len) {
//         printf("Debug: incompatible 'labels' and 'ilabs': labels.types= %zu, ilabs.len= %zu",
//         labels.types, ilabs.len);
//         return -1;
//     }

size_t strlen(const char* string) {
    const char* ptr = string;
    while (*ptr++) ;

    return ptr-string;
}

Label iLabel_to_label(const int ilab, const iLabels ilabs, const Labels labels) {
    //

    int itmp = strlen("NULLlabel");        
    char* strptr = (char*) calloc(itmp, sizeof(char));
    strptr = "NULL Label";

    str label_str = {strptr,itmp};
    Label nulllabel =  (Label) label_str;

    if (labels.types!=ilabs.len) {
        printf("Debug: incompatible 'labels' and 'ilabs': labels.types= %zu, ilabs.len= %zu",
        labels.types, ilabs.len);

        return nulllabel;
    }
    for (size_t i=0;i<ilabs.len;i++) {
        if (ilabs.ilabels[i] == ilab) {
            return labels.label[i];
        }
    }
    return nulllabel;

}

// void dataset_to_LPoint2d_ilabeled(knndataset* dataset, LPoint2d_ilabeled* rt) {
//     //
// }

int main() {
    // data.vector = (Vec2*) calloc(knn_maxcount, sizeof(Vec2));

    // if (data.vector==NULL) {
    //     printf("error to malloc for store data in mem!|n");
    //     exit(-1);
    // }
    const int dimensions = 3;
    const int label_count = 1;
    knndataset dataset = {0};
    dataset.labels = (Labels){
        label_count,
        (Label*) calloc(label_count, sizeof(Label))
    };

    dataset.data = (PointNd_ilabeled*) calloc(knn_maxcount, sizeof(PointNd_ilabeled));
    // // init the dataset.data[i] ,which is PointNd_ilabeled
    // for (size_t i=0;i<dataset.len;i++) {
    //     dataset.data[i].point.corrod = (double*) calloc(3, sizeof(double));
    // }
    // load data

    //readcsv_2d("iris.csv", &data);
    readcsv_knndataset("assert/iris.csv", &dataset);
    // readcsv_2d("a.csv", &data);
    // printf("show the loaded data?(Y/n)");
    // char chr;
    // scanf("%c", &chr);

    // if (!(chr=='n'||chr=='N')) {
    //     puts("the readed data:\n");
    //     print_LVector2(&data, 4);
    // }

    // linear_2d_model model;
    
    // // calculate the k,b
    // calc_2d_linear_least_squares(&model, data, 1); 

    // puts("");
    // // show the model's info
    // show_linear_2d_model_info(model);

    // puts("result explanation:\n");
    // printf("the students' score = %.6lf * study_hours + %.6lf", model.para.k, model.para.b);

    str label_names[] = {
        (str) {"setosa", strlen("setosa")},
        (str) {"versi_color", strlen("versi_color")},
        (str) {"virginica", strlen("virginica")}
    };
    // create "Labels"
    Labels labels = {
        3,
        (Label*) calloc(3, sizeof(Label))
    };

    for (int i=0;i<3;i++) {
        labels.label[i] = (Label) label_names[i];
    }
    


    Uiconfig uiconf = {0};
    uiconf.font = GetFontDefault();
    // uiconf.bg_color = BEIGE;

    const iVec2 winsize = {1500, 1200};

    // if (GetMonitorCount() == 0) {
    //     printf("No display detected; skipping window mode.\n");
    //     return 0;
    // }

    InitWindow(winsize.x, winsize.y, "plot");
    SetTargetFPS(60);

    while(!WindowShouldClose()) {
        BeginDrawing();
        
        // DrawCircle(winsize.x/2, winsize.y/2, 100, RED);
        // WaitTime(5);

        ClearBackground(RAYWHITE);
        if (dataset.len == 0) {
            EndDrawing();
            continue;
        }

        LVector2 data;
        data.vector = (Vec2*) calloc(dataset.len, sizeof(Vec2));
        data.len = dataset.len;
        if (data.vector==NULL) {
            printf("Debug: cannot calloc enough memory for store the result\n");
            EndDrawing();
            continue;
        }
        // send data to data from dataset
        for (size_t i=0;i<data.len;i++) {
            data.vector[i] = (Vec2) {
                dataset.data[i].point.corrod[0],
                dataset.data[i].point.corrod[1]
            };
        }
        Rectangle plotarea = PlotScatter(data, (iVec2){10, 10}, (iVec2){1000,800}, "test data", "SETOSA", "VERSICOLOR",uiconf);
        // _PlotScatter(data, (iVec2){10,10}, (iVec2){800, 600}, uiconf);
        // add new point 
        Vector2 pos = GetMousePosition();
        if (CheckCollisionPointRec(pos, plotarea)) { // clicked in the plot area
            // expand the data
            data.len += 1;
            data.vector = (Vec2*) realloc(data.vector, sizeof(Vec2)*data.len);
            // add new point to it
            data.vector[data.len-1] = (Vec2) {pos.x, pos.y};
        }
        // show knn classify result

        LPoint2d_ilabeled rt = {0};
        rt.label_info.ilabel_counter = 1;
        int ilabels[3] = {0, };
        rt.label_info.ilabels = (iLabels) {1, ilabels};
        Point2d query = {pos.x, pos.y};
        LRpoint2d query_rt = _knn_classify(rt, 5, query);

        int ilab = knn_classify_ilabel(query_rt, rt.label_info);

        char msg[256];
        Label lab = iLabel_to_label(ilab, rt.label_info.ilabels, labels);
        sprintf(msg, "KNN classified as %s, label_index=%d", lab.string, ilab);

        // show on screen
        int msgtxt_width = MeasureText(msg, 20);
        DrawText(msg, (GetScreenWidth()-msgtxt_width)/2, 10+800+20, 20, GREEN);

        EndDrawing();
    }

    CloseWindow();
    
}
