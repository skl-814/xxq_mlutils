# ourproj/f.c 逐行解读

> 本文档逐行（或逐段）解释 `ourproj/f.c`（最新版，从 c.c→d.c→e.c→f.c 迭代而来）的每一行代码在做什么。
> 面向想理解这个机器学习程序内部细节的读者。

**f.c 相比 c.c 的主要变更**：

| 维度 | c.c（旧版） | f.c（最新版） |
|------|-------------|--------------|
| alpha 数量 | 6 个 (0.1～1.0 step 0.2) | **10 个** (0.1～1.0 step 0.1) |
| 搜索总量 | 540 (6×30×3) | **900** (10×30×3) |
| 训练场景右侧 | 手绘损失曲线 | **MSE 热力图** (PlotHeatmap_text) |
| `AppState` | 无 | 新增 `vMatrix mse_grid` 存储格子 MSE |
| `max_iter` / `n_repeats` | 宏常量 (不可调) | **变量** (训练完成后键盘 ←→↑↓ 可调) |
| 数据加载路径 | 固定路径 | `resolve_data_path()` 多位置自动搜索 |
| 初始 loss 记录 | 无 | 搜索/重训练开始时记录全零参数时的 loss |
| R² 展示 | 显示 | **已注释掉**，改为显示 Orig RMSE |

---

## 1. 文件头：包含的其他库（第 1–16 行）

```c
#include <float.h>     // FLT_MAX / DBL_MAX
#include <math.h>      // fabs(), pow(), sqrt(), isfinite(), NAN
#include <stddef.h>    // size_t, NULL
#include <stdio.h>     // printf(), sprintf(), FILE, fopen/fclose/fgets
#include <stdlib.h>    // calloc(), malloc(), free(), atof(), srand()
#include <time.h>      // time(NULL) —— 用作随机种子
#include <string.h>    // memset(), memcpy(), strncpy(), strchr(), strlen()

#include "raylib.h"    // raylib 图形库
// #include "tinyfiledialogs.h"  // 注释掉了，暂不使用文件选择对话框

#include "dataset.h"   // Dataset 结构体、归一化、数据集划分
#include "matrix.h"    // vMatrix 结构体及相关操作
#include "plot.h"      // PlotScatter, PlotHeatmap_text 等绘图函数
#include "regression.h"// 弹性网络坐标下降、线性预测
#include "smath.h"     // Vec2, iVec2, LVector2 等基础类型
```

**文件依赖关系**：这 7 个头文件是项目自建的 ML 工具库（位于 `utils/` 目录），它们是程序的"基础设施"——矩阵运算、数据集管理、模型训练、图形绘制全部由它们提供。

---

## 2. 配置常量（第 18–44 行）

```c
/* ===== Config ===== */

const int maxcount = 10000;              // 数据集最大行数（安全上限）
const int mineral_dim = 12+1;            // CSV 每行 13 列（12 数据 + 1 id）
const int n_features = mineral_dim - 2;  // 实际用于训练的特征数 = 11

int max_iter = 400;                      // ← 变量！(旧版是 #define 宏)
#define N_ALPHA 10                       // alpha 候选个数：10 个
const double alpha_vals[N_ALPHA] = {0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0};
                                         // f.c 从 6 个扩展到 10 个，步长 0.1

#define N_LAMBDA 30                      // lambda 候选个数：30 个
double lambdas[N_LAMBDA];                // ← 全局数组（旧版是局部临时数组）

int n_repeats = 3;                       // ← 变量！(旧版是 #define 宏)
#define LAMBDA_RATIO 0.001               // lambda 最小值 / 最大值

const iVec2 winsize = {1400, 900};       // 窗口尺寸
const int tabbar_height = 54;            // 顶部导航栏高度（像素）
const int sidebar_width = 360;           // 右侧信息栏宽度（像素）

static const char* feature_names[] = {
    "allelectrons_Total", "density_Total", "allelectrons_Average",
    "val_e_Average", "atomicweight_Average", "ionenergy_Average",
    "el_neg_chi_Average", "R_vdw_element_Average", "R_cov_element_Average",
    "zaratio_Average", "density_Average"
};
```

### 逐行说明

| 行号 | 代码 | 解释 |
|------|------|------|
| 20 | `const int maxcount = 10000;` | 最多读 10000 行，防内存爆炸 |
| 21 | `const int mineral_dim = 12+1;` | 写 `12+1` 而不是 `13`，语义更清晰：12 个数据列 + 1 个 id |
| 22 | `const int n_features = mineral_dim - 2;` | 特征数 = 13 - id - Hardness = 11 |
| 24 | `int max_iter = 400;` | **变量**而非宏，训练完成后可通过 ←/→ 调整 |
| 25–26 | `#define N_ALPHA 10` + `alpha_vals[10]` | **f.c 从 6 个扩展到 10 个**，搜索量从 540 提升到 900 |
| 28–29 | `#define N_LAMBDA 30` + `lambdas[30]` | λ 序列改为**全局数组**，供热力图绘制函数访问 |
| 32 | `int n_repeats = 3;` | **变量**而非宏，训练完成后可通过 ↑/↓ 调整 |
| 33 | `#define LAMBDA_RATIO 0.001` | λ_min = λ_max × 0.001 |
| 35–36 | 窗口尺寸 / 导航栏高度 | 1400×900 像素，54px 顶部导航 |
| 39–44 | `feature_names[]` | 11 个特征名称，在数据视图和预测场景中使用 |

---

## 3. 场景枚举（第 48–55 行）

```c
typedef enum {
    SCENE_COVER = 0,   // 封面
    SCENE_DATA,        // 数据视图（散点图）
    SCENE_TRAIN,       // 训练面板
    SCENE_PREDICT,     // 预测页面
    SCENE_ABOUT,       // 关于页面
    SCENE_COUNT        // 场景总数 = 5
} SceneId;
```

C 语言枚举从 0 开始自动递增。`SCENE_COUNT` 始终是 5，用于导航栏循环和数组分配。

---

## 4. 训练状态枚举（第 59–64 行）

```c
typedef enum {
    TS_IDLE = 0,       // 空闲
    TS_SEARCHING,      // 网格搜索中（每帧推进一格）
    TS_RETRAINING,     // 用最佳参数全集重训练（一次性跑完）
    TS_DONE            // 训练完成
} TrainStatus;
```

**状态机流转**：`IDLE → SEARCHING → RETRAINING → DONE → (Retrain 按钮) → SEARCHING → ...`

---

## 5. AppState 结构体——程序的"大脑"（第 66–113 行）

```c
typedef struct {
    // 数据区
    Dataset ds;                         // 主数据集（特征矩阵 + 目标值）
    linear_Nd_model model;              // 训练好的线性模型
    norm_info nconf;                    // 归一化配置（μ 和 σ）
    row_statistics_info* rownorminfos;  // 每个特征的归一化统计量

    // 训练状态
    TrainStatus train_status;           // 状态机
    double best_alpha;                  // 最佳 alpha
    double best_lambda;                 // 最佳 lambda
    double best_mse;                    // 最佳 MSE

    // 训练过程记录
    double* loss_history;               // 动态数组：每次迭代的损失值
    size_t loss_count;                  // 已记录的点数
    size_t loss_capacity;               // 数组容量

    // 网格搜索中间状态（分帧追踪）
    Dataset search_ds;                  // 搜索用的子集（300 条）
    int search_ai, search_li, search_rp; // 当前搜到哪个 alpha/lambda/重复
    int search_iter;                    // 当前迭代步
    int search_rseed;                   // 随机种子
    double search_mse_acc;              // MSE 累加器
    int search_total;                   // 总格子数
    char search_status[128];            // 状态文本

    // 数据可视化
    int plot_col_x, plot_col_y;         // 散点图 X/Y 轴选哪个特征

    // 预测输入
    double pred_input[11];              // 11 个特征的 double 值
    char pred_input_buf[11][32];        // 每个输入框的字符串缓冲区
    int pred_focus;                     // 当前聚焦的输入框
    double pred_result;                 // 预测结果
    int pred_done;                      // 是否已执行预测

    // 文件路径
    char data_filename[1024];           // CSV 文件路径
    size_t actual_lines;                // 实际行数

    // 字体
    Font font;                          // raylib 字体对象

    // ★ f.c 新增：MSE 热力图数据
    vMatrix mse_grid;                   // 10×30 矩阵，存储每个格子的 MSE
} AppState;
```

### 子结构体说明

| 结构体 | 含义 |
|--------|------|
| `Dataset` | 特征矩阵 `vMatrix` + 目标值数组 `y_reg[]` |
| `vMatrix` | `double*`（一维数组）+ `Mshape{lines, rows}` 模拟二维矩阵 |
| `linear_Nd_model` | `para.k[]`：k[0]=偏置，k[1..11]=各特征权重 |
| `norm_info` | 每个特征的均值 `ave` 和标准差 `stdvar`，用于 Z-score 标准化 |

---

## 6. CSV 读取函数（第 117–192 行）

### getfilelines()（第 118–131 行）——先统计行数

```c
size_t getfilelines(const char* filename) {
    FILE* file = fopen(filename, "r");
    // ...
    size_t i = 0;
    char buf[4096];
    while (!feof(file) && fgets(buf, 4095, file)) i++;
    fclose(file);
    return i;
}
```

**为什么先数行数**：C 语言数组需要先知道大小才能分配内存。先数一遍行数，`Dataset_init` 时就能分配精确大小的矩阵，不浪费内存。

### readcsv_mineraldataset()（第 133–192 行）——核心解析函数

```c
size_t readcsv_mineraldataset(const char* filename, Dataset* dataset) {
    const int dim = mineral_dim;  // = 13
    FILE* file = fopen(filename, "r");

    char linebuf[256];
    fgets(linebuf, sizeof(linebuf), file);  // 跳过标题行

    // 声明 13 个变量，对应 CSV 的 13 列
    double id, Hardness,
           allelectrons_Total, density_Total, ...  // 11 个特征

    size_t i = 0;
    double data_arr[dim];  // 临时数组
    while (!feof(file) && i < maxcount) {
        if (fgets(linebuf, sizeof(linebuf), file) == NULL) break;

        int st = sscanf(linebuf, "%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf",
                        &id, &Hardness, ...  // 13 个变量);
        if (st != dim) continue;  // 解析失败则跳过

        // ★ 关键：data_arr + 2 跳过了 id 和 Hardness
        vMatrix_line_from_arr(dataset->data, data_arr + 2, i);
        dataset->target.y_reg[i] = data_arr[1];  // Hardness 存入目标值
        i++;
    }
    printf("Info: read %zu lines\n", i);
    fclose(file);
    return i;
}
```

**`data_arr + 2` 的指针妙用**：C 语言指针偏移，跳过前 2 个元素（id 和 Hardness），只把 11 个特征写入矩阵。

**解析流程**：
```
CSV 一行: "1,4.5,200.0,25.0,15.0,...,5.0"
  ↓ sscanf 解析 13 个 double
[id=1] [Hardness=4.5] [feat1=200.0] ... [feat11=5.0]
            ↓ y_reg[i]                  ↓ vMatrix 第 i 行 (data_arr+2)
        目标值数组                   特征矩阵
```

---

## 7. 评估辅助函数（第 196–241 行）

### calc_mse_carr()（第 196–202 行）

```c
double calc_mse_carr(const double* a, const double* b, const size_t count) {
    double s = 0.0;
    for (size_t i = 0; i < count; i++)
        s += (a[i] - b[i]) * (a[i] - b[i]);  // 平方误差累加
    return s / count;                           // 取平均
}
```

**MSE = Mean Squared Error**：$\frac{1}{n}\sum(y_i - \hat{y}_i)^2$

### calc_r2_carr()（第 204–214 行）

```c
double calc_r2_carr(const double* y_true, const double* y_pred, const size_t count) {
    double y_bar = 0.0;
    for (size_t i = 0; i < count; i++) y_bar += y_true[i];
    y_bar /= count;

    double ss_res = 0.0, ss_tot = 0.0;
    for (size_t i = 0; i < count; i++) {
        ss_res += (y_true[i] - y_pred[i]) * (y_true[i] - y_pred[i]);
        ss_tot += (y_true[i] - y_bar) * (y_true[i] - y_bar);
    }
    return 1.0 - ss_res / (ss_tot + 1e-12);  // 加极小值防除零
}
```

**R² 定义**：$R^2 = 1 - SS_{res}/SS_{tot}$。**f.c 中 R² 仅保留函数但不显示**，训练面板展示的是 Orig RMSE（原始尺度上的均方根误差）。

### compute_lambda_max()（第 216–233 行）

```c
double compute_lambda_max(const Dataset ds, double alpha) {
    const size_t n = ds.data.shape.lines;
    const size_t p = ds.data.shape.rows;
    // 计算 y 的均值
    double y_bar = 0.0;
    for (size_t i = 0; i < n; i++) y_bar += ds.target.y_reg[i];
    y_bar /= n;

    double lambda_max = 0.0;
    for (size_t j = 0; j < p; j++) {
        double sum_xy = 0.0;
        for (size_t i = 0; i < n; i++) {
            double xi = vMatrix_get(ds.data, (Mposition){i, j});
            sum_xy += xi * (ds.target.y_reg[i] - y_bar);
        }
        double val = fabs(sum_xy) / (double)n;
        if (val > lambda_max) lambda_max = val;
    }
    double effective_alpha = (alpha < 0.01) ? 0.01 : alpha;
    return lambda_max / effective_alpha * 1.01;  // 乘以 1.01 确保覆盖
}
```

**数学来源**：基于 Lasso 的 KKT 条件推导出的临界值。当 $\lambda > \lambda_{\max}$ 时所有系数都为零。乘以 `1.01` 确保第一个 $\lambda$ 略大于理论最大值。

### generate_lambda_sequence()（第 235–241 行）

```c
void generate_lambda_sequence(double* lambdas, size_t n, double lambda_max, double ratio) {
    double lambda_min = lambda_max * ratio;
    for (size_t i = 0; i < n; i++) {
        double t = (double)i / (double)(n - 1);
        lambdas[i] = lambda_max * pow(lambda_min / lambda_max, t);  // 等比数列
    }
}
```

从 $\lambda_{\max}$ 到 $\lambda_{\max} \times 0.001$ 的**等比数列**，在对数尺度上等距取点。这是因为 $\lambda$ 在低端变化更敏感，等比数列能在低端取更多值。

---

## 8. UI 辅助函数（第 245–266 行）

### draw_button()（第 245–254 行）

```c
void draw_button(const char* text, Rectangle bounds, Color normal, Color hover, Color text_col, Font f) {
    bool hov = CheckCollisionPointRec(GetMousePosition(), bounds);
    DrawRectangleRec(bounds, hov ? hover : normal);          // 悬停变色
    DrawRectangleLinesEx(bounds, 1, (Color){60, 60, 60, 255}); // 边框
    Vector2 ts = MeasureTextEx(f, text, 18, 1.0);             // 测量文本尺寸
    DrawTextEx(f, text,                                       // 居中绘制
        (Vector2){bounds.x + (bounds.width - ts.x) / 2,
                  bounds.y + (bounds.height - ts.y) / 2},
        18, 1.0, text_col);
}
```

纯手写按钮：矩形 → 边框 → 居中文本。**没有使用任何 raylib GUI 扩展库**。

### button_clicked()（第 256–258 行）

```c
int button_clicked(Rectangle bounds) {
    return CheckCollisionPointRec(GetMousePosition(), bounds)
        && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);  // 检测松开而非按下
}
```

**设计亮点**：检测鼠标**松开**而非按下——用户按下去后可以反悔（移动鼠标再松开），不会误触发。

### draw_label() / draw_label_sz()（第 260–266 行）

两个辅助函数：前者固定字号 18，后者自定义字号。用 `DrawTextEx` 实现，支持自定义字体。

---

## 9. 导航栏（第 270–295 行）

```c
void draw_nav_bar(SceneId* current, Font f) {
    Rectangle bar = {0, 0, winsize.x, tabbar_height};
    DrawRectangleRec(bar, (Color){45, 45, 50, 255});  // 深色背景

    const char* names[SCENE_COUNT] = {"Home", "Data View", "Train", "Predict", "About"};

    float bw = winsize.x / (float)SCENE_COUNT;  // 每个按钮宽度 = 280px
    for (int i = 0; i < SCENE_COUNT; i++) {
        Rectangle btn = {i * bw, 0, bw, tabbar_height};
        bool hov = CheckCollisionPointRec(GetMousePosition(), btn);
        Color bg = (i == *current)
                       ? (Color){80, 120, 210, 255}        // 当前页 → 蓝色
                       : (hov ? (Color){70, 70, 80, 255}    // 悬停 → 灰色
                              : (Color){45, 45, 50, 255});  // 默认 → 深色
        DrawRectangleRec(btn, bg);
        // ... 居中文本 ...
        if (hov && IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
            *current = (SceneId)i;  // 切换场景
    }
}
```

5 个按钮均分顶部导航栏。当前场景用蓝色高亮，点击其他按钮切换场景。`*current` 是一个指向 `SceneId` 枚举的指针，被主循环的 `switch` 语句使用。

---

## 10. 封面场景（第 299–329 行）

```c
void scene_cover_draw(AppState* state) {
    // 绘制标题（40 号字体）、副标题（20 号）、简介（16 号）、提示文字
    // ...

    if (state->train_status == TS_DONE) {
        // 显示训练完成信息：best_alpha, best_lambda, best_mse
        sprintf(buf, "Model trained: alpha = %.4f, lambda = %.6f, MSE = %.4f", ...);
        DrawTextEx(f, buf, ..., 18, 1.0, GREEN);
    }
}
```

封面只是一个信息展示页。如果模型已经训练过，会额外显示最佳参数和 MSE。

---

## 11. 数据视图场景（第 333–404 行）

```c
void scene_data_draw(AppState* state) {
    const size_t n = state->ds.data.shape.lines;
    if (n == 0) { /* 提示无数据 */ return; }

    // 将 vMatrix 的两列转换为 LVector2 点集，绘制散点图
    LVector2 points = {(Vec2*)calloc(n, sizeof(Vec2)), n};
    vMatrix_row_to_LVector2(state->ds.data, &points,
                           state->plot_col_x, state->plot_col_y);
    PlotScatter(points, plot_pos, plot_sz, "Feature Data (normalized)",
                "Feature", "Feature", uiconf);
    free(points.vector);  // 手动释放！C 语言无 GC

    // 右侧特征选择面板
    draw_label("X axis:", ...);
    if (button_clicked(...) || IsKeyPressed(KEY_LEFT))  // 切换 X 轴
        state->plot_col_x = (state->plot_col_x - 1 + n_features) % n_features;
    draw_label("Y axis:", ...);
    if (button_clicked(...) || IsKeyPressed(KEY_RIGHT)) // 切换 Y 轴
        state->plot_col_y = (state->plot_col_y + 1) % n_features;

    // 数据信息
    sprintf(buf, "samples:  %zu", n);
    sprintf(buf, "features: %d", n_features);
    sprintf(buf, "target:   Mohs Hardness");
    if (state->train_status == TS_DONE)
        sprintf(buf, "model: alpha=%.4f lambda=%.6f", ...);
}
```

**注意 `free()`**：`calloc` 分配的点集必须在每帧用完时释放。如果在 30 FPS 循环中忘了释放，内存会几秒内耗尽。

**X/Y 轴切换**：点标签上的"button_clicked"检测或键盘 ←/→ 键切换。取模运算 `% n_features` 实现循环滚动。

---

## 12. 训练更新函数（第 408–540 行）——核心训练逻辑

### 12.1 状态机入口（第 408–409 行）

```c
void scene_train_update(AppState* state) {
    if (state->train_status == TS_IDLE || state->train_status == TS_DONE) return;
```

**每帧调用一次**，但只在 `TS_SEARCHING` 或 `TS_RETRAINING` 状态下干活。

### 12.2 TS_SEARCHING 状态（第 411–511 行）——f.c 改动详解

**f.c 对搜索过程的 4 个关键改动**：

1. **`max_iter` 和 `n_repeats` 从宏改为变量**，支持运行时调整
2. **α 从 6 个扩展到 10 个**：`{0.1, 0.2, ..., 1.0}`，搜索量 540 → 900
3. **每搜完一个格子，MSE 存入 `mse_grid`**，供热力图实时绘制
4. **记录初始 loss**（参数全零时），让热力图有完整起点

```c
if (state->train_status == TS_SEARCHING) {
    double alpha = alpha_vals[state->search_ai];      // 从 10 个候选中取

    double lmax = compute_lambda_max(state->search_ds, alpha);
    generate_lambda_sequence(lambdas, N_LAMBDA, lmax, LAMBDA_RATIO);
    double lambda = lambdas[state->search_li];

    // ★ 新: 开始时记录初始 loss（全零参数时的 MSE）
    if (state->loss_count == 0) {
        double* out0 = calloc(state->ds.data.shape.lines, sizeof(double));
        if (out0) {
            pred_nd_linear_batch_vMatrix_arr(state->model, state->ds.data, out0);
            state->loss_history[state->loss_count++] =
                calc_mse_carr(state->ds.target.y_reg, out0, state->ds.data.shape.lines);
            free(out0);
        }
    }

    double mse_sum = 0.0;
    for (int rp = 0; rp < n_repeats; rp++) {        // 用变量 n_repeats
        Dataset ds_tr, ds_te;
        Dataset_split(state->search_ds, &ds_tr, &ds_te, 0.2, split_seed);

        for (int it = 0; it < max_iter; it++) {     // 用变量 max_iter
            elasticNet_corrod_drop_iter(&state->model, ds_tr, lambda, alpha);
            // 每轮（最后一次重复）记录 loss
            if (rp == n_repeats - 1 && state->loss_count < state->loss_capacity) {
                double* out = calloc(ds_tr.data.shape.lines, sizeof(double));
                pred_nd_linear_batch_vMatrix_arr(state->model, ds_tr.data, out);
                state->loss_history[state->loss_count++] =
                    calc_mse_carr(ds_tr.target.y_reg, out, ds_tr.data.shape.lines);
                free(out);
            }
        }
        // 测试集 MSE
        double* out = calloc(ds_te.data.shape.lines, sizeof(double));
        pred_nd_linear_batch_vMatrix_arr(state->model, ds_te.data, out);
        mse_sum += calc_mse_carr(ds_te.target.y_reg, out, ds_te.data.shape.lines);
        free(out);
    }

    double ave_mse = mse_sum / n_repeats;
    if (ave_mse < state->best_mse) {
        state->best_mse = ave_mse;
        state->best_alpha = alpha;
        state->best_lambda = lambda;
    }

    // ★ 新: 将 MSE 存入 mse_grid 供绘制热力图
    vMatrix_set(state->mse_grid, (Mposition){state->search_ai, state->search_li}, ave_mse);

    // 推进到下一个格子
    state->search_li++;
    if (state->search_li >= N_LAMBDA) {
        state->search_li = 0;
        state->search_ai++;
        if (state->search_ai >= N_ALPHA) {  // 10 个 α 搜完
            Dataset_free(&state->search_ds);
            memset(&state->search_ds, 0, sizeof(Dataset));
            state->train_status = TS_RETRAINING;
            return;
        }
    }
}
```

**性能分析**：每帧只算一个格子（含 3 次重复 × 400 次坐标下降）。10×30=300 个格子需要 300 帧（约 10 秒）。旧版 6 个 α 时只需 180 帧（约 6 秒）。

### 12.3 TS_RETRAINING 状态（第 513–540 行）——f.c 改动

```c
if (state->train_status == TS_RETRAINING) {
    // ★ 新: 先记录初始 loss
    if (state->loss_count == 0) {
        double* out0 = calloc(state->ds.data.shape.lines, sizeof(double));
        if (out0) {
            pred_nd_linear_batch_vMatrix_arr(state->model, state->ds.data, out0);
            state->loss_history[state->loss_count++] =
                calc_mse_carr(state->ds.target.y_reg, out0, state->ds.data.shape.lines);
            free(out0);
        }
    }
    // 一次性跑完（不分帧，~5ms）
    for (int it = 0; it < max_iter; it++) {
        elasticNet_corrod_drop_iter(&state->model, state->ds,
                                    state->best_lambda, state->best_alpha);
        // 记录损失
        if (state->loss_count < state->loss_capacity) {
            double* out = calloc(state->ds.data.shape.lines, sizeof(double));
            pred_nd_linear_batch_vMatrix_arr(state->model, state->ds.data, out);
            state->loss_history[state->loss_count++] =
                calc_mse_carr(state->ds.target.y_reg, out, state->ds.data.shape.lines);
            free(out);
        }
    }
    state->train_status = TS_DONE;
}
```

### 12.4 训练完成后的键盘配置（f.c 新增，第 607–622 行）

```c
if (state->train_status == TS_DONE) {
    if (IsKeyPressed(KEY_LEFT))  if (max_iter > 1)  max_iter -= 10;
    if (IsKeyPressed(KEY_RIGHT)) max_iter += 10;
    if (IsKeyPressed(KEY_DOWN))  if (n_repeats > 1) n_repeats -= 1;
    if (IsKeyPressed(KEY_UP))    n_repeats += 1;
}
```

| 按键 | 参数 | 变化量 |
|------|------|--------|
| ← | `max_iter` | -10（最小 1） |
| → | `max_iter` | +10 |
| ↑ | `n_repeats` | +1 |
| ↓ | `n_repeats` | -1（最小 1） |

调整后点击 **"Retrain Model"** 即可用新参数重新训练——无需修改代码重新编译。

---

## 13. 训练绘制函数（第 545–838 行）——f.c 核心视觉变化

**f.c 的最大视觉变化：训练场景右侧从手绘损失曲线改为 MSE 网格热力图。**

### 左侧控制面板

```
┌─────────────────────────────────────────────────────┐
│  Training Controls                                  │
│  Dataset: 620 samples, 11 features                  │
│  [Load / Reload Data]                               │
│  max_iter:  400       (训练完成后←/→可调 ±10)        │
│  alphas:    0.1~1.0 step=0.1 (10 个)                 │
│  lambdas:   30/alpha (lambda_max path)              │
│  repeats:   3            (训练完成后↑/↓可调 ±1)       │
│  [Start Training]       ████████░░ 80%              │
│  Search: alpha=0.4 lambda=0.0023 [240/300]          │
│  Best alpha = 0.8000                                │
│  Best lambda = 0.00123456                           │
│  MSE    = 0.234567  (search subset)                 │
│  Full MSE = 0.212345                                │
│  Orig RMSE = 0.5432                                 │
└─────────────────────────────────────────────────────┘
```

**移除的内容**：R² 已注释掉，不再显示。

**新增的内容**：**Orig RMSE**（原始尺度上的均方根误差），通过反归一化计算：

```c
double ave_t = state->nconf._info[n_features].ave;       // 目标值的 μ
double std_t = state->nconf._info[n_features].stdvar;     // 目标值的 σ
double mse_orig = full_mse * std_t * std_t;               // 还原到原始尺度的 MSE
sprintf(buf, "Orig RMSE = %.4f", sqrt(mse_orig));
```

### 右侧 MSE 热力图（f.c 新增）

```c
// f.c 新增：替换旧版手绘损失曲线
Uiconfig uiconf = {state->font, (str){0}, RAYWHITE};

PlotHeatmap_text(state->mse_grid, "", "", "",
    N_ALPHA, N_LAMBDA,
    (iVec2){rx, ry}, (iVec2){rw, rh},
    "grid search", "alpha", "lambda",
    uiconf,
    heatmap_value_to_color_green_red);
```

**热力图解读**：
- **X 轴**：lambda（30 个，从大到小）
- **Y 轴**：alpha（10 个，0.1~1.0）
- **颜色**：绿色 = MSE 低（好），红色 = MSE 高（差）
- **文字**：每个格子显示具体 MSE 值

`heatmap_value_to_color_green_red` 函数将低值映射到绿色、高值映射到红色（与标准的 `red_green` 相反），因为 MSE 越低越好——低 MSE 用绿色"好"颜色更直觉。

---

## 14. 预测场景（第 851–965 行）

### 14.1 输入框绘制（第 851–931 行）

```c
void draw_text_input_box(Rectangle bounds, int focused, Font f) {
    Color c = focused ? (Color){200, 220, 255, 255}  // 聚焦 → 淡蓝
                      : (Color){240, 240, 245, 255}; // 未聚焦 → 浅灰
    DrawRectangleRec(bounds, c);
    DrawRectangleLinesEx(bounds, focused ? 2 : 1,
                         focused ? BLUE : (Color){180, 180, 190, 255});
}
```

### 14.2 网格布局与键盘处理（第 874–931 行）

3 列网格，每列显示一个特征名 + 输入框：

```c
int cols = 3;
float cell_w = 280, cell_h = 56;

for (int i = 0; i < n_features; i++) {
    int col = i % cols;
    int row = i / cols;
    // 绘制特征名 + 输入框
    draw_label(feature_names[i], cx, cy, DARKGRAY, f);
    draw_text_input_box(ibox, i == state->pred_focus, f);

    // 鼠标点击 → 切换焦点
    if (button_clicked(ibox)) state->pred_focus = i;

    // 键盘输入（只处理当前聚焦的框）
    if (i == state->pred_focus) {
        int key = GetCharPressed();
        while (key > 0) {
            // 只接受 0-9, ., -
            if ((key >= '0' && key <= '9') || key == '.' || key == '-') {
                if (key == '-' && len == 0) { /* 负号只能在开头 */ }
                else if (key == '.' && strchr(buf, '.')) { /* 已有小数点，拒绝 */ }
                else { buf[len++] = (char)key; buf[len] = '\0'; }
                state->pred_input[i] = atof(buf);
            }
            key = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE)) { /* 删除最后一个字符 */ }
        if (IsKeyPressed(KEY_TAB)) { /* 跳到下一个输入框 */ }
    }
}
```

**输入过滤规则**：
- 负号 `-`：只能在字符串最前面
- 小数点 `.`：只能出现一次（拒绝 `3.5.2`）
- 每次按键立即 `atof()` 同步到 `pred_input[i]`

### 14.3 执行预测（第 939–950 行）

```c
if (button_clicked(pred_btn)) {
    double normed[11];
    for (int i = 0; i < n_features; i++) {
        double a = state->nconf._info[i].ave;      // 训练时的均值 μ
        double s = state->nconf._info[i].stdvar;   // 训练时的标准差 σ
        normed[i] = (s > 1e-12) ? (state->pred_input[i] - a) / s : 0.0;
    }
    double pred_norm = pred_nd_linear_arr(state->model, normed, n_features);
    state->pred_result = denorm_prediction_Zscore(pred_norm, state->nconf, n_features);
    state->pred_done = 1;
}
```

**三步预测流程**：
1. 用训练集 μ/σ 做 Z-score 归一化
2. 调用 `pred_nd_linear_arr` 在归一化空间预测
3. 用 `denorm_prediction_Zscore` 反归一化回原始莫氏硬度

**关键原则**：始终使用**训练时记录的统计量**（`nconf._info`）进行归一化/反归一化，不能重新计算。

---

## 15. 关于场景（第 969–1009 行）

纯文本展示：项目标题、作者（hjx, wzh, skl）、课程信息、技术栈描述、数据集来源等。

---

## 16. 应用初始化与清理（第 1030–1069 行）

### app_init()（第 1030–1061 行）

```c
void app_init(AppState* state) {
    memset(state, 0, sizeof(AppState));              // 清空所有字段

    resolve_data_path(state->data_filename, ...);     // 自动搜索 CSV 路径
    state->plot_col_x = 0;
    state->plot_col_y = 1;

    // 为 11 个输入框设置默认值
    double defaults[11] = {200.0, 25.0, 15.0, 4.0, 30.0, 10.0, 2.5, 1.8, 1.0, 0.5, 5.0};
    for (int i = 0; i < 11; i++) {
        state->pred_input[i] = defaults[i];
        snprintf(state->pred_input_buf[i], 32, "%.2f", defaults[i]);
    }

    // 加载 Cascadia Code 字体（搜索多个路径）
    state->font = GetFontDefault();  // 默认字体作为后备
    const char* candidates[] = { /* 多个字体路径 */ };
    for (int fi = 0; candidates[fi]; fi++)
        if (FileExists(candidates[fi])) {
            state->font = LoadFontEx(candidates[fi], 64, 0, 250);
            break;
        }
}
```

**`resolve_data_path()`** 自动搜索两个位置：
1. 可执行文件所在目录的 `data/` 子目录
2. 当前工作目录的 `ourproj/data/` 子目录

### app_cleanup()（第 1063–1069 行）

```c
void app_cleanup(AppState* state) {
    if (state->ds.data.data) Dataset_free(&state->ds);
    if (state->search_ds.data.data) Dataset_free(&state->search_ds);
    if (state->model.para.k) free(state->model.para.k);
    if (state->rownorminfos) free(state->rownorminfos);
    if (state->loss_history) free(state->loss_history);
    // ★ f.c 新增：释放 mse_grid
    if (state->mse_grid.data) vMatrix_free(&state->mse_grid);
}
```

**C 语言内存管理铁律**：每个 `calloc`/`malloc` 必须有对应的 `free`，否则内存泄漏。

---

## 17. main() 主函数（第 1073–1119 行）

```c
int main() {
    srand((unsigned int)time(NULL));

    InitWindow(winsize.x, winsize.y, "Elastic Net — Mohs Hardness Predictor");
    SetTargetFPS(30);

    AppState state;
    app_init(&state);

    SceneId current_scene = SCENE_COVER;

    while (!WindowShouldClose()) {
        scene_train_update(&state);   // 每帧推进一格训练

        BeginDrawing();
        ClearBackground(RAYWHITE);

        draw_nav_bar(&current_scene, state.font);

        switch (current_scene) {
            case SCENE_COVER:   scene_cover_draw(&state);   break;
            case SCENE_DATA:    scene_data_draw(&state);    break;
            case SCENE_TRAIN:   scene_train_draw(&state);   break;
            case SCENE_PREDICT: scene_predict_draw(&state); break;
            case SCENE_ABOUT:   scene_about_draw(&state);   break;
        }

        EndDrawing();
    }

    app_cleanup(&state);
    CloseWindow();
    return 0;
}
```

**主循环时序**（以 900 次搜索为例）：

```
帧 000-001: 封面绘制（用户浏览封面）
帧 002-...: 用户点击 "Train" → "Start Training"
帧 N+0:     scene_train_update() 格子1 (alpha=0.1, lambda[0])
帧 N+1:     scene_train_update() 格子2 (alpha=0.1, lambda[1])
...
帧 N+299:   scene_train_update() 格子300 → 切换到 TS_RETRAINING
帧 N+300:   scene_train_update() 全集重训练（一次性 ~5ms）
帧 N+301:   训练完成，显示结果
```

**为什么 30 FPS 而不是 60**：
- 30 FPS 足够流畅，给每帧留出更多时间跑训练格子
- 避免了 C 语言桌面应用的"假死"问题

---

## 18. 依赖的外部库函数

| 函数 | 所在文件 | 作用 |
|------|----------|------|
| `Dataset_init` / `free` | `utils/dataset.c` | 数据集创建/释放 |
| `Dataset_norm_Zscore` | `utils/dataset.c` | 特征 Z-score 归一化 |
| `Dataset_target_norm_Zscore` | `utils/dataset.c` | 目标值 Z-score 归一化 |
| `Dataset_split` | `utils/dataset.c` | 训练/测试集划分 |
| `denorm_prediction_Zscore` | `utils/dataset.c` | 预测值反归一化 |
| `vMatrix_init` / `get` / `set` / `free` | `utils/matrix.c` | 矩阵基本操作 |
| `vMatrix_line_from_arr` | `utils/matrix.c` | 数组写入矩阵行 |
| `vMatrix_row_to_LVector2` | `utils/matrix.c` | 矩阵列转点集（绘图用） |
| `elasticNet_corrod_drop_iter` | `utils/regression.c` | 弹性网络坐标下降一次迭代 |
| `pred_nd_linear_arr` | `utils/regression.c` | 单样本线性预测 |
| `pred_nd_linear_batch_vMatrix_arr` | `utils/regression.c` | 批量预测（整个矩阵） |
| `PlotScatter` | `utils/plot.c` | 散点图绘制 |
| `PlotHeatmap_text` | `utils/plot.c` | **f.c 新增**：带数值的 MSE 热力图 |
| `heatmap_value_to_color_green_red` | `utils/plot.c` | **f.c 新增**：绿色(低)→红色(高)配色 |

---

## 19. 编译和构建

```bash
make opb      # 在项目根目录编译 f.c 目标
```

编译器命令（参考 Makefile）：

```bash
clang -o opb ourproj/f.c \
    utils/dataset.c utils/matrix.c utils/regression.c \
    utils/smath.c utils/plot.c utils/func.c utils/random.c \
    utils/knn.c utils/util.c \
    -I. -Iutils -Iinclude -Itinyfiledialogs \
    -Llib -lraylib -lgdi32 -lwinmm -lcomdlg32 -lole32
```

**依赖说明**：所有 `utils/*.c` 文件必须一起编译并链接，因为它们之间以及和 `f.c` 之间有交叉引用（如 `regression.c` 用了 `matrix.c` 的 `vMatrix_get`）。