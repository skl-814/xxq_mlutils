#include "raylib.h"

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

// #include "darray.h"

int main() {
    double x[100];
    double y[100];

    for (size_t i=0;i<100;i++) {
        x[i] = 0.01*i;
        y[i] = 0;//sin(x[i]);
    }

    Vector2 winsize = {800,600};
    Rectangle plotarea = {10,10,700,500};
    Rectangle showarea = {0, 0, 50, 50};

    InitWindow(winsize.x, winsize.y, "plot");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);


        DrawRectangle(plotarea.x, plotarea.y, plotarea.width, plotarea.height, WHITE);
        DrawRectangleLinesEx(plotarea, 2, BLACK);
        showarea.x = GetMouseX() - showarea.width/2;
        showarea.y = GetMouseY() - showarea.height/2;
        // BeginScissorMode(showarea.x, showarea.y, showarea.width, showarea.height);
        double xmin = 0, xmax = 1;
        double ymin = -1, ymax = 1;

        double yzoom = (ymax-ymin) / plotarea.height;
        double xzoom = (xmax-xmin) / plotarea.width;

        for (size_t i=0;i<100;i++) {
            DrawCircle( (x[i]-xmin)*xzoom+plotarea.x, (y[i]-ymin)*yzoom+plotarea.y, 3, BLUE);
        }
        // EndScissorMode();

        EndDrawing();
    }
    CloseWindow();
    return 0;
}