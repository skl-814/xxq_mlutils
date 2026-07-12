#pragma once

#include "dataset.h"

#include "raylib.h"

typedef struct {
    Font font;
    str theme;
    Color bg_color;
} Uiconfig;

Font getuifont();

Rectangle PlotScatter(const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf);
Rectangle PlotScatter_nocut(const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf);
// this function is commented, it draw the plot with only the gird and points
// void _PlotScatter(const LVector2 data, const iVec2 pos, const iVec2 size, Uiconfig uiconf);

void PlotScatter_with_2d_linear_model_pred(const linear_2d_model model, const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf);