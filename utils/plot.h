#pragma once

#include "raylib.h"

#include "dataset.h"
#include "smath.h"

typedef struct {
    Font font;
    str theme;
    Color bg_color;
} Uiconfig;

Font getuifont();

void PlotScatter(const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf);

// void _PlotScatter(const LVector2 data, const iVec2 pos, const iVec2 size, Uiconfig uiconf);

void PlotScatter_with_2d_linear_model_pred(const linear_2d_model model, const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf);
