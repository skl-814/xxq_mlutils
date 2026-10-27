#include "matrix.h"
#include "raylib.h"
#include "smath.h"
#include <float.h>
#include <stdio.h>
// #include "geometry.h"
// #include "matrix.h"
#include "plot.h"

#include "dataset.h"

/*
                    (centre)plot title
ytitle     ----------------------------------------
ymax       |      |       |       |       |       |
           |---------------------------------------
           |      |       |       |       |       |
           |---------------------------------------
           |      |       |       |       |       |
           |---------------------------------------
           |      |       |       |       |       |
           |---------------------------------------
           |      |       |       |       |       |
ymin/ xmin |---------------------------------------
                                                        xmax xtitle

*/

// void _PlotScatter(const LVector2 data, const iVec2 pos, const iVec2 size, Uiconfig uiconf) {
    
//     int width = size.x, height = size.y;
//     int ox = pos.x, oy = pos.y;
//     int rwidth = width;
//     int rheight = height;
//     // config
    
//     Color title_color = BLACK;
//     Color xtitle_color = BLACK;
//     Color ytitle_color = BLACK;
//     Color point_color = BLUE;
//     Color num_color = RED;

//     float numfontsize = 14.0;

//     if (uiconf.font.glyphs==NULL) { // no font specified,using default font
//         uiconf.font = GetFontDefault();
//     }
//     Vector2 textsize;

//     // prepare to transfer the data points. (get range of data) and for drawinf the corner (ymin / xmin), and the xmax,ymax of axis
//     Vec2 xr,yr;
//     getmaxmin_LVector2(data, &xr, &yr);

//     double xmin = xr.x, xmax = xr.y;
//     double ymin = yr.x, ymax = yr.y;

//     // char xminstr[8], xmaxstr[8], yminstr[8], ymaxstr[8];
//     // sprintf(xminstr, "%.2lf",xmin);
//     // sprintf(xmaxstr, "%.2lf",xmax);
//     // sprintf(yminstr, "%.2lf",ymin);
//     // sprintf(ymaxstr, "%.2lf",ymax);
//     char corner_numstr[16];
//     sprintf(corner_numstr, "%.2lf / %.2lf", ymin, xmin);

//     textsize = MeasureTextEx(uiconf.font, corner_numstr, numfontsize, 1.0);
//     DrawTextEx(uiconf.font, corner_numstr, (Vector2){ox, oy+rheight+textsize.y}, numfontsize, 1.0, num_color);
//     ox += textsize.x;
//     rwidth -= textsize.x;

//     // draw X-axis line
//     DrawLine(ox ,oy+rheight, ox+rwidth, oy+rheight, BLACK);
//     // draw Y-axis line
//     DrawLine(ox, oy, ox, oy+rheight, BLACK);
//     Vec2 margin = {5, 5};

//     // draw lines to divide margin
    
//     for (int i=0;i<margin.y;i++) {
//         DrawLine(ox, (int)(oy+ i *rheight/margin.y), ox+rwidth, (int)(oy+ i *rheight/margin.y), LIGHTGRAY);
//     }
//     // draw rows to divide margin
//     for (int i=1;i<margin.x+1;i++) {
//         DrawLine((int)(ox+ i *rwidth/margin.x), oy, (int)(ox+ i *rwidth/margin.x), oy+rheight, LIGHTGRAY);
//     }
    
//     // draw data points
//     double xzoom = rwidth / (xmax - xmin);
//     double yzoom = rheight / (ymax - ymin);
//     Vec2 point;
//     for (size_t i=0;i<data.len;i++) {
//         point = data.vector[i];
//         point.x -= xmin;
//         point.x *= xzoom;
//         point.y -= ymin;
//         point.y *= yzoom;
//         DrawCircle(ox+ point.x, oy+rheight- point.y, 2, point_color);
//     }
// }

Font getuifont() {
    char path[] = "C:\\Windows\\Fonts\\times.ttf";

    if (FileExists(path)) {
        Font font = LoadFont(path);
        return font;
    }
    return GetFontDefault();
}

Rectangle PlotScatter_nocut(const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf) {
    
    int width = size.x, height = size.y;
    int ox = pos.x, oy = pos.y;
    int rwidth = width;
    int rheight = height;
    // config
    
    Color title_color = BLACK;
    Color xtitle_color = BLACK;
    Color ytitle_color = BLACK;
    Color point_color = BLUE;
    Color num_color = RED;

    float numfontsize = 20.0;

    // draw title
    if (uiconf.font.glyphs==NULL) { // no font specified,using default font
        uiconf.font = GetFontDefault();
    }
    Vector2 textsize;
    textsize = MeasureTextEx(uiconf.font, title, 20, 1.0);
    int posx = (int)(width-textsize.x) / 2;
    DrawTextEx(uiconf.font, title, (Vector2){pos.x + posx, pos.y}, 20, 1.0, title_color);
    
    oy += textsize.y;
    rheight -= textsize.y;

    // prepare to transfer the data points. (get range of data) and for drawing the corner (ymin / xmin), and the xmax,ymax of axis
    Vec2 xr,yr;
    getmaxmin_LVector2(data, &xr, &yr);

    double xmin = xr.x, xmax = xr.y;
    double ymin = yr.x, ymax = yr.y;

    double xrange = xmax - 0.0;
    double yrange = ymax - 0.0;
    // process if the range of x or y is too small
    if (xrange < 1e-6) {
        xmin -= 1.0;
        xmax -= 1.0;
        xr.x = xmin, xr.y = xmax;
    }
    if (yrange < 1e-6) {
        ymin -= 1.0;
        ymax += 1.0;
    }
    // // reserve for space,avoid the point showed on the edge of points' area
    // xmin -= xrange * 0.05;
    // xmax += xrange * 0.05;
    // ymin -= yrange * 0.05;
    // ymax += yrange * 0.05;

    // char xminstr[8], yminstr[8];
    // sprintf(xminstr, "%.2lf",xmin);
    // sprintf(yminstr, "%.2lf",ymin);
    Vector2 numstr_txtsize;

    // draw the corner (ymin / xmin)
    char xmaxstr[8], ymaxstr[8];        
    sprintf(xmaxstr, "%.2lf",xmax);
    sprintf(ymaxstr, "%.2lf",ymax);
    // char corner_numstr[16];
    // sprintf(corner_numstr, "%.2lf / %.2lf", ymin, xmin);
    char corner_numstr[] = "O";

    textsize = MeasureTextEx(uiconf.font, corner_numstr, numfontsize, 1.0);
    DrawTextEx(uiconf.font, corner_numstr, (Vector2){ox, pos.y+rheight}, numfontsize, 1.0, num_color);
    ox += textsize.x;


    // draw ymax value    
    numstr_txtsize = MeasureTextEx(uiconf.font, ymaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, ymaxstr, (Vector2){pos.x, oy+textsize.y+2}, numfontsize, 1.0, num_color); // using `oy+textsize.y+2` instead of `oy+textsize.y` for prettier
    rwidth -= maxlf(textsize.x, numstr_txtsize.x); // compare the width of corner ymin/xmin with ymax
    
    // draw y title
    textsize = MeasureTextEx(uiconf.font, ytitle, 20, 1.0);
    DrawTextEx(uiconf.font, ytitle, (Vector2){pos.x, oy}, 20, 1.0, ytitle_color);

    oy += textsize.y;
    rheight -= textsize.y;
     
    // draw x title
    textsize = MeasureTextEx(uiconf.font, xtitle, 20, 1.0);
    DrawTextEx(uiconf.font, xtitle, (Vector2){pos.x+width - textsize.x, pos.y+rheight + textsize.y}, 20, 1.0, xtitle_color);

    rwidth -= textsize.x;

    // draw xmax
    numstr_txtsize = MeasureTextEx(uiconf.font, xmaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, xmaxstr, (Vector2){(pos.x+width - textsize.x) - numstr_txtsize.x-10, pos.y+rheight + textsize.y}, numfontsize, 1.0, num_color);

    rheight -= maxlf(textsize.y, numstr_txtsize.y);

    // fill the area of points
    if (uiconf.bg_color.a==0&&uiconf.bg_color.b==0&&uiconf.bg_color.g==0&uiconf.bg_color.r==0) { // seems that the bg_color not given
        uiconf.bg_color = RAYWHITE;
    }

    // reject to draw if the are is too small
    if (rwidth <= 0 || rheight <= 0) {
        printf("Error: UNENOUGH PLOT AREA SIZE\n");
        printf("Debug: rwidth=%d, rheight=%d", rwidth, rheight);
        return (Rectangle) {0};
    }

    DrawRectangle(ox, oy, rwidth, rheight, uiconf.bg_color);

    // draw X-axis line
    DrawLine(ox ,oy+rheight, ox+rwidth, oy+rheight, BLACK);
    // draw Y-axis line
    DrawLine(ox, oy, ox, oy+rheight, BLACK);
    Vec2 margin = {5, 5};

    // draw lines to divide margin
    
    for (int i=0;i<margin.y;i++) {
        DrawLine(ox, (int)(oy+ i *rheight/margin.y), ox+rwidth, (int)(oy+ i *rheight/margin.y), LIGHTGRAY);
    }
    // draw rows to divide margin
    for (int i=1;i<margin.x+1;i++) {
        DrawLine((int)(ox+ i *rwidth/margin.x), oy, (int)(ox+ i *rwidth/margin.x), oy+rheight, LIGHTGRAY);
    }
    
    // draw data points
    if (fabs(xmax-xmin)< 1e-6) xmax = xmin + 1.0;
    if (fabs(ymax-ymin)< 1e-6) ymax = ymin + 1.0;

    double xzoom = rwidth / (xmax - 0.0);
    double yzoom = rheight / (ymax - 0.0);
    Vec2 point;
    for (size_t i=0;i<data.len;i++) {
        point = data.vector[i];
        point.x *= xzoom;
        point.y *= yzoom;
        DrawCircle(ox+ point.x, oy+rheight- point.y, 2, point_color);
    }

    return (Rectangle) {ox, oy, rwidth, rheight};
}

Rectangle PlotScatter_nocut_with_color(const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf, Pointconfing pconf) {
    
    int width = size.x, height = size.y;
    int ox = pos.x, oy = pos.y;
    int rwidth = width;
    int rheight = height;
    // config
    
    Color title_color = BLACK;
    Color xtitle_color = BLACK;
    Color ytitle_color = BLACK;
    Color point_color = pconf.point_color;
    Color num_color = RED;

    float numfontsize = 20.0;

    // draw title
    if (uiconf.font.glyphs==NULL) { // no font specified,using default font
        uiconf.font = GetFontDefault();
    }
    Vector2 textsize;
    textsize = MeasureTextEx(uiconf.font, title, 20, 1.0);
    int posx = (int)(width-textsize.x) / 2;
    DrawTextEx(uiconf.font, title, (Vector2){pos.x + posx, pos.y}, 20, 1.0, title_color);
    
    oy += textsize.y;
    rheight -= textsize.y;

    // prepare to transfer the data points. (get range of data) and for drawing the corner (ymin / xmin), and the xmax,ymax of axis
    Vec2 xr,yr;
    getmaxmin_LVector2(data, &xr, &yr);

    double xmin = xr.x, xmax = xr.y;
    double ymin = yr.x, ymax = yr.y;

    double xrange = xmax - 0.0;
    double yrange = ymax - 0.0;
    // process if the range of x or y is too small
    if (xrange < 1e-6) {
        xmin -= 1.0;
        xmax -= 1.0;
        xr.x = xmin, xr.y = xmax;
    }
    if (yrange < 1e-6) {
        ymin -= 1.0;
        ymax += 1.0;
    }
    // // reserve for space,avoid the point showed on the edge of points' area
    // xmin -= xrange * 0.05;
    // xmax += xrange * 0.05;
    // ymin -= yrange * 0.05;
    // ymax += yrange * 0.05;

    // char xminstr[8], yminstr[8];
    // sprintf(xminstr, "%.2lf",xmin);
    // sprintf(yminstr, "%.2lf",ymin);
    Vector2 numstr_txtsize;

    // draw the corner (ymin / xmin)
    char xmaxstr[8], ymaxstr[8];        
    sprintf(xmaxstr, "%.2lf",xmax);
    sprintf(ymaxstr, "%.2lf",ymax);
    // char corner_numstr[16];
    // sprintf(corner_numstr, "%.2lf / %.2lf", ymin, xmin);
    char corner_numstr[] = "O";

    textsize = MeasureTextEx(uiconf.font, corner_numstr, numfontsize, 1.0);
    DrawTextEx(uiconf.font, corner_numstr, (Vector2){ox, pos.y+rheight}, numfontsize, 1.0, num_color);
    ox += textsize.x;


    // draw ymax value    
    numstr_txtsize = MeasureTextEx(uiconf.font, ymaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, ymaxstr, (Vector2){pos.x, oy+textsize.y+2}, numfontsize, 1.0, num_color); // using `oy+textsize.y+2` instead of `oy+textsize.y` for prettier
    rwidth -= maxlf(textsize.x, numstr_txtsize.x); // compare the width of corner ymin/xmin with ymax
    
    // draw y title
    textsize = MeasureTextEx(uiconf.font, ytitle, 20, 1.0);
    DrawTextEx(uiconf.font, ytitle, (Vector2){pos.x, oy}, 20, 1.0, ytitle_color);

    oy += textsize.y;
    rheight -= textsize.y;
     
    // draw x title
    textsize = MeasureTextEx(uiconf.font, xtitle, 20, 1.0);
    DrawTextEx(uiconf.font, xtitle, (Vector2){pos.x+width - textsize.x, pos.y+rheight + textsize.y}, 20, 1.0, xtitle_color);

    rwidth -= textsize.x;

    // draw xmax
    numstr_txtsize = MeasureTextEx(uiconf.font, xmaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, xmaxstr, (Vector2){(pos.x+width - textsize.x) - numstr_txtsize.x-10, pos.y+rheight + textsize.y}, numfontsize, 1.0, num_color);

    rheight -= maxlf(textsize.y, numstr_txtsize.y);

    // fill the area of points
    if (uiconf.bg_color.a==0&&uiconf.bg_color.b==0&&uiconf.bg_color.g==0&uiconf.bg_color.r==0) { // seems that the bg_color not given
        uiconf.bg_color = RAYWHITE;
    }

    // reject to draw if the are is too small
    if (rwidth <= 0 || rheight <= 0) {
        printf("Error: UNENOUGH PLOT AREA SIZE\n");
        printf("Debug: rwidth=%d, rheight=%d", rwidth, rheight);
        return (Rectangle) {0};
    }

    DrawRectangle(ox, oy, rwidth, rheight, uiconf.bg_color);

    // draw X-axis line
    DrawLine(ox ,oy+rheight, ox+rwidth, oy+rheight, BLACK);
    // draw Y-axis line
    DrawLine(ox, oy, ox, oy+rheight, BLACK);
    Vec2 margin = {5, 5};

    // draw lines to divide margin
    
    for (int i=0;i<margin.y;i++) {
        DrawLine(ox, (int)(oy+ i *rheight/margin.y), ox+rwidth, (int)(oy+ i *rheight/margin.y), LIGHTGRAY);
    }
    // draw rows to divide margin
    for (int i=1;i<margin.x+1;i++) {
        DrawLine((int)(ox+ i *rwidth/margin.x), oy, (int)(ox+ i *rwidth/margin.x), oy+rheight, LIGHTGRAY);
    }
    
    // draw data points
    if (fabs(xmax-xmin)< 1e-6) xmax = xmin + 1.0;
    if (fabs(ymax-ymin)< 1e-6) ymax = ymin + 1.0;

    double xzoom = rwidth / (xmax - 0.0);
    double yzoom = rheight / (ymax - 0.0);
    Vec2 point;
    for (size_t i=0;i<data.len;i++) {
        point = data.vector[i];
        point.x *= xzoom;
        point.y *= yzoom;
        DrawCircle(ox+ point.x, oy+rheight- point.y, pconf.size, point_color);
    }

    return (Rectangle) {ox, oy, rwidth, rheight};
}

Rectangle PlotScatter(const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf) {
    
    int width = size.x, height = size.y;
    int ox = pos.x, oy = pos.y;
    int rwidth = width;
    int rheight = height;
    // config
    
    Color title_color = BLACK;
    Color xtitle_color = BLACK;
    Color ytitle_color = BLACK;
    Color point_color = BLUE;
    Color num_color = RED;

    float numfontsize = 20.0;

    // draw title
    if (uiconf.font.glyphs==NULL) { // no font specified,using default font
        uiconf.font = GetFontDefault();
    }
    Vector2 textsize;
    textsize = MeasureTextEx(uiconf.font, title, 20, 1.0);
    int posx = (int)(width-textsize.x) / 2;
    DrawTextEx(uiconf.font, title, (Vector2){pos.x + posx, pos.y}, 20, 1.0, title_color);
    
    oy += textsize.y;
    rheight -= textsize.y;

    // prepare to transfer the data points. (get range of data) and for drawing the corner (ymin / xmin), and the xmax,ymax of axis
    Vec2 xr,yr;
    getmaxmin_LVector2(data, &xr, &yr);

    double xmin = xr.x, xmax = xr.y;
    double ymin = yr.x, ymax = yr.y;

    double xrange = xmax - xmin;
    double yrange = ymax - ymin;
    // process if the range of x or y is too small
    if (xrange < 1e-6) {
        xmin -= 1.0;
        xmax -= 1.0;
        xr.x = xmin, xr.y = xmax;
    }
    if (yrange < 1e-6) {
        ymin -= 1.0;
        ymax += 1.0;
    }
    // reserve for space,avoid the point showed on the edge of points' area
    xmin -= xrange * 0.05;
    xmax += xrange * 0.05;
    ymin -= yrange * 0.05;
    ymax += yrange * 0.05;

    // char xminstr[8], yminstr[8];
    // sprintf(xminstr, "%.2lf",xmin);
    // sprintf(yminstr, "%.2lf",ymin);
    Vector2 numstr_txtsize;

    // draw the corner (ymin / xmin)
    char xmaxstr[8], ymaxstr[8];        
    sprintf(xmaxstr, "%.2lf",xmax);
    sprintf(ymaxstr, "%.2lf",ymax);
    char corner_numstr[16];
    sprintf(corner_numstr, "%.2lf / %.2lf", ymin, xmin);

    textsize = MeasureTextEx(uiconf.font, corner_numstr, numfontsize, 1.0);
    DrawTextEx(uiconf.font, corner_numstr, (Vector2){ox, pos.y+rheight}, numfontsize, 1.0, num_color);
    ox += textsize.x;


    // draw ymax value    
    numstr_txtsize = MeasureTextEx(uiconf.font, ymaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, ymaxstr, (Vector2){pos.x, oy+textsize.y+2}, numfontsize, 1.0, num_color); // using `oy+textsize.y+2` instead of `oy+textsize.y` for prettier
    rwidth -= maxlf(textsize.x, numstr_txtsize.x); // compare the width of corner ymin/xmin with ymax
    
    // draw y title
    textsize = MeasureTextEx(uiconf.font, ytitle, 20, 1.0);
    DrawTextEx(uiconf.font, ytitle, (Vector2){pos.x, oy}, 20, 1.0, ytitle_color);

    oy += textsize.y;
    rheight -= textsize.y;
     
    // draw x title
    textsize = MeasureTextEx(uiconf.font, xtitle, 20, 1.0);
    DrawTextEx(uiconf.font, xtitle, (Vector2){pos.x+width - textsize.x, pos.y+rheight + textsize.y}, 20, 1.0, xtitle_color);

    rwidth -= textsize.x;

    // draw xmax
    numstr_txtsize = MeasureTextEx(uiconf.font, xmaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, xmaxstr, (Vector2){(pos.x+width - textsize.x) - numstr_txtsize.x-10, pos.y+rheight + textsize.y}, numfontsize, 1.0, num_color);

    rheight -= maxlf(textsize.y, numstr_txtsize.y);

    // fill the area of points
    if (uiconf.bg_color.a==0&&uiconf.bg_color.b==0&&uiconf.bg_color.g==0&uiconf.bg_color.r==0) { // seems that the bg_color not given
        uiconf.bg_color = RAYWHITE;
    }

    // reject to draw if the are is too small
    if (rwidth <= 0 || rheight <= 0) {
        printf("Error: UNENOUGH PLOT AREA SIZE\n");
        printf("Debug: rwidth=%d, rheight=%d", rwidth, rheight);
        return (Rectangle) {0};
    }

    DrawRectangle(ox, oy, rwidth, rheight, uiconf.bg_color);

    // draw X-axis line
    DrawLine(ox ,oy+rheight, ox+rwidth, oy+rheight, BLACK);
    // draw Y-axis line
    DrawLine(ox, oy, ox, oy+rheight, BLACK);
    Vec2 margin = {5, 5};

    // draw lines to divide margin
    
    for (int i=0;i<margin.y;i++) {
        DrawLine(ox, (int)(oy+ i *rheight/margin.y), ox+rwidth, (int)(oy+ i *rheight/margin.y), LIGHTGRAY);
    }
    // draw rows to divide margin
    for (int i=1;i<margin.x+1;i++) {
        DrawLine((int)(ox+ i *rwidth/margin.x), oy, (int)(ox+ i *rwidth/margin.x), oy+rheight, LIGHTGRAY);
    }
    
    // draw data points
    if (fabs(xmax-xmin)< 1e-6) xmax = xmin + 1.0;
    if (fabs(ymax-ymin)< 1e-6) ymax = ymin + 1.0;

    double xzoom = rwidth / (xmax - xmin);
    double yzoom = rheight / (ymax - ymin);
    Vec2 point;
    for (size_t i=0;i<data.len;i++) {
        point = data.vector[i];
        point.x -= xmin;
        point.x *= xzoom;
        point.y -= ymin;
        point.y *= yzoom;
        DrawCircle(ox+ point.x, oy+rheight- point.y, 2, point_color);
    }

    return (Rectangle) {ox, oy, rwidth, rheight};
}

Rectangle PlotScatter_text(const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf) {
    
    int width = size.x, height = size.y;
    int ox = pos.x, oy = pos.y;
    int rwidth = width;
    int rheight = height;
    // config
    
    Color title_color = BLACK;
    Color xtitle_color = BLACK;
    Color ytitle_color = BLACK;
    Color point_color = BLUE;
    Color num_color = RED;

    float numfontsize = 20.0;

    // draw title
    if (uiconf.font.glyphs==NULL) { // no font specified,using default font
        uiconf.font = GetFontDefault();
    }
    Vector2 textsize;
    textsize = MeasureTextEx(uiconf.font, title, 20, 1.0);
    int posx = (int)(width-textsize.x) / 2;
    DrawTextEx(uiconf.font, title, (Vector2){pos.x + posx, pos.y}, 20, 1.0, title_color);
    
    oy += textsize.y;
    rheight -= textsize.y;

    // prepare to transfer the data points. (get range of data) and for drawing the corner (ymin / xmin), and the xmax,ymax of axis
    Vec2 xr,yr;
    getmaxmin_LVector2(data, &xr, &yr);

    double xmin = xr.x, xmax = xr.y;
    double ymin = yr.x, ymax = yr.y;

    double xrange = xmax - xmin;
    double yrange = ymax - ymin;
    // process if the range of x or y is too small
    if (xrange < 1e-6) {
        xmin -= 1.0;
        xmax -= 1.0;
        xr.x = xmin, xr.y = xmax;
    }
    if (yrange < 1e-6) {
        ymin -= 1.0;
        ymax += 1.0;
    }
    // reserve for space,avoid the point showed on the edge of points' area
    xmin -= xrange * 0.05;
    xmax += xrange * 0.05;
    ymin -= yrange * 0.05;
    ymax += yrange * 0.05;

    // char xminstr[8], yminstr[8];
    // sprintf(xminstr, "%.2lf",xmin);
    // sprintf(yminstr, "%.2lf",ymin);
    Vector2 numstr_txtsize;

    // draw the corner (ymin / xmin)
    char xmaxstr[8], ymaxstr[8];        
    sprintf(xmaxstr, "%.2lf",xmax);
    sprintf(ymaxstr, "%.2lf",ymax);
    char corner_numstr[16];
    sprintf(corner_numstr, "%.2lf / %.2lf", ymin, xmin);

    textsize = MeasureTextEx(uiconf.font, corner_numstr, numfontsize, 1.0);
    DrawTextEx(uiconf.font, corner_numstr, (Vector2){ox, pos.y+rheight}, numfontsize, 1.0, num_color);
    ox += textsize.x;


    // draw ymax value    
    numstr_txtsize = MeasureTextEx(uiconf.font, ymaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, ymaxstr, (Vector2){pos.x, oy+textsize.y+2}, numfontsize, 1.0, num_color); // using `oy+textsize.y+2` instead of `oy+textsize.y` for prettier
    rwidth -= maxlf(textsize.x, numstr_txtsize.x); // compare the width of corner ymin/xmin with ymax
    
    // draw y title
    textsize = MeasureTextEx(uiconf.font, ytitle, 20, 1.0);
    DrawTextEx(uiconf.font, ytitle, (Vector2){pos.x, oy}, 20, 1.0, ytitle_color);

    oy += textsize.y;
    rheight -= textsize.y;
     
    // draw x title
    textsize = MeasureTextEx(uiconf.font, xtitle, 20, 1.0);
    DrawTextEx(uiconf.font, xtitle, (Vector2){pos.x+width - textsize.x, pos.y+rheight + textsize.y}, 20, 1.0, xtitle_color);

    rwidth -= textsize.x;

    // draw xmax
    numstr_txtsize = MeasureTextEx(uiconf.font, xmaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, xmaxstr, (Vector2){(pos.x+width - textsize.x) - numstr_txtsize.x-10, pos.y+rheight + textsize.y}, numfontsize, 1.0, num_color);

    rheight -= maxlf(textsize.y, numstr_txtsize.y);

    // fill the area of points
    if (uiconf.bg_color.a==0&&uiconf.bg_color.b==0&&uiconf.bg_color.g==0&uiconf.bg_color.r==0) { // seems that the bg_color not given
        uiconf.bg_color = RAYWHITE;
    }

    // reject to draw if the are is too small
    if (rwidth <= 0 || rheight <= 0) {
        printf("Error: UNENOUGH PLOT AREA SIZE\n");
        printf("Debug: rwidth=%d, rheight=%d", rwidth, rheight);
        return (Rectangle) {0};
    }

    DrawRectangle(ox, oy, rwidth, rheight, uiconf.bg_color);

    // draw X-axis line
    DrawLine(ox ,oy+rheight, ox+rwidth, oy+rheight, BLACK);
    // draw Y-axis line
    DrawLine(ox, oy, ox, oy+rheight, BLACK);
    Vec2 margin = {5, 5};

    // draw lines to divide margin
    
    for (int i=0;i<margin.y;i++) {
        DrawLine(ox, (int)(oy+ i *rheight/margin.y), ox+rwidth, (int)(oy+ i *rheight/margin.y), LIGHTGRAY);
    }
    // draw rows to divide margin
    for (int i=1;i<margin.x+1;i++) {
        DrawLine((int)(ox+ i *rwidth/margin.x), oy, (int)(ox+ i *rwidth/margin.x), oy+rheight, LIGHTGRAY);
    }
    
    // draw data points
    if (fabs(xmax-xmin)< 1e-6) xmax = xmin + 1.0;
    if (fabs(ymax-ymin)< 1e-6) ymax = ymin + 1.0;

    double xzoom = rwidth / (xmax - xmin);
    double yzoom = rheight / (ymax - ymin);
    Vec2 point;
    for (size_t i=0;i<data.len;i++) {
        point = data.vector[i];
        point.x -= xmin;
        point.x *= xzoom;
        point.y -= ymin;
        point.y *= yzoom;
        DrawCircle(ox+ point.x, oy+rheight- point.y, 2, point_color);
    }

    return (Rectangle) {ox, oy, rwidth, rheight};
}

bool is_empty_color(Color color) {
    if (color.a==0&&color.b==0&&color.g==0&&color.r==0) {
        return 1;
    }
    return 0;
}

Rectangle PlotScatter_with_color(const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf, Pointconfing pconf) {
    
    int width = size.x, height = size.y;
    int ox = pos.x, oy = pos.y;
    int rwidth = width;
    int rheight = height;
    // config
    
    Color title_color = BLACK;
    Color xtitle_color = BLACK;
    Color ytitle_color = BLACK;
    Color point_color = pconf.point_color;
    Color num_color = RED;

    float numfontsize = 20.0;

    // draw title
    if (uiconf.font.glyphs==NULL) { // no font specified,using default font
        uiconf.font = GetFontDefault();
    }
    Vector2 textsize;
    textsize = MeasureTextEx(uiconf.font, title, 20, 1.0);
    int posx = (int)(width-textsize.x) / 2;
    DrawTextEx(uiconf.font, title, (Vector2){pos.x + posx, pos.y}, 20, 1.0, title_color);
    
    oy += textsize.y;
    rheight -= textsize.y;

    // prepare to transfer the data points. (get range of data) and for drawing the corner (ymin / xmin), and the xmax,ymax of axis
    Vec2 xr,yr;
    getmaxmin_LVector2(data, &xr, &yr);

    double xmin = xr.x, xmax = xr.y;
    double ymin = yr.x, ymax = yr.y;

    double xrange = xmax - 0.0;
    double yrange = ymax - 0.0;
    // process if the range of x or y is too small
    if (xrange < 1e-6) {
        xmin -= 1.0;
        xmax -= 1.0;
        xr.x = xmin, xr.y = xmax;
    }
    if (yrange < 1e-6) {
        ymin -= 1.0;
        ymax += 1.0;
    }
    // // reserve for space,avoid the point showed on the edge of points' area
    // xmin -= xrange * 0.05;
    // xmax += xrange * 0.05;
    // ymin -= yrange * 0.05;
    // ymax += yrange * 0.05;

    // char xminstr[8], yminstr[8];
    // sprintf(xminstr, "%.2lf",xmin);
    // sprintf(yminstr, "%.2lf",ymin);
    Vector2 numstr_txtsize;

    // draw the corner (ymin / xmin)
    char xmaxstr[8], ymaxstr[8];        
    sprintf(xmaxstr, "%.2lf",xmax);
    sprintf(ymaxstr, "%.2lf",ymax);
    // char corner_numstr[16];
    // sprintf(corner_numstr, "%.2lf / %.2lf", ymin, xmin);
    char corner_numstr[] = "O";

    textsize = MeasureTextEx(uiconf.font, corner_numstr, numfontsize, 1.0);
    DrawTextEx(uiconf.font, corner_numstr, (Vector2){ox, pos.y+rheight}, numfontsize, 1.0, num_color);
    ox += textsize.x;


    // draw ymax value    
    numstr_txtsize = MeasureTextEx(uiconf.font, ymaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, ymaxstr, (Vector2){pos.x, oy+textsize.y+2}, numfontsize, 1.0, num_color); // using `oy+textsize.y+2` instead of `oy+textsize.y` for prettier
    rwidth -= maxlf(textsize.x, numstr_txtsize.x); // compare the width of corner ymin/xmin with ymax
    
    // draw y title
    textsize = MeasureTextEx(uiconf.font, ytitle, 20, 1.0);
    DrawTextEx(uiconf.font, ytitle, (Vector2){pos.x, oy}, 20, 1.0, ytitle_color);

    oy += textsize.y;
    rheight -= textsize.y;
     
    // draw x title
    textsize = MeasureTextEx(uiconf.font, xtitle, 20, 1.0);
    DrawTextEx(uiconf.font, xtitle, (Vector2){pos.x+width - textsize.x, pos.y+rheight + textsize.y}, 20, 1.0, xtitle_color);

    rwidth -= textsize.x;

    // draw xmax
    numstr_txtsize = MeasureTextEx(uiconf.font, xmaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, xmaxstr, (Vector2){(pos.x+width - textsize.x) - numstr_txtsize.x-10, pos.y+rheight + textsize.y}, numfontsize, 1.0, num_color);

    rheight -= maxlf(textsize.y, numstr_txtsize.y);

    // fill the area of points
    if (uiconf.bg_color.a==0&&uiconf.bg_color.b==0&&uiconf.bg_color.g==0&uiconf.bg_color.r==0) { // seems that the bg_color not given
        uiconf.bg_color = RAYWHITE;
    }

    // reject to draw if the are is too small
    if (rwidth <= 0 || rheight <= 0) {
        printf("Error: UNENOUGH PLOT AREA SIZE\n");
        printf("Debug: rwidth=%d, rheight=%d", rwidth, rheight);
        return (Rectangle) {0};
    }

    DrawRectangle(ox, oy, rwidth, rheight, uiconf.bg_color);

    // draw X-axis line
    DrawLine(ox ,oy+rheight, ox+rwidth, oy+rheight, BLACK);
    // draw Y-axis line
    DrawLine(ox, oy, ox, oy+rheight, BLACK);
    Vec2 margin = {5, 5};

    // draw lines to divide margin
    
    for (int i=0;i<margin.y;i++) {
        DrawLine(ox, (int)(oy+ i *rheight/margin.y), ox+rwidth, (int)(oy+ i *rheight/margin.y), LIGHTGRAY);
    }
    // draw rows to divide margin
    for (int i=1;i<margin.x+1;i++) {
        DrawLine((int)(ox+ i *rwidth/margin.x), oy, (int)(ox+ i *rwidth/margin.x), oy+rheight, LIGHTGRAY);
    }
    
    // draw data points
    if (fabs(xmax-xmin)< 1e-6) xmax = xmin + 1.0;
    if (fabs(ymax-ymin)< 1e-6) ymax = ymin + 1.0;

    double xzoom = rwidth / (xmax - 0.0);
    double yzoom = rheight / (ymax - 0.0);
    Vec2 point;
    for (size_t i=0;i<data.len;i++) {
        point = data.vector[i];
        point.x *= xzoom;
        point.y *= yzoom;
        DrawCircle(ox+ point.x, oy+rheight- point.y, pconf.size, point_color);
    }

    return (Rectangle) {ox, oy, rwidth, rheight};
}


void PlotScatter_with_2d_linear_model_pred(const linear_2d_model model, const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf) {
    
    int width = size.x, height = size.y;
    int ox = pos.x, oy = pos.y;
    int rwidth = width;
    int rheight = height;
    // config
    
    Color title_color = BLACK;
    Color xtitle_color = BLACK;
    Color ytitle_color = BLACK;
    Color point_color = BLUE;
    Color num_color = RED;
    Color model_pred_line_color = GREEN;

    float numfontsize = 20.0;

    // draw title
    if (uiconf.font.glyphs==NULL) { // no font specified,using default font
        uiconf.font = GetFontDefault();
    }
    Vector2 textsize;
    textsize = MeasureTextEx(uiconf.font, title, 20, 1.0);
    int posx = (int)(width-textsize.x) / 2;
    DrawTextEx(uiconf.font, title, (Vector2){pos.x + posx, pos.y}, 20, 1.0, title_color);
    
    oy += textsize.y;

    // prepare to transfer the data points. (get range of data) and for drawing the corner (ymin / xmin), and the xmax,ymax of axis
    Vec2 xr,yr;
    getmaxmin_LVector2(data, &xr, &yr);

    double xmin = xr.x, xmax = xr.y;
    double ymin = yr.x, ymax = yr.y;

    // char xminstr[8], yminstr[8];
    // sprintf(xminstr, "%.2lf",xmin);
    // sprintf(yminstr, "%.2lf",ymin);
    Vector2 numstr_txtsize;

    // draw the corner (ymin / xmin)
    char xmaxstr[8], ymaxstr[8];        
    sprintf(xmaxstr, "%.2lf",xmax);

    sprintf(ymaxstr, "%.2lf",ymax);
    char corner_numstr[16];
    sprintf(corner_numstr, "%.2lf / %.2lf", ymin, xmin);

    textsize = MeasureTextEx(uiconf.font, corner_numstr, numfontsize, 1.0);
    DrawTextEx(uiconf.font, corner_numstr, (Vector2){ox, oy+rheight+textsize.y}, numfontsize, 1.0, num_color);
    ox += textsize.x;


    // draw ymax value    
    numstr_txtsize = MeasureTextEx(uiconf.font, ymaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, ymaxstr, (Vector2){pos.x, oy+textsize.y+2}, numfontsize, 1.0, num_color); // using `oy+textsize.y+2` instead of `oy+textsize.y` for prettier
    rwidth -= maxlf(textsize.x, numstr_txtsize.x); // compare the width of corner ymin/xmin with ymax
    
    // draw y title
    textsize = MeasureTextEx(uiconf.font, ytitle, 20, 1.0);
    DrawTextEx(uiconf.font, ytitle, (Vector2){pos.x, oy}, 20, 1.0, ytitle_color);

    oy += textsize.y;
     
    // draw x title
    textsize = MeasureTextEx(uiconf.font, xtitle, 20, 1.0);
    DrawTextEx(uiconf.font, xtitle, (Vector2){pos.x+width - textsize.x, pos.y+rheight + textsize.y}, 20, 1.0, xtitle_color);

    rwidth -= textsize.x;

    // draw xmax
    numstr_txtsize = MeasureTextEx(uiconf.font, xmaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, xmaxstr, (Vector2){(pos.x+width - textsize.x) - numstr_txtsize.x-10, pos.y+rheight + textsize.y}, numfontsize, 1.0, num_color);

    rheight -= maxlf(textsize.y, numstr_txtsize.y);

    // fill the area of points
    if (uiconf.bg_color.a==0&&uiconf.bg_color.b==0&&uiconf.bg_color.g==0&uiconf.bg_color.r==0) { // seems that the bg_color not given
        uiconf.bg_color = RAYWHITE;
    }
    DrawRectangle(ox, oy, rwidth, rheight, uiconf.bg_color);

    // draw X-axis line
    DrawLine(ox ,oy+rheight, ox+rwidth, oy+rheight, BLACK);
    // draw Y-axis line
    DrawLine(ox, oy, ox, oy+rheight, BLACK);
    Vec2 margin = {5, 5};

    // draw lines to divide margin
    
    for (int i=0;i<margin.y;i++) {
        DrawLine(ox, (int)(oy+ i *rheight/margin.y), ox+rwidth, (int)(oy+ i *rheight/margin.y), LIGHTGRAY);
    }
    // draw rows to divide margin
    for (int i=1;i<margin.x+1;i++) {
        DrawLine((int)(ox+ i *rwidth/margin.x), oy, (int)(ox+ i *rwidth/margin.x), oy+rheight, LIGHTGRAY);
    }
    
    // draw data points
    double xzoom = rwidth / (xmax - xmin);
    double yzoom = rheight / (ymax - ymin);
    Vec2 point;
    for (size_t i=0;i<data.len;i++) {
        point = data.vector[i];
        point.x -= xmin;
        point.x *= xzoom;
        point.y -= ymin;
        point.y *= yzoom;
        DrawCircle(ox+ point.x, oy+rheight- point.y, 2, point_color);
    }

    // draw model predicted line
    double x1 = xmin;
    double y1 = model.para.k * x1 + model.para.b;
    double x2 = xmax;
    double y2 = model.para.k * x2 + model.para.b;

    int px1 = ox + (int)((x1 - xmin) * xzoom);
    int py1 = oy + rheight - (int)((y1 - ymin) * yzoom);
    int px2 = ox + (int)((x2 - xmin) * xzoom);
    int py2 = oy + rheight - (int)((y2 - ymin) * yzoom);

    DrawLine(px1, py1, px2, py2, model_pred_line_color);
}



// this ver is created by chatglm based on PlotScatter_nocut_with_color()
Rectangle PlotScatter_with_clusters(const Dataset ds, int col_x, int col_y, int col_label, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf, const Color* colors, int num_colors, const Point2d* clus, const int clus_count) {
    int width = size.x, height = size.y;
    int ox = pos.x, oy = pos.y;
    int rwidth = width, rheight = height;

    // --- 1. Calculate Global Min/Max ---
    double xmin = 1e9, xmax = -1e9;
    double ymin = 1e9, ymax = -1e9;
    
    for (size_t i = 0; i < ds.data.shape.lines; i++) {
        double x = vMatrix_get(ds.data, (Mposition){i, col_x});
        double y = vMatrix_get(ds.data, (Mposition){i, col_y});
        if (x < xmin) xmin = x;
        if (x > xmax) xmax = x;
        if (y < ymin) ymin = y;
        if (y > ymax) ymax = y;
    }

    // Handle edge case where all values are the same
    if (xmax - xmin < 1e-6) { xmin -= 1.0; xmax += 1.0; }
    if (ymax - ymin < 1e-6) { ymin -= 1.0; ymax += 1.0; }
    
    // Adjust ranges (similar to PlotScatter_nocut logic)
    // Note: You might want to include 0.0 in the axis, depending on preference
    double xrange = xmax - 0.0; // Matching the logic from your PlotScatter_nocut
    double yrange = ymax - 0.0;
    if (xrange < 1e-6) xrange = 1.0; 
    if (yrange < 1e-6) yrange = 1.0;

    // --- 2. Draw Layout (Title, Axes, Background) ---
    // (Copy layout logic from PlotScatter_nocut_with_color)
    Color title_color = BLACK, xtitle_color = BLACK, ytitle_color = BLACK, num_color = RED;
    float numfontsize = 20.0;
    if (uiconf.font.glyphs==NULL) uiconf.font = GetFontDefault();

    Vector2 textsize = MeasureTextEx(uiconf.font, title, 20, 1.0);
    DrawTextEx(uiconf.font, title, (Vector2){pos.x + (width-textsize.x) / 2, pos.y}, 20, 1.0, title_color);
    oy += textsize.y; rheight -= textsize.y;

    char corner_numstr[] = "O"; // Simplified from your original logic
    textsize = MeasureTextEx(uiconf.font, corner_numstr, numfontsize, 1.0);
    DrawTextEx(uiconf.font, corner_numstr, (Vector2){ox, pos.y+rheight}, numfontsize, 1.0, num_color);
    ox += textsize.x; rwidth -= textsize.x;

    char ymaxstr[16], xmaxstr[16];
    sprintf(ymaxstr, "%.2lf", ymax);
    sprintf(xmaxstr, "%.2lf", xmax);
    
    Vector2 numstr_txtsize = MeasureTextEx(uiconf.font, ymaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, ymaxstr, (Vector2){pos.x, oy+textsize.y+2}, numfontsize, 1.0, num_color);
    rwidth -= maxlf(textsize.x, numstr_txtsize.x);

    textsize = MeasureTextEx(uiconf.font, ytitle, 20, 1.0);
    DrawTextEx(uiconf.font, ytitle, (Vector2){pos.x, oy}, 20, 1.0, ytitle_color);
    oy += textsize.y; rheight -= textsize.y;

    textsize = MeasureTextEx(uiconf.font, xtitle, 20, 1.0);
    DrawTextEx(uiconf.font, xtitle, (Vector2){pos.x+width - textsize.x, pos.y+rheight + textsize.y}, 20, 1.0, xtitle_color);
    rwidth -= textsize.x;

    DrawTextEx(uiconf.font, xmaxstr, (Vector2){(pos.x+width - textsize.x) - numstr_txtsize.x-10, pos.y+rheight + textsize.y}, numfontsize, 1.0, num_color);
    rheight -= maxlf(textsize.y, numstr_txtsize.y);

    if (uiconf.bg_color.a==0) uiconf.bg_color = RAYWHITE;
    DrawRectangle(ox, oy, rwidth, rheight, uiconf.bg_color);
    DrawLine(ox ,oy+rheight, ox+rwidth, oy+rheight, BLACK); // X axis
    DrawLine(ox, oy, ox, oy+rheight, BLACK); // Y axis

    // Grid
    Vec2 margin = {5, 5};
    for (int i=0;i<margin.y;i++) DrawLine(ox, (int)(oy+ i *rheight/margin.y), ox+rwidth, (int)(oy+ i *rheight/margin.y), LIGHTGRAY);
    for (int i=1;i<margin.x+1;i++) DrawLine((int)(ox+ i *rwidth/margin.x), oy, (int)(ox+ i *rwidth/margin.x), oy+rheight, LIGHTGRAY);

    // --- 3. Draw Points ---
    double xzoom = rwidth / (xmax - 0.0); // Consistent with xrange logic above
    double yzoom = rheight / (ymax - 0.0);

    for (size_t i = 0; i < ds.data.shape.lines; i++) {
        double x = vMatrix_get(ds.data, (Mposition){i, col_x});
        double y = vMatrix_get(ds.data, (Mposition){i, col_y});
        int label = (int)vMatrix_get(ds.data, (Mposition){i, col_label});
        
        // Map label to color
        Color c = RED; // Default/Fallback
        if (label >= 0 && label < num_colors) {
            c = colors[label];
        }

        int px = ox + (int)(x * xzoom);
        int py = oy + rheight - (int)(y * yzoom);
        DrawCircle(px, py, 3, c);
    }
    // draw cluster centroids
    if (clus != NULL && clus_count > 0) {
        for (int i = 0; i < clus_count; i++) {
            double x = clus[i].x;
            double y = clus[i].y;

            // Use the SAME transformation logic as the data points
            // Ensure we use the same 'xmax' and 'ymax' logic (xrange starting at 0.0)
            int px = ox + (int)(x * xzoom);
            int py = oy + rheight - (int)(y * yzoom);

            // Draw a larger circle for the centroid
            Color centroid_color = colors[i]; // Use the same color as the cluster
            DrawCircle(px, py, 6, centroid_color);
            
            // Optional: Draw a black border to make it stand out
            DrawCircleLines(px, py, 12, BLACK); 
        }
    }

    return (Rectangle) {ox, oy, rwidth, rheight};
}

/*
void DrawMainPlot(LVector2 data,linear_2d_model model)
{
	int ox = 50, oy = 50;
	int w = PLOT_WIDTH, h = PLOT_HEIGHT;
	const int margin = 5;
	int wSafe = w - margin * 2;
	int hSafe = h - margin * 2;
	
	DrawLine(ox, oy + h, ox + w, oy + h, BLACK);
	DrawLine(ox, oy, ox, oy + h, BLACK);
	for (int i = 1; i < 5; i++)
	{
		DrawLine(ox, oy + i * h / 5, ox + w, oy + i * h / 5, LIGHTGRAY);
		DrawLine(ox + i * w / 5, oy, ox + i * w / 5, oy + h, LIGHTGRAY);
	}
	Vec2 xr,yr;
    getmaxmin(data, &xr, &yr);
    int X_DATA_MAX = xr.y;
    int Y_DATA_MAX = yr.y;
	// 绘制数据点
	for (int i = 0; i < data.len; i++)
	{
		int px = ox + margin + (int)(data.vector[i].x / X_DATA_MAX * (float)wSafe);
		int py = oy + margin + hSafe - (int)(data[i].y / Y_DATA_MAX * (float)hSafe);
		float pred = model.para.k * data[i].x + model.para.b;
		float err = fabs(pred - data[i].y);
		Color dotColor = err < 5 ? GREEN : (err < 15 ? YELLOW : RED);
		DrawCircle(px, py, 6, dotColor);
	}
	
	if (data.len > 0)
	{
		Vec2 segPoints[2];
		
		int segCnt = ClipLineToRect(model.para.k, model.para.b, 0.0f, 0.0f, X_DATA_MAX, Y_DATA_MAX, segPoints);
		if (segCnt >= 2)
		{
			
			float x0 = segPoints[0].x;
			float y0 = segPoints[0].y;
			float x1 = segPoints[1].x;
			float y1 = segPoints[1].y;
			
			int p0x = ox + margin + (int)(x0 / X_DATA_MAX * (float)wSafe);
			int p0y = oy + margin + hSafe - (int)(FloatClamp(y0, 0, Y_DATA_MAX) / Y_DATA_MAX * (float)hSafe);
			
			int p1x = ox + margin + (int)(x1 / X_DATA_MAX * (float)wSafe);
			int p1y = oy + margin + hSafe - (int)(FloatClamp(y1, 0, Y_DATA_MAX) / Y_DATA_MAX * (float)hSafe);
			
			DrawLine(p0x, p0y, p1x, p1y, RED);
			DrawCircle(p0x, p0y, 7, RED);
			DrawCircle(p1x, p1y, 7, RED);
		}
	}
	DrawText("Data & Regression Line", ox, oy - 25, 16, BLACK);
}
*/


// heatmap

Vec2 _heatmap_maxmin(const double* arr, const size_t arr_len) {
    double max = -DBL_MAX;
    double min = DBL_MAX;
    for (size_t i=0;i<arr_len;i++) {
        if (arr[i] > max) max = arr[i];
        if (arr[i] < min) min = arr[i];
    }
    return (Vec2) {min, max};
}

Vec2 _heatmap_maxmin_vMatrix(const vMatrix data) {
    double max = -DBL_MAX;
    double min = DBL_MAX;
    for (size_t i=0;i<data.shape.lines;i++) {
        for (size_t j=0;j<data.shape.rows;j++) {
            double val = data.data[data.shape.rows*i + j];
            if (val<min) min = val;
            if (val>max) max = val;
        }
    }
    return (Vec2) {min, max};
}

Color heatmap_value_to_color_gray(double val, double min, double max) {
    double range = max-min;
    Color color = WHITE;
    if (fabs(range)<1e-6) {
        printf("Debug: too small range of value for color convert\n");
        return WHITE;
    }
    if (range<0) {
        printf("Debug: max < min when convert value to color\n");
        
        // swap max,min
        double tmp = max;
        max = min;
        min = tmp;
        range = max-min;
    }
    if (val<min) {
        printf("Debug: val smaller than min,set to min: %lf < %lf\n", val, max);
        val = min;
    }
    if (val>max) {
        printf("Debug: val exceeds max,set to max: %lf > %lf\n", val, min);
        val = max;
    }
    double zoom = (val-min) / range;
    color.b = 255 * zoom;
    color.g = 255 * zoom;
    color.r = 255 * zoom;
    return color;

}

Color heatmap_value_to_color_red_green(double val, double min, double max) {
    double range = max-min;
    Color color = WHITE;
    if (fabs(range)<1e-6) {
        printf("Debug: too small range of value for color convert\n");
        return WHITE;
    }
    if (range<0) {
        printf("Debug: max < min when convert value to color\n");
        
        // swap max,min
        double tmp = max;
        max = min;
        min = tmp;
        range = max-min;
    }
    if (val<min) {
        printf("Debug: val smaller than min,set to min: %lf < %lf\n", val, max);
        val = min;
    }
    if (val>max) {
        printf("Debug: val exceeds max,set to max: %lf > %lf\n", val, min);
        val = max;
    }
    double zoom = (val-min) / range;
    color.b = 255 * 0;
    color.g = 255 * zoom;
    color.r = 255 * (1-zoom);
    return color;

}

Color heatmap_value_to_color_green_red(double val, double min, double max) {
    double range = max-min;
    Color color = WHITE;
    if (fabs(range)<1e-6) {
        printf("Debug: too small range of value for color convert\n");
        return WHITE;
    }
    if (range<0) {
        printf("Debug: max < min when convert value to color\n");
        
        // swap max,min
        double tmp = max;
        max = min;
        min = tmp;
        range = max-min;
    }
    if (val<min) {
        printf("Debug: val smaller than min,set to min: %lf < %lf\n", val, max);
        val = min;
    }
    if (val>max) {
        printf("Debug: val exceeds max,set to max: %lf > %lf\n", val, min);
        val = max;
    }
    double zoom = (val-min) / range;
    color.b = 255 * 0;
    color.g = 255 * (1-zoom);
    color.r = 255 * zoom;
    return color;

}

Rectangle PlotHeatmap(const vMatrix data, const double* xrange, const size_t xcount, const double* yrange, const size_t ycount,  
    const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, 
    Uiconfig uiconf,
    Color (*value_to_color)(double val, double min, double max)) {
    
    int width = size.x, height = size.y;
    int ox = pos.x, oy = pos.y;
    int rwidth = width;
    int rheight = height;
    // config
    
    Color title_color = BLACK;
    Color xtitle_color = BLACK;
    Color ytitle_color = BLACK;
    Color gridline_color = LIGHTGRAY;

    // Color point_color = pconf.point_color;
    Color num_color = RED;

    float numfontsize = 20.0;

    // draw title
    if (uiconf.font.glyphs==NULL) { // no font specified,using default font
        uiconf.font = GetFontDefault();
    }
    Vector2 textsize;
    textsize = MeasureTextEx(uiconf.font, title, 20, 1.0);
    int posx = (int)(width-textsize.x) / 2;
    DrawTextEx(uiconf.font, title, (Vector2){pos.x + posx, pos.y}, 20, 1.0, title_color);
    
    oy += textsize.y;
    rheight -= textsize.y;

    // prepare to transfer the data points. (get range of data) and for drawing the corner (ymin / xmin), and the xmax,ymax of axis

    Vec2 xr = _heatmap_maxmin(xrange, xcount);
    Vec2 yr = _heatmap_maxmin(yrange, ycount);
    double xmin = xr.x, xmax = xr.y;
    double ymin = yr.x, ymax = yr.y;

    double xrange_len = xmax - xmin;
    double yrange_len = ymax - ymin;
    // process if the range of x or y is too small
    if (xrange_len < 1e-6 || yrange_len < 1e-6) {
        printf("Debug: error to plot heatmap:too small x,y range\n");
        return (Rectangle) {pos.x, pos.y, 0, 0};
    }

    // // reserve for space,avoid the point showed on the edge of points' area
    // xmin -= xrange * 0.05;
    // xmax += xrange * 0.05;
    // ymin -= yrange * 0.05;
    // ymax += yrange * 0.05;

    // char xminstr[8], yminstr[8];
    // sprintf(xminstr, "%.2lf",xmin);
    // sprintf(yminstr, "%.2lf",ymin);
    Vector2 numstr_txtsize;

    // draw the corner (ymin / xmin)
    char xmaxstr[8], ymaxstr[8];        
    sprintf(xmaxstr, "%.2lf",xmax);
    sprintf(ymaxstr, "%.2lf",ymax);
    char corner_numstr[16];
    sprintf(corner_numstr, "%.2lf / %.2lf", ymin, xmin);

    textsize = MeasureTextEx(uiconf.font, corner_numstr, numfontsize, 1.0);
    DrawTextEx(uiconf.font, corner_numstr, (Vector2){ox, pos.y+rheight}, numfontsize, 1.0, num_color);
    ox += textsize.x;


    // draw ymax value    
    numstr_txtsize = MeasureTextEx(uiconf.font, ymaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, ymaxstr, (Vector2){pos.x, oy+textsize.y+2}, numfontsize, 1.0, num_color); // using `oy+textsize.y+2` instead of `oy+textsize.y` for prettier
    rwidth -= maxlf(textsize.x, numstr_txtsize.x); // compare the width of corner ymin/xmin with ymax
    
    // draw y title
    textsize = MeasureTextEx(uiconf.font, ytitle, 20, 1.0);
    DrawTextEx(uiconf.font, ytitle, (Vector2){pos.x, oy}, 20, 1.0, ytitle_color);

    oy += textsize.y;
    rheight -= textsize.y;
     
    // draw x title
    textsize = MeasureTextEx(uiconf.font, xtitle, 20, 1.0);
    DrawTextEx(uiconf.font, xtitle, (Vector2){pos.x+width - textsize.x, pos.y+rheight + textsize.y}, 20, 1.0, xtitle_color);

    rwidth -= textsize.x;

    // draw xmax
    numstr_txtsize = MeasureTextEx(uiconf.font, xmaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, xmaxstr, (Vector2){(pos.x+width - textsize.x) - numstr_txtsize.x-10, pos.y+rheight + textsize.y}, numfontsize, 1.0, num_color);

    rheight -= maxlf(textsize.y, numstr_txtsize.y);

    // fill the area of points
    if (uiconf.bg_color.a==0&&uiconf.bg_color.b==0&&uiconf.bg_color.g==0&uiconf.bg_color.r==0) { // seems that the bg_color not given
        uiconf.bg_color = RAYWHITE;
    }

    // reject to draw if the are is too small
    if (rwidth <= 0 || rheight <= 0) {
        printf("Error: UNENOUGH PLOT AREA SIZE\n");
        printf("Debug: rwidth=%d, rheight=%d", rwidth, rheight);
        return (Rectangle) {0};
    }

    DrawRectangle(ox, oy, rwidth, rheight, uiconf.bg_color);

    // draw X-axis line
    DrawLine(ox ,oy+rheight, ox+rwidth, oy+rheight, gridline_color);
    // draw Y-axis line
    DrawLine(ox, oy, ox, oy+rheight, gridline_color);
    Vec2 margin = {xcount, ycount};

    // draw lines to divide margin
    
    for (int i=0;i<margin.y;i++) {
        DrawLine(ox, (int)(oy+ i *rheight/margin.y), ox+rwidth, (int)(oy+ i *rheight/margin.y), LIGHTGRAY);
    }
    // draw rows to divide margin
    for (int i=1;i<margin.x+1;i++) {
        DrawLine((int)(ox+ i *rwidth/margin.x), oy, (int)(ox+ i *rwidth/margin.x), oy+rheight, LIGHTGRAY);
    }
    
    // draw heat blocks
    if (fabs(xmax-xmin)< 1e-6) xmax = xmin + 1.0;
    if (fabs(ymax-ymin)< 1e-6) ymax = ymin + 1.0;
    Color color;
    // double xzoom = rwidth / (xmax - 0.0);
    // double yzoom = rheight / (ymax - 0.0);
    
    Vec2 val_range = _heatmap_maxmin_vMatrix(data);
    // printf("\n\nmin=%lf, max=%lf\n", val_range.x, val_range.y);
    int block_width = rwidth / xcount;
    int block_height = rheight / ycount;
    for (size_t i=0;i<data.shape.lines;i++) {
        for (size_t j=0;j<data.shape.rows;j++) {
            // printf("get value at: %zu, %zu\n", i, j);
            double val = vMatrix_get(data, (Mposition) {i, j});
            color = value_to_color(val, val_range.x, val_range.y);
            // printf("color: val=%.2lf, RGB(%d, %d, %d)\n", val, color.r, color.g, color.b);
            DrawRectangle((int)(ox+ i *rwidth/margin.x), (int)(oy+ j *rheight/margin.y), block_width, block_height, color);
        }
    }

    return (Rectangle) {ox, oy, rwidth, rheight};
}

Rectangle PlotHeatmap_text(const vMatrix data, const char* xmaxstr, const char* ymaxstr, const char* corner_numstr, const size_t xcount, const size_t ycount,  
    const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, 
    Uiconfig uiconf,
    Color (*value_to_color)(double val, double min, double max)) {
    
    int width = size.x, height = size.y;
    int ox = pos.x, oy = pos.y;
    int rwidth = width;
    int rheight = height;
    // config
    
    Color title_color = BLACK;
    Color xtitle_color = BLACK;
    Color ytitle_color = BLACK;
    Color gridline_color = LIGHTGRAY;
    // Color point_color = pconf.point_color;
    Color num_color = RED;

    float numfontsize = 20.0;

    // draw title
    if (uiconf.font.glyphs==NULL) { // no font specified,using default font
        uiconf.font = GetFontDefault();
    }
    Vector2 textsize;
    textsize = MeasureTextEx(uiconf.font, title, 20, 1.0);
    int posx = (int)(width-textsize.x) / 2;
    DrawTextEx(uiconf.font, title, (Vector2){pos.x + posx, pos.y}, 20, 1.0, title_color);
    
    oy += textsize.y;
    rheight -= textsize.y;

    Vector2 numstr_txtsize;

    textsize = MeasureTextEx(uiconf.font, corner_numstr, numfontsize, 1.0);
    DrawTextEx(uiconf.font, corner_numstr, (Vector2){ox, pos.y+rheight}, numfontsize, 1.0, num_color);
    ox += textsize.x;


    // draw ymax value    
    numstr_txtsize = MeasureTextEx(uiconf.font, ymaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, ymaxstr, (Vector2){pos.x, oy+textsize.y+2}, numfontsize, 1.0, num_color); // using `oy+textsize.y+2` instead of `oy+textsize.y` for prettier
    rwidth -= maxlf(textsize.x, numstr_txtsize.x); // compare the width of corner ymin/xmin with ymax
    
    // draw y title
    textsize = MeasureTextEx(uiconf.font, ytitle, 20, 1.0);
    DrawTextEx(uiconf.font, ytitle, (Vector2){pos.x, oy}, 20, 1.0, ytitle_color);

    oy += textsize.y;
    rheight -= textsize.y;
     
    // draw x title
    textsize = MeasureTextEx(uiconf.font, xtitle, 20, 1.0);
    DrawTextEx(uiconf.font, xtitle, (Vector2){pos.x+width - textsize.x, pos.y+rheight + textsize.y}, 20, 1.0, xtitle_color);

    rwidth -= textsize.x;

    // draw xmax
    numstr_txtsize = MeasureTextEx(uiconf.font, xmaxstr, 20, 1.0);
    DrawTextEx(uiconf.font, xmaxstr, (Vector2){(pos.x+width - textsize.x) - numstr_txtsize.x-10, pos.y+rheight + textsize.y}, numfontsize, 1.0, num_color);

    rheight -= maxlf(textsize.y, numstr_txtsize.y);

    // fill the area of points
    if (uiconf.bg_color.a==0&&uiconf.bg_color.b==0&&uiconf.bg_color.g==0&uiconf.bg_color.r==0) { // seems that the bg_color not given
        uiconf.bg_color = RAYWHITE;
    }

    // reject to draw if the are is too small
    if (rwidth <= 0 || rheight <= 0) {
        printf("Error: UNENOUGH PLOT AREA SIZE\n");
        printf("Debug: rwidth=%d, rheight=%d", rwidth, rheight);
        return (Rectangle) {0};
    }

    DrawRectangle(ox, oy, rwidth, rheight, uiconf.bg_color);

    // draw X-axis line
    DrawLine(ox ,oy+rheight, ox+rwidth, oy+rheight, BLACK);
    // draw Y-axis line
    DrawLine(ox, oy, ox, oy+rheight, BLACK);
    Vec2 margin = {xcount, ycount};

    // draw lines to divide margin
    
    for (int i=0;i<margin.y;i++) {
        DrawLine(ox, (int)(oy+ i *rheight/margin.y), ox+rwidth, (int)(oy+ i *rheight/margin.y), gridline_color);
    }
    // draw rows to divide margin
    for (int i=1;i<margin.x+1;i++) {
        DrawLine((int)(ox+ i *rwidth/margin.x), oy, (int)(ox+ i *rwidth/margin.x), oy+rheight, gridline_color);
    }
    
    // draw heat blocks

    Color color;
    // double xzoom = rwidth / (xmax - 0.0);
    // double yzoom = rheight / (ymax - 0.0);
    
    Vec2 val_range = _heatmap_maxmin_vMatrix(data);
    // printf("\n\nmin=%lf, max=%lf\n", val_range.x, val_range.y);
    int block_width = rwidth / xcount;
    int block_height = rheight / ycount;
    for (size_t i=0;i<data.shape.lines;i++) {
        for (size_t j=0;j<data.shape.rows;j++) {
            // printf("get value at: %zu, %zu\n", i, j);
            double val = vMatrix_get(data, (Mposition) {i, j});
            color = value_to_color(val, val_range.x, val_range.y);
            // printf("color: val=%.2lf, RGB(%d, %d, %d)\n", val, color.r, color.g, color.b);
            Rectangle block = {
                (int)(ox+ i *rwidth/margin.x),
                (int)(oy+ j *rheight/margin.y),
                block_width,
                block_height
            };
            DrawRectangle(block.x, block.y, block.width, block.height, color);
            DrawRectangleLinesEx(block, 0.3, gridline_color);
        }
    }

    return (Rectangle) {ox, oy, rwidth, rheight};
}