#include "matrix.h"
#include "plot.h"

#include "raylib.h"
#include "smath.h"

#include <stdlib.h>
#include <time.h>

int main() {

    vMatrix m;
    vMatrix_init(&m, (Mshape) {8,10});
    for (size_t i=0;i<m.shape.lines;i++) {
        for (size_t j=0;j<m.shape.rows;j++) {
            vMatrix_set(m, (Mposition) {i, j}, (double)(i+j));
            // vMatrix_set(m, (Mposition) {i, j}, (double)rand());
        }
    }
    print_vMatrix(m, 2);
    double xrange[8] = {0,1,2,3,4,5,6,7};
    double yrange[10] = {1,2,3,4,5,6,7,8,9,10};

    InitWindow(1000, 1000, "heatmap plot test - a");
    SetTargetFPS(60);
    Uiconfig uiconf = {
        GetFontDefault(),
        (str) {"none", 5},
        BLACK
    };

    while (!WindowShouldClose()) {

        BeginDrawing();
        ClearBackground(RAYWHITE);

        PlotHeatmap_text(m, "xmax", "ymax", "corner", 8, 10, 
            (iVec2) {10, 10}, (iVec2) {800, 800}, 
            "test data", "X", "Y", uiconf, heatmap_value_to_color_green_red);
        
        EndDrawing();
    }
    
}