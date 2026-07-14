#include "smath.h"
// #include "dataset.h"
#include "plot.h"

#include <time.h>
#include <stdlib.h>
#include <stdio.h>

#include "raylib.h"

#define PLOT_WIDTH 600
#define PLOT_HEIGHT 400

void DrawMainPlot();

double randint2(Vec2 range) {
    double span = range.y - range.x;
    if (span <= 0.0) {
        return range.x;
    }
    return range.x + ((double)rand() / (double)RAND_MAX) * span;
}


int gen_test_data_linear_2d_f(int num,Vec2 xrange,Vec2 yrange,Vec2 bias,FILE* file) {
    srand(time(NULL));

    double k = randint2((Vec2){0.01,50});
    double b = randint2((Vec2){0.01,100});
    double x = xrange.x;
    double step = (xrange.y - xrange.x) / num;
    double y = 0.0;
    for (int i=0;i<num;i++,x+=step) {
        y = k * x + b + randint2(bias);
        fprintf(file, "%lf,%lf\n",x,y);
    }
    return num;
}

int gen_test_data_linear_2d_vec(int num,Vec2 xrange,Vec2 yrange,Vec2 bias,LVector2 data) {
    srand(time(NULL));

    double k = randint2((Vec2){0.01,50});
    double b = randint2((Vec2){0.01,100});
    double x = xrange.x;
    double step = (xrange.y - xrange.x) / num;
    double y = 0.0;
    int i=0;
    for (;i<num;i++,x+=step) {
        data.vector[i].x = x;
        y = k * x + b + randint2(bias);
        data.vector[i].y = y;
    }
    return i;
}


// /*
//                     (centre)plot title
// ytitle     ----------------------------------------
// ymax       |      |       |       |       |       |
//            |---------------------------------------
//            |      |       |       |       |       |
//            |---------------------------------------
//            |      |       |       |       |       |
//            |---------------------------------------
//            |      |       |       |       |       |
//            |---------------------------------------
//            |      |       |       |       |       |
// ymin/ xmin |---------------------------------------
//                                                         xmax xtitle

// */


// typedef struct {
//     Font font;
//     str theme;
//     Color bg_color;
// } Uiconfig;

// // void _PlotScatter(const LVector2 data, const iVec2 pos, const iVec2 size, Uiconfig uiconf) {
    
// //     int width = size.x, height = size.y;
// //     int ox = pos.x, oy = pos.y;
// //     int rwidth = width;
// //     int rheight = height;
// //     // config
    
// //     Color title_color = BLACK;
// //     Color xtitle_color = BLACK;
// //     Color ytitle_color = BLACK;
// //     Color point_color = BLUE;
// //     Color num_color = RED;

// //     float numfontsize = 14.0;

// //     if (uiconf.font.glyphs==NULL) { // no font specified,using default font
// //         uiconf.font = GetFontDefault();
// //     }
// //     Vector2 textsize;

// //     // prepare to transfer the data points. (get range of data) and for drawinf the corner (ymin / xmin), and the xmax,ymax of axis
// //     Vec2 xr,yr;
// //     getmaxmin_LVector2(data, &xr, &yr);

// //     double xmin = xr.x, xmax = xr.y;
// //     double ymin = yr.x, ymax = yr.y;

// //     // char xminstr[8], xmaxstr[8], yminstr[8], ymaxstr[8];
// //     // sprintf(xminstr, "%.2lf",xmin);
// //     // sprintf(xmaxstr, "%.2lf",xmax);
// //     // sprintf(yminstr, "%.2lf",ymin);
// //     // sprintf(ymaxstr, "%.2lf",ymax);
// //     char corner_numstr[16];
// //     sprintf(corner_numstr, "%.2lf / %.2lf", ymin, xmin);

// //     textsize = MeasureTextEx(uiconf.font, corner_numstr, numfontsize, 1.0);
// //     DrawTextEx(uiconf.font, corner_numstr, (Vector2){ox, oy+rheight+textsize.y}, numfontsize, 1.0, num_color);
// //     ox += textsize.x;
// //     rwidth -= textsize.x;

// //     // draw X-axis line
// //     DrawLine(ox ,oy+rheight, ox+rwidth, oy+rheight, BLACK);
// //     // draw Y-axis line
// //     DrawLine(ox, oy, ox, oy+rheight, BLACK);
// //     Vec2 margin = {5, 5};

// //     // draw lines to divide margin
    
// //     for (int i=0;i<margin.y;i++) {
// //         DrawLine(ox, (int)(oy+ i *rheight/margin.y), ox+rwidth, (int)(oy+ i *rheight/margin.y), LIGHTGRAY);
// //     }
// //     // draw rows to divide margin
// //     for (int i=1;i<margin.x+1;i++) {
// //         DrawLine((int)(ox+ i *rwidth/margin.x), oy, (int)(ox+ i *rwidth/margin.x), oy+rheight, LIGHTGRAY);
// //     }
    
// //     // draw data points
// //     double xzoom = rwidth / (xmax - xmin);
// //     double yzoom = rheight / (ymax - ymin);
// //     Vec2 point;
// //     for (size_t i=0;i<data.len;i++) {
// //         point = data.vector[i];
// //         point.x -= xmin;
// //         point.x *= xzoom;
// //         point.y -= ymin;
// //         point.y *= yzoom;
// //         DrawCircle(ox+ point.x, oy+rheight- point.y, 2, point_color);
// //     }
// // }

// void PlotScatter(const LVector2 data, const iVec2 pos, const iVec2 size, const char* title, const char* xtitle, const char* ytitle, Uiconfig uiconf) {
    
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

//     float numfontsize = 20.0;

//     // draw title
//     if (uiconf.font.glyphs==NULL) { // no font specified,using default font
//         uiconf.font = GetFontDefault();
//     }
//     Vector2 textsize;
//     textsize = MeasureTextEx(uiconf.font, title, 20, 1.0);
//     int posx = (int)(width-textsize.x) / 2;
//     DrawTextEx(uiconf.font, title, (Vector2){pos.x + posx, pos.y}, 20, 1.0, title_color);
    
//     oy += textsize.y;

//     // prepare to transfer the data points. (get range of data) and for drawing the corner (ymin / xmin), and the xmax,ymax of axis
//     Vec2 xr,yr;
//     getmaxmin_LVector2(data, &xr, &yr);

//     double xmin = xr.x, xmax = xr.y;
//     double ymin = yr.x, ymax = yr.y;

//     // char xminstr[8], yminstr[8];
//     // sprintf(xminstr, "%.2lf",xmin);
//     // sprintf(yminstr, "%.2lf",ymin);
//     Vector2 numstr_txtsize;

//     // draw the corner (ymin / xmin)
//     char xmaxstr[8], ymaxstr[8];        
//     sprintf(xmaxstr, "%.2lf",xmax);

//     sprintf(ymaxstr, "%.2lf",ymax);
//     char corner_numstr[16];
//     sprintf(corner_numstr, "%.2lf / %.2lf", ymin, xmin);

//     textsize = MeasureTextEx(uiconf.font, corner_numstr, numfontsize, 1.0);
//     DrawTextEx(uiconf.font, corner_numstr, (Vector2){ox, oy+rheight+textsize.y}, numfontsize, 1.0, num_color);
//     ox += textsize.x;


//     // draw ymax value    
//     numstr_txtsize = MeasureTextEx(uiconf.font, ymaxstr, 20, 1.0);
//     DrawTextEx(uiconf.font, ymaxstr, (Vector2){pos.x, oy+textsize.y+2}, numfontsize, 1.0, num_color); // using `oy+textsize.y+2` instead of `oy+textsize.y` for prettier
//     rwidth -= maxlf(textsize.x, numstr_txtsize.x); // compare the width of corner ymin/xmin with ymax
    
//     // draw y title
//     textsize = MeasureTextEx(uiconf.font, ytitle, 20, 1.0);
//     DrawTextEx(uiconf.font, ytitle, (Vector2){pos.x, oy}, 20, 1.0, ytitle_color);

//     oy += textsize.y;
     
//     // draw x title
//     textsize = MeasureTextEx(uiconf.font, xtitle, 20, 1.0);
//     DrawTextEx(uiconf.font, xtitle, (Vector2){pos.x+width - textsize.x, pos.y+rheight + textsize.y}, 20, 1.0, xtitle_color);

//     rwidth -= textsize.x;

//     // draw xmax
//     numstr_txtsize = MeasureTextEx(uiconf.font, xmaxstr, 20, 1.0);
//     DrawTextEx(uiconf.font, xmaxstr, (Vector2){(pos.x+width - textsize.x) - numstr_txtsize.x-10, pos.y+rheight + textsize.y}, numfontsize, 1.0, num_color);

//     rheight -= maxlf(textsize.y, numstr_txtsize.y);

//     // fill the area of points
//     if (uiconf.bg_color.a==0&&uiconf.bg_color.b==0&&uiconf.bg_color.g==0&uiconf.bg_color.r==0) { // seems that the bg_color not given
//         uiconf.bg_color = RAYWHITE;
//     }
//     DrawRectangle(ox, oy, rwidth, rheight, uiconf.bg_color);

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

const int pnum = 50;

int main() {
    // FILE *file = NULL;
    // fopen_s(&file, "testdata.txt", "w");
    // gen_test_data_linear_2d_f(100, (Vec2){0,100}, (Vec2){2,50}, (Vec2) {0.01,0.5}, file);
    // puts("generated test data");
    LVector2 data;
    data.len = pnum;
    data.vector = (Vec2*) calloc(pnum,sizeof(Vec2));

    gen_test_data_linear_2d_vec(pnum, (Vec2){0,100}, (Vec2){2,50}, (Vec2) {0.1,0.5}, data);

    puts("generated test data\nthe data:\n");
    print_LVector2(&data, 4);

    linear_2d_model model;

    calc_2d_linear_least_squares(&model, data, 1);

    show_linear_2d_model_info(model);

    Uiconfig uiconf = {0};
    uiconf.font = GetFontDefault();
    // uiconf.bg_color = BEIGE;

    const iVec2 winsize = {1000, 1000};

    InitWindow(1000, 1000, "plot");
    SetTargetFPS(60);

    while(!WindowShouldClose()) {
        BeginDrawing();
        
        // DrawCircle(winsize.x/2, winsize.y/2, 100, RED);
        // WaitTime(5);

        ClearBackground(RAYWHITE);

        // PlotScatter(data, (iVec2){10, 10}, (iVec2){800,600}, "test data", "X", "Y",uiconf);
        // _PlotScatter(data, (iVec2){10,10}, (iVec2){800, 600}, uiconf);
        PlotScatter_with_2d_linear_model_pred(model, data, (iVec2){10, 10}, (iVec2){800,600}, "test data", "X", "Y",uiconf);

        EndDrawing();
    }

    CloseWindow();
    
    // clean
    free(data.vector);

    return 0;
}
