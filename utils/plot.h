#pragma once

#include "dataset.h"

#include "raylib.h"

typedef struct {
    Font font;
    str theme;
    Color bg_color;
} Uiconfig;

typedef struct {
    Color point_color;
    double size;
} Pointconfing;

Font getuifont();

Rectangle PlotScatter(const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf);
Rectangle PlotScatter_nocut(const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf);
Rectangle PlotScatter_nocut_with_color(const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf, Pointconfing pconf);
Rectangle PlotScatter_with_color(const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf, Pointconfing pconf);
// this function is commented, it draw the plot with only the gird and points
// void _PlotScatter(const LVector2 data, const iVec2 pos, const iVec2 size, Uiconfig uiconf);

void PlotScatter_with_2d_linear_model_pred(const linear_2d_model model, const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf);

// this ver is created by chatglm based on PlotScatter_nocut_with_color()
Rectangle PlotScatter_with_clusters(const Dataset ds, int col_x, int col_y, int col_label, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf, const Color* colors, int num_colors, const Point2d* clus, const int clus_count);


// heatmap

Color heatmap_value_to_color_gray(double val, double min, double max);
Color heatmap_value_to_color_red_green(double val, double min, double max);
Color heatmap_value_to_color_green_red(double val, double min, double max);

Rectangle PlotHeatmap(const vMatrix data, const double* xrange, const size_t xcount, const double* yrange, const size_t ycount,  
    const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, 
    Uiconfig uiconf,
    Color (*value_to_color)(double val, double min, double max));


Rectangle PlotHeatmap_text(const vMatrix data, const char* xmaxstr, const char* ymaxstr, const char* corner_numstr, const size_t xcount, const size_t ycount,  
    const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, 
    Uiconfig uiconf,
    Color (*value_to_color)(double val, double min, double max));