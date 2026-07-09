#include "raylib.h"
#include "tinyfiledialogs.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#define MAX_POINTS 1000
#define MAX_LOSS_RECORD 800
#define PLOT_WIDTH 400
#define PLOT_HEIGHT 300
#define PANEL_WIDTH 300
#define X_DATA_MAX 10.0f
#define Y_DATA_MAX 100.0f
#define DEFAULT_LR 0.01f
#define DEFAULT_ITER 600
#define ACCURACY_THRESHOLD 5.0f
#define OVERFIT_RATIO_THRESH 1.5f


static float FloatClamp(float val, float minVal, float maxVal)
{
	if (val < minVal) return minVal;
	if (val > maxVal) return maxVal;
	return val;
}
static int IntClamp(int val, int minVal, int maxVal)
{
	if (val < minVal) return minVal;
	if (val > maxVal) return maxVal;
	return val;
}

// 二维点结构体
typedef struct {
	float x, y;
} Vec2;


static int ClipLineToRect(float w, float b, float rectX0, float rectY0, float rectX1, float rectY1, Vec2 out[2])
{
	int hitCnt = 0;
	Vec2 pts[4];
	int idx = 0;
	
	float yEdge = w * rectX0 + b;
	if (yEdge >= rectY0 && yEdge <= rectY1)
		pts[idx++] = (Vec2){rectX0, yEdge};
	
	yEdge = w * rectX1 + b;
	if (yEdge >= rectY0 && yEdge <= rectY1)
		pts[idx++] = (Vec2){rectX1, yEdge};
	
	if (fabs(w) > 1e-6f)
	{
		float xEdge = (rectY0 - b) / w;
		if (xEdge >= rectX0 && xEdge <= rectX1)
			pts[idx++] = (Vec2){xEdge, rectY0};
	}
	
	if (fabs(w) > 1e-6f)
	{
		float xEdge = (rectY1 - b) / w;
		if (xEdge >= rectX0 && xEdge <= rectX1)
			pts[idx++] = (Vec2){xEdge, rectY1};
	}
	
	for (int i = 0; i < idx && hitCnt < 2; i++)
	{
		int dup = 0;
		for (int j = 0; j < hitCnt; j++)
		{
			if (fabs(pts[i].x - out[j].x) < 1e-3f && fabs(pts[i].y - out[j].y) < 1e-3f)
			{
				dup = 1;
				break;
			}
		}
		if (!dup) out[hitCnt++] = pts[i];
	}
	return hitCnt;
}

typedef struct {
	float x, y;
} DataPoint;

typedef struct {
	float w;
	float b;
} LinearModel;

DataPoint data[MAX_POINTS];
int dataCount = 0;
const char* csvFilter[] = {"*.csv"};

LinearModel model = {0, 0};
LinearModel lsOptModel = {0, 0};
float learningRate = DEFAULT_LR;
int maxIterations = DEFAULT_ITER;
int currentIter = 0;
bool isTraining = false;
bool trainFinished = false;
bool useLeastSquare = false;

float lossHistory[MAX_LOSS_RECORD];
int lossCount = 0;

// 评估指标
float currentMSE = 0.0f;
float optimalMSE = 0.0f;
float accuracy = 0.0f;
int   accurateCount = 0;
int   totalCount = 0;
const char* fitDiagnosis = "";

void EvaluateModel();

void DrawMainPlot();
void DrawLossPlot();
void DrawControlPanel();
void GDOneStepUpdate();
void CalcLeastSquareOpt();
void ResetAll();
int LoadDataFromCSV(const char *filePath);

int main()
{
	InitWindow(1000, 750, "Linear Regression Fitting Tool");
	SetTargetFPS(60);
	SetTraceLogLevel(LOG_WARNING);
	
	ResetAll();
	
	while (!WindowShouldClose())
	{
		Vector2 mouse = GetMousePosition();
		int plotX = 50, plotY = 50;
		Rectangle plotArea = {
			(float)plotX, (float)plotY,
			(float)PLOT_WIDTH, (float)PLOT_HEIGHT
		};
		
		if (IsKeyPressed(KEY_SPACE))
		{
			if (!useLeastSquare && !trainFinished && !isTraining)
			{
				isTraining = true;
				currentIter = 0;
				lossCount = 0;
			}
		}
		
		if (IsKeyPressed(KEY_C))
		{
			ResetAll();
		}
		
		if (IsKeyPressed(KEY_M))
		{
			useLeastSquare = !useLeastSquare;
			ResetAll();
		}
		
		if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
		{
			if (CheckCollisionPointRec(mouse, plotArea) && dataCount < MAX_POINTS)
			{
				float xNorm = (mouse.x - plotArea.x) / plotArea.width;
				float yNorm = 1.0f - (mouse.y - plotArea.y) / plotArea.height;
				data[dataCount++] = (DataPoint){xNorm * X_DATA_MAX, yNorm * Y_DATA_MAX};
				ResetAll();
			}
		}
		
		if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
		{
			Rectangle csvBtn = {520.0f, 600.0f, 280.0f, 36.0f};
			if (CheckCollisionPointRec(mouse, csvBtn))
			{
				const char *csvPath = tinyfd_openFileDialog(
					"Load CSV Dataset",
					"",
					1,
					csvFilter,
					"CSV Data File",
					0
					);
				if (csvPath)
				{
					int loadNum = LoadDataFromCSV(csvPath);
					if (loadNum > 0)
					{
						dataCount = loadNum;
						ResetAll();
					}
				}
			}
		}
		
		if (IsKeyPressed(KEY_UP)) learningRate += 0.001f;
		if (IsKeyPressed(KEY_DOWN)) learningRate -= 0.001f;
		learningRate = FloatClamp(learningRate, 0.001f, 0.1f);
		
		if (IsKeyPressed(KEY_RIGHT)) maxIterations += 50;
		if (IsKeyPressed(KEY_LEFT)) maxIterations -= 50;
		maxIterations = IntClamp(maxIterations, 100, 5000);
		
		if (isTraining && !useLeastSquare && currentIter < maxIterations)
		{
			GDOneStepUpdate();
			currentIter++;
			if (currentIter >= maxIterations)
			{
				isTraining = false;
				trainFinished = true;
			}
		}
		
		// 每帧评估模型
		EvaluateModel();
		
		BeginDrawing();
		ClearBackground(RAYWHITE);
		
		DrawMainPlot();
		DrawLossPlot();
		DrawControlPanel();
		EndDrawing();
	}
	
	CloseWindow();
	return 0;
}

int LoadDataFromCSV(const char *filePath)
{
	FILE *fp = fopen(filePath, "r");
	if (!fp) return 0;
	
	char buf[256];
	fgets(buf, sizeof(buf), fp);
	
	int cnt = 0;
	while (fgets(buf, sizeof(buf), fp) && cnt < MAX_POINTS)
	{
		float x, y;
		if (sscanf(buf, "%f,%f", &x, &y) == 2)
		{
			data[cnt].x = x;
			data[cnt].y = y;
			cnt++;
		}
	}
	fclose(fp);
	return cnt;
}

// 评估模型 - 计算MSE、准确率、拟合诊断
void EvaluateModel()
{
	if (dataCount == 0)
	{
		currentMSE = 0;
		accuracy = 0;
		accurateCount = 0;
		totalCount = 0;
		fitDiagnosis = "";
		return;
	}
	
	int acc = 0;
	float mseSum = 0.0f;
	for (int i = 0; i < dataCount; i++)
	{
		float pred = model.w * data[i].x + model.b;
		float err = pred - data[i].y;
		float absErr = fabs(err);
		mseSum += err * err;
		if (absErr <= ACCURACY_THRESHOLD)
			acc++;
	}
	currentMSE = mseSum / (float)dataCount;
	accurateCount = acc;
	totalCount = dataCount;
	accuracy = (float)acc / (float)dataCount * 100.0f;
	
	// 过拟合/欠拟合诊断
	// 核心思路：将当前模型MSE与最小二乘最优MSE做对比
	// ratio ≈ 1  → 已逼近最优解（拟合良好）
	// ratio 略 > 1 → 轻微过拟合（GD未完全收敛，或线性模型本身局限）
	// ratio >> 1   → 明显过拟合 / 欠拟合
	if (optimalMSE < 1e-9f)
	{
		// 数据近乎完美线性，最优MSE≈0
		if (currentMSE < 0.1f)
			fitDiagnosis = "Optimal Fit";
		else if (currentMSE < 5.0f)
			fitDiagnosis = "Good Fit";
		else
			fitDiagnosis = "Underfitting";
	}
	else
	{
		float ratio = currentMSE / optimalMSE;
		if (ratio < 1.05f)
			fitDiagnosis = "Optimal Fit";
		else if (ratio < OVERFIT_RATIO_THRESH)
			fitDiagnosis = "Slight Overfit";
		else
			fitDiagnosis = "Overfitting";
	}
}

void DrawMainPlot()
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
	
	// 绘制数据点
	for (int i = 0; i < dataCount; i++)
	{
		int px = ox + margin + (int)(data[i].x / X_DATA_MAX * (float)wSafe);
		int py = oy + margin + hSafe - (int)(data[i].y / Y_DATA_MAX * (float)hSafe);
		float pred = model.w * data[i].x + model.b;
		float err = fabs(pred - data[i].y);
		Color dotColor = err < 5 ? GREEN : (err < 15 ? YELLOW : RED);
		DrawCircle(px, py, 6, dotColor);
	}
	
	if (dataCount > 0)
	{
		Vec2 segPoints[2];
		
		int segCnt = ClipLineToRect(model.w, model.b, 0.0f, 0.0f, X_DATA_MAX, Y_DATA_MAX, segPoints);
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

void DrawLossPlot()
{
	int ox = 50, oy = 420;
	int w = PLOT_WIDTH, h = 150;
	DrawLine(ox, oy + h, ox + w, oy + h, BLACK);
	DrawLine(ox, oy, ox, oy + h, BLACK);
	DrawText("MSE Loss Curve", ox, oy - 25, 16, BLACK);
	
	if (lossCount < 2) return;
	
	float maxLoss = 0.001f;
	for (int i = 0; i < lossCount; i++)
		if (lossHistory[i] > maxLoss) maxLoss = lossHistory[i];
	
	int maxDrawIdx = IntClamp(lossCount, 0, MAX_LOSS_RECORD);
	for (int i = 1; i < maxDrawIdx; i++)
	{
		float ratioXPrev = (i - 1) / (float)maxDrawIdx;
		float ratioXCurr = i / (float)maxDrawIdx;
		int xPrev = ox + (int)(ratioXPrev * (float)w);
		int xCurr = ox + (int)(ratioXCurr * (float)w);
		
		float lossPrev = lossHistory[i - 1];
		float lossCurr = lossHistory[i];
		int yPrev = oy + h - (int)((lossPrev / maxLoss) * (float)h);
		int yCurr = oy + h - (int)((lossCurr / maxLoss) * (float)h);
		
		DrawLine(xPrev, yPrev, xCurr, yCurr, BLUE);
	}
}

void DrawControlPanel()
{
	int px = 620, py = 0;
	int pw = PANEL_WIDTH, ph = 750;
	DrawRectangle((float)px, (float)py, (float)pw, (float)ph, LIGHTGRAY);
	DrawRectangleLines((float)px, (float)py, (float)pw, (float)ph, DARKGRAY);
	
	DrawText("Linear Regression Panel", px + 10, py + 25, 20, BLACK);
	
	DrawText("Algorithm:", px + 10, py + 50, 16, BLACK);
	DrawText(useLeastSquare ? "Least Square" : "Gradient Descent", px + 90, py + 50, 14, useLeastSquare ? GREEN : RED);
	
	char buf[64];
	DrawText("Slope w:", px + 10, py + 70, 16, BLACK);
	snprintf(buf, sizeof(buf), "%.4f", model.w);
	DrawText(buf, px + 80, py + 70, 16, RED);
	
	DrawText("Intercept b:", px + 10, py + 90, 16, BLACK);
	snprintf(buf, sizeof(buf), "%.4f", model.b);
	DrawText(buf, px + 120, py + 90, 16, RED);
	
	DrawText("Current MSE:", px + 10, py + 110, 16, BLACK);
	snprintf(buf, sizeof(buf), "%.4f", currentMSE);
	DrawText(buf, px + 130, py + 110, 16, BLUE);
	
	// ====== 准确率面板 ======
	DrawRectangle((float)(px + 10), (float)(py + 140), 280.0f, 95.0f, Fade(SKYBLUE, 0.3f));
	DrawRectangleLines((float)(px + 10), (float)(py + 140), 280.0f, 95.0f, BLUE);
	
	DrawText("Prediction Accuracy", px + 20, py + 147, 15, BLACK);
	
	// 准确率进度条背景
	DrawRectangle((float)(px + 20), (float)(py + 168), 260.0f, 16.0f, LIGHTGRAY);
	// 准确率进度条填充
	float barW = (accuracy / 100.0f) * 260.0f;
	Color barColor = accuracy > 70 ? GREEN : (accuracy > 40 ? ORANGE : RED);
	DrawRectangle((float)(px + 20), (float)(py + 168), barW, 16.0f, barColor);
	DrawRectangleLines((float)(px + 20), (float)(py + 168), 260.0f, 16.0f, DARKGRAY);
	
	snprintf(buf, sizeof(buf), "%.1f%%  (%d/%d points)", accuracy, accurateCount, totalCount);
	DrawText(buf, px + 20, py + 188, 13, barColor);
	DrawText("Green dots = accurate (err <= 5)", px + 20, py + 208, 11, DARKGRAY);
	// ====== 准确率面板结束 ======
	
	// Labels
	DrawRectangle((float)(px + 10), (float)(py + 250), 280.0f, 30.0f, BLUE);
	DrawText("Start Train (SPACE) / Add Point (RMB)  ", px + 20, py + 258, 14, WHITE);
	
	DrawRectangle((float)(px + 10), (float)(py + 290), 280.0f, 30.0f, MAROON);
	DrawText("Train Status", px + 15, py + 298, 14, WHITE);
	const char* statusTxt;
	if (useLeastSquare) statusTxt = "LS Opt Activated";
	else if (trainFinished) statusTxt = "Train Complete, Locked";
	else if (isTraining) statusTxt = "Training Running...";
	else statusTxt = "Untrained, Press SPACE";
	DrawText(statusTxt, px + 110, py + 298, 14, YELLOW);
	
	
	DrawRectangle((float)(px + 10), (float)(py + 330), 280.0f, 30.0f, GREEN);
	DrawText("Reset All (C) / Switch Algorithm (M)", px + 20, py + 338, 14, WHITE);
	
	// info
	DrawText("Learning Rate:", px + 10, py + 380, 16, BLACK);
	snprintf(buf, sizeof(buf), "%.4f", learningRate);
	DrawText(buf, px + 130, py + 380, 16, ORANGE);
	
	DrawText("Max Iteration:", px + 10, py + 400, 16, BLACK);
	snprintf(buf, sizeof(buf), "%d", maxIterations);
	DrawText(buf, px + 130, py + 400, 16, ORANGE);
	
	DrawText("Iter Progress:", px + 10, py + 440, 16, BLACK);
	snprintf(buf, sizeof(buf), "%d / %d", currentIter, maxIterations);
	DrawText(buf, px + 130, py + 440, 16, BLACK);
	
	// ====== 拟合诊断面板 ======
	DrawRectangle((float)(px + 10), (float)(py + 475), 280.0f, 110.0f, Fade(BEIGE, 0.4f));
	DrawRectangleLines((float)(px + 10), (float)(py + 475), 280.0f, 110.0f, MAROON);
	
	DrawText("Fit Diagnosis", px + 20, py + 482, 15, BLACK);
	
	// 根据诊断结果着色
	Color diagColor;
	if (strcmp(fitDiagnosis, "Optimal Fit") == 0 || strcmp(fitDiagnosis, "Good Fit") == 0)
		diagColor = GREEN;
	else if (strcmp(fitDiagnosis, "Slight Overfit") == 0)
		diagColor = ORANGE;
	else if (strcmp(fitDiagnosis, "Overfitting") == 0)
		diagColor = RED;
	else if (strcmp(fitDiagnosis, "Underfitting") == 0)
		diagColor = YELLOW;
	else
		diagColor = DARKGRAY;
	
	DrawText("Status:", px + 20, py + 502, 13, BLACK);
	DrawText(fitDiagnosis, px + 80, py + 502, 13, diagColor);
	
	DrawText("Current MSE:", px + 20, py + 522, 12, DARKGRAY);
	snprintf(buf, sizeof(buf), "%.4f", currentMSE);
	DrawText(buf, px + 110, py + 522, 12, BLUE);
	
	DrawText("Optimal MSE:", px + 20, py + 540, 12, DARKGRAY);
	snprintf(buf, sizeof(buf), "%.4f", optimalMSE);
	DrawText(buf, px + 110, py + 540, 12, GREEN);
	
	if (optimalMSE > 1e-9f)
	{
		float ratio = currentMSE / optimalMSE;
		snprintf(buf, sizeof(buf), "Ratio: %.2f", ratio);
		DrawText(buf, px + 20, py + 558, 12, diagColor);
	}
	// ====== 拟合诊断面板结束 ======
	
	// pred demo
	DrawText("Prediction Demo", px + 10, py + 645, 16, BLACK);
	DrawText("x = 5.0 -> y = ?", px + 10, py + 665, 14, DARKGRAY);
	float predY = model.w * 5.0f + model.b;
	snprintf(buf, sizeof(buf), "y = %.2f", predY);
	DrawText(buf, px + 10, py + 685, 14, BLUE);
	
	if (useLeastSquare)
	{
		DrawText("LS Optimal Params", px + 150, py + 670, 16, BLACK);
		snprintf(buf, sizeof(buf), "w: %.4f", lsOptModel.w);
		DrawText(buf, px + 150, py + 690, 14, GREEN);
		snprintf(buf, sizeof(buf), "b: %.4f", lsOptModel.b);
		DrawText(buf, px + 150, py + 710, 14, GREEN);
	}
	
	DrawRectangle((float)(px + 10), (float)(py + 600), 280.0f, 36.0f, DARKBLUE);
	DrawText("Load CSV Dataset", px + 70, py + 608, 16, WHITE);
}

void GDOneStepUpdate()
{
	float dw = 0.0f, db = 0.0f;
	for (int i = 0; i < dataCount; i++)
	{
		float pred = model.w * data[i].x + model.b;
		float err = pred - data[i].y;
		dw += err * data[i].x;
		db += err;
	}
	
	dw /= (float)dataCount;
	db /= (float)dataCount;
	
	float decayScale = 1.0f - ((float)currentIter / (float)maxIterations) * 0.3f;
	float realLR = learningRate * decayScale;
	realLR = FloatClamp(realLR, 0.0005f, 1.0f);
	
	model.w -= realLR * dw;
	model.b -= realLR * db;
	
	float mseSum = 0.0f;
	for (int i = 0; i < dataCount; i++)
	{
		float pred = model.w * data[i].x + model.b;
		float err = pred - data[i].y;
		mseSum += err * err;
	}
	if (lossCount < MAX_LOSS_RECORD)
	{
		lossHistory[lossCount++] = mseSum / (float)dataCount;
	}
}

void CalcLeastSquareOpt()
{
	if (dataCount < 2) return;
	float sumX = 0.0f, sumY = 0.0f, sumXY = 0.0f, sumXX = 0.0f;
	for (int i = 0; i < dataCount; i++)
	{
		sumX += data[i].x;
		sumY += data[i].y;
		sumXY += data[i].x * data[i].y;
		sumXX += data[i].x * data[i].x;
	}
	float n = (float)dataCount;
	float denom = n * sumXX - sumX * sumX;
	denom = fabs(denom) < 1e-6f ? 1e-6f : denom;
	
	lsOptModel.w = (n * sumXY - sumX * sumY) / denom;
	lsOptModel.b = (sumY - lsOptModel.w * sumX) / n;
	
	// 计算最优MSE
	float optMSE = 0.0f;
	for (int i = 0; i < dataCount; i++)
	{
		float pred = lsOptModel.w * data[i].x + lsOptModel.b;
		float err = pred - data[i].y;
		optMSE += err * err;
	}
	optimalMSE = optMSE / (float)dataCount;
	
	if (useLeastSquare)
	{
		model.w = lsOptModel.w;
		model.b = lsOptModel.b;
		trainFinished = true;
	}
}

void ResetAll()
{
	model.w = 0.0f;
	model.b = 0.0f;
	currentIter = 0;
	isTraining = false;
	trainFinished = false;
	lossCount = 0;
	
	if (dataCount > 0)
		CalcLeastSquareOpt();
}

