#include "util.h"

#include "smath.h"
#include "dataset.h"



LVector2 data;

const int maxcount = 1000;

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
    while(!feof(file) && i < maxcount) {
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