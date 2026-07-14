#include "smath.h"
#include "plot.h"

#include "raylib.h"

#include <stdio.h>
#include <stdlib.h>

LVector2 data;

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

int main() {
    data.vector = (Vec2*) calloc(knn_maxcount, sizeof(Vec2));

    if (data.vector==NULL) {
        printf("error to malloc for store data in mem!|n");
        exit(-1);
    }
    // load data

    readcsv_2d("assert/student_dataset_10000_rows.csv", &data);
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

        PlotScatter(data, (iVec2){10, 10}, (iVec2){1000,800}, "test data", "X", "Y",uiconf);
        // _PlotScatter(data, (iVec2){10,10}, (iVec2){800, 600}, uiconf);
        
        EndDrawing();
    }

    CloseWindow();
    
}
