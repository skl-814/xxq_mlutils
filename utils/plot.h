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

// void _PlotScatter(const LVector2 data, const iVec2 pos, const iVec2 size, Uiconfig uiconf);