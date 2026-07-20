# ourproj/c.c 逐行解读

> 本文档逐行（或逐段）解释 `ourproj/c.c` 的每一行代码在做什么。
> 面向想理解这个机器学习程序内部细节的读者。

---

## 1. 文件头：包含的其他库（第 1–17 行）

```c
#include <float.h>     // 提供 DBL_MAX（double 能表示的最大值）
#include <math.h>      // 数学函数：fabs(), pow(), sqrt(), isfinite() 等
#include <stddef.h>    // 基础类型：size_t（无符号整数，用于数组长度）
#include <stdio.h>     // 标准 I/O：printf(), sprintf(), FILE 操作
#include <stdlib.h>    // 通用工具：malloc(), calloc(), free(), atof(), srand()
#include <time.h>      // 时间函数：time(NULL) 获取当前秒数，用作随机种子
#include <string.h>    // 字符串处理：memset(), memcpy(), strlen(), snprintf()

#include "raylib.h"    // 图形库：窗口、绘图、字体、键盘/鼠标输入

// 项目自带的工具模块
#include "dataset.h"   // Dataset 结构体、归一化、数据集划分
#include "matrix.h"    // vMatrix 结构体（二维矩阵）及相关操作
#include "plot.h"      // 绘图函数（如散点图 PlotScatter）
#include "regression.h"// 线性回归、弹性网络坐标下降
#include "smath.h"     // Vec2、iVec2、LVector2 等基础类型
```

**这些头文件的作用**：它们就像程序的"工具箱说明书"——告诉编译器有哪些函数和结构体可以用。实际干活的是对应的 `.c` 文件。

---

## 2. 配置常量（第 19–32 行）

```c
const int maxcount = 10000;               // 数据集最大行数（安全上限）
const int mineral_dim = 12+1;             // CSV 每行的列数（13列）
const int n_features = mineral_dim - 2;   // 特征数 = 11（去掉 id 和 Hardness 列）

#define MAX_ITER 400     // 每轮训练的最大迭代次数
#define N_ALPHA 6        // alpha 超参数的候选个数
#define N_LAMBDA 30      // lambda 超参数的候选个数
#define N_REPEATS 3      // 每组超参数重复实验的次数
#define LAMBDA_RATIO 0.001  // lambda 最小值与最大值的比例

const iVec2 winsize = {1400, 900};  // 窗口宽 × 高（像素）
const int tabbar_height = 54;       // 顶部导航栏高度
const int sidebar_width = 360;      // 右侧信息栏宽度

static const char* feature_names[] = {
    "allelectrons_Total", "density_Total", "allelectrons_Average",
    "val_e_Average", "atomicweight_Average", "ionenergy_Average",
    "el_neg_chi_Average", "R_vdw_element_Average", "R_cov_element_Average",
    "zaratio_Average", "density_Average"
};
```

### 逐行说明

| 行号    | 代码                                        | 解释                                                           |
| ----- | ----------------------------------------- | ------------------------------------------------------------ |
| 20    | `const int maxcount = 10000;`             | 设定数据集最多读 10000 行，防止内存爆炸                                      |
| 21    | `const int mineral_dim = 12+1;`           | CSV 每行有 13 个数字。写 `12+1` 而不是 `13`，是为了让人知道"12 个数据列 + 1 个 id 列" |
| 22    | `const int n_features = mineral_dim - 2;` | 真正用于训练的特征数：13 列去掉 id（第1列）和硬度值（第2列）= 11 个特征                   |
| 24    | `#define MAX_ITER 400`                    | **宏常量**：每轮坐标下降迭代 400 步。宏在编译时被原地替换成数字 400                     |
| 25–28 | 宏常量                                       | 分别定义搜索网格的大小（6 个 × 30 个 × 3 次重复）和 λ 的衰减率                      |
| 30    | `const iVec2 winsize = {1400, 900};`      | `iVec2` 是自定义类型，存两个整数 `x` 和 `y`。窗口宽 1400、高 900 像素             |
| 34–39 | `feature_names[]`                         | 11 个特征的**名称字符串数组**。`static` 表示只在当前文件内可见，`const` 表示不会修改       |

---

## 3. 场景枚举（第 43–50 行）

```c
typedef enum {
    SCENE_COVER = 0,    // 封面/首页
    SCENE_DATA,         // 数据视图（散点图）
    SCENE_TRAIN,        // 训练面板
    SCENE_PREDICT,      // 预测页面
    SCENE_ABOUT,        // 关于页面
    SCENE_COUNT         // 场景总数（5 个）
} SceneId;
```

**枚举（enum）**：C 语言中定义一组整型常量的方式。`SCENE_COVER` 自动赋值为 0，后面依次递增为 1、2、3、4。`SCENE_COUNT` 的值就是 5（场景总数）。

---

## 4. 训练状态枚举（第 54–59 行）

```c
typedef enum {
    TS_IDLE = 0,        // 空闲（还没开始训练）
    TS_SEARCHING,       // 网格搜索中
    TS_RETRAINING,      // 用最优参数在全集上重新训练
    TS_DONE             // 训练完成
} TrainStatus;
```

**状态机**：程序用这个枚举记录**训练进行到哪一步了**。各状态的转换关系如下：

```mermaid
graph LR
    IDLE --> SEARCHING
    SEARCHING --> RETRAINING
    RETRAINING --> DONE
    DONE --> SEARCHING
```

---

## 5. AppState 结构体——程序的"大脑"（第 61–105 行）

```c
typedef struct {
    // 已加载的数据
    Dataset ds;
    linear_Nd_model model;
    norm_info nconf;
    row_statistics_info* rownorminfos;

    // 训练状态
    TrainStatus train_status;
    double best_alpha;
    double best_lambda;
    double best_mse;

    // 训练过程记录（用于画损失曲线）
    double* loss_history;
    size_t loss_count;
    size_t loss_capacity;

    // 网格搜索中间状态
    Dataset search_ds;
    int search_ai, search_li, search_rp;
    int search_iter;
    int search_rseed;
    double search_mse_acc;
    int search_total;
    char search_status[128];

    // 数据可视化
    int plot_col_x;
    int plot_col_y;

    // 预测输入
    double pred_input[11];
    char pred_input_buf[11][32];
    int pred_focus;
    double pred_result;
    int pred_done;

    // 文件路径
    char data_filename[1024];
    size_t actual_lines;

    // 字体
    Font font;
} AppState;
```

### 每组字段的作用

**数据区（ds, model, nconf, rownorminfos）**：保存从 CSV 读来的原始数据、训练好的模型系数、以及归一化用的统计数据。`norm_info` 里记录了每个特征的均值（ave）和标准差（stdvar），用于 Z-score 标准化和反标准化。

**训练状态区（train_status ~ best_mse）**：记录当前训练阶段。其中 `best_mse` 初始设为 `DBL_MAX`（double 最大值），第一次遇到任何有效的 MSE 就会更新。

**损失曲线区（loss_history ~ loss_capacity）**：记录每次迭代的损失值。`double*` 表示动态分配的数组（用 `calloc` 在堆上分配），大小在开始训练时才确定。

**网格搜索状态区（search_ds ~ search_total）**：因为网格搜索是分帧进行的（每帧只算一个格子），这些变量记住了"上次算到哪了"。

**数据可视化区（plot_col_x, plot_col_y）**：记录数据视图中散点图的 X 轴和 Y 轴分别对应哪个特征（索引 0–10）。

**预测输入区（pred_input ~ pred_done）**：`pred_input[11]` 存 11 个 double 数值，`pred_input_buf[11][32]` 存对应的字符串（用户键盘输入的内容）。`pred_focus` 表示当前哪个输入框被选中（高亮显示，接收键盘输入）。`pred_done` 记录是否已经算过一次预测（控制预测结果显示/隐藏）。

**文件路径区（data_filename, actual_lines）**：CSV 文件的完整路径和实际读取到的样本行数。

---

## 6. CSV 读取函数（第 108–183 行）

### getfilelines() — 统计文件行数（第 109–122 行）

```c
size_t getfilelines(const char* filename) {
    FILE* file = fopen(filename, "r");    // 打开文件（只读）
    if (file == NULL) {                    // 打开失败
        perror("fopen");                    // 打印错误信息
        return 0;
    }
    size_t i = 0;
    char buf[4096];
    while (!feof(file) && fgets(buf, 4095, file)) {
        i++;                                // 逐行计数
    }
    fclose(file);                           // 关闭文件
    return i;
}
```

**作用**：先快速扫一遍 CSV 文件有多少行，以便后面动态分配正确大小的矩阵。

| 关键点 | 解释 |
|--------|------|
| `fopen(filename, "r")` | 打开文件，`"r"` 表示只读模式 |
| `fgets(buf, 4095, file)` | 每次读一行（最多 4095 个字符），存入 `buf` |
| `feof(file)` | 检查是否读到文件末尾 |
| 为什么先数行数 | 因为 C 的数组需要先知道大小才能分配内存 |

---

### readcsv_mineraldataset() — 读取并解析 CSV（第 124–183 行）

```c
size_t readcsv_mineraldataset(const char* filename, Dataset* dataset) {
    const int dim = mineral_dim;  // = 13
    FILE* file = fopen(filename, "r");
    // ...省略错误处理...

    char linebuf[256];
    fgets(linebuf, sizeof(linebuf), file);  // 读掉表头行（不解析）

    // 声明13个double变量
    double id, Hardness,
           allelectrons_Total, density_Total, ...
           // ... 11个特征

    size_t i = 0;
    double data_arr[dim];                  // 临时数组
    while (!feof(file) && i < maxcount) {
        if (fgets(linebuf, sizeof(linebuf), file) == NULL) break;

        int st = sscanf(linebuf, "%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf",
                        &id, &Hardness, ...);
                        // 用 sscanf 把一行字符串解析成13个double

        if (st != dim) { ... continue; }   // 解析失败则跳过

        data_arr[0] = id;
        data_arr[1] = Hardness;
        // ... 赋值 11 个特征到 data_arr[2]~data_arr[12]

        // 把 11 个特征写入矩阵的第 i 行
        vMatrix_line_from_arr(dataset->data, data_arr + 2, i);
        // 把硬度值存入目标值数组
        dataset->target.y_reg[i] = data_arr[1];
        i++;
    }
    printf("Info: read %zu lines\n", i);
    fclose(file);
    return i;
}
```

**解析流程**：

```
CSV 一行（字符串）:
  "1,4.5,200.0,25.0,15.0,4.0,30.0,10.0,2.5,1.8,1.0,0.5,5.0"
   ↓ sscanf() 按逗号分隔解析
13 个 double 值:
  [id=1] [Hardness=4.5] [feat1=200.0] [feat2=25.0] ... [feat11=5.0]
   ↓
  vMatrix 矩阵:           →  目标值数组:
  [feat1 feat2 ... feat11]   [Hardness]
  [200.0  25.0  ... 5.0  ]   [4.5]
  [下一行...             ]   [下一行的硬度...]
```

**关键点**：`vMatrix_line_from_arr(dataset->data, data_arr + 2, i)` 中的 `data_arr + 2` 是**指针偏移**——从 `data_arr` 的第 3 个元素（索引 2）开始，只把 11 个特征值写入矩阵，跳过了 id 和 Hardness。

---

## 7. 评估辅助函数（第 186–232 行）

### calc_mse_carr() — 计算均方误差（第 187–193 行）

```c
double calc_mse_carr(const double* a, const double* b, const size_t count) {
    double s = 0.0;
    for (size_t i = 0; i < count; i++) {
        s += (a[i] - b[i]) * (a[i] - b[i]);  // 逐项计算 (真实值-预测值)²
    }                                          // 并累加
    return s / count;                           // 取平均
}
```

**MSE 定义**：$\text{MSE} = \frac{1}{n} \sum_{i=1}^{n} (y_i - \hat{y}_i)^2$

`a` 是真实值数组，`b` 是预测值数组。两两相减→平方→累加→取平均。

---

### calc_r2_carr() — 计算决定系数 R²（第 195–205 行）

```c
double calc_r2_carr(const double* y_true, const double* y_pred, const size_t count) {
    double y_bar = 0.0;
    for (size_t i = 0; i < count; i++) y_bar += y_true[i];
    y_bar /= count;                          // 计算真实值的均值 ȳ

    double ss_res = 0.0, ss_tot = 0.0;
    for (size_t i = 0; i < count; i++) {
        ss_res += (y_true[i] - y_pred[i]) * (y_true[i] - y_pred[i]);  // 残差平方和
        ss_tot += (y_true[i] - y_bar) * (y_true[i] - y_bar);          // 总平方和
    }
    return 1.0 - ss_res / (ss_tot + 1e-12);  // R² = 1 - SS_res/SS_tot
}
```

**R² 定义**：$R^2 = 1 - \frac{\sum (y_i - \hat{y}_i)^2}{\sum (y_i - \bar{y})^2}$

`+ 1e-12` 是防止除以零（当所有 y 值相同时分母为 0）。

---

### compute_lambda_max() — 计算 λ 的最大值（第 207–223 行）

```c
double compute_lambda_max(const Dataset ds, double alpha) {
    const size_t n = ds.data.shape.lines;  // 样本数
    const size_t p = ds.data.shape.rows;   // 特征数
    double y_bar = 0.0;
    for (size_t i = 0; i < n; i++) y_bar += ds.target.y_reg[i];
    y_bar /= n;                             // 目标值的均值 ȳ

    double lambda_max = 0.0;
    for (size_t j = 0; j < p; j++) {       // 对每个特征
        double sum_xy = 0.0;
        for (size_t i = 0; i < n; i++) {   // 对所有样本
            double xi = vMatrix_get(ds.data, (Mposition){i, j});  // 取 x_ij
            sum_xy += xi * (ds.target.y_reg[i] - y_bar);          // Σ x_ij × (y_i - ȳ)
        }
        double val = fabs(sum_xy) / (double)n;   // 取绝对值、除以 n
        if (val > lambda_max) lambda_max = val;   // 记录最大值
    }
    double effective_alpha = (alpha < 0.01) ? 0.01 : alpha;
    return lambda_max / effective_alpha * 1.01;   // 除以 α，再乘 1.01 确保覆盖
}
```

**理论来源**：对于 Lasso（α=1），当 λ 大于某个阈值时所有系数都会被压缩到零。这个阈值就是 $\lambda_{\max} = \frac{1}{n} \max_j | \sum_i x_{ij} (y_i - \bar{y}) |$。乘以 1.01 是为了让第一个 λ 略大于理论最大值，确保从"全部为零"的状态开始搜索。

---

### generate_lambda_sequence() — 生成 λ 序列（第 226–232 行）

```c
void generate_lambda_sequence(double* lambdas, size_t n, double lambda_max, double ratio) {
    double lambda_min = lambda_max * ratio;         // 最小值 = 最大值 × 0.001
    for (size_t i = 0; i < n; i++) {
        double t = (double)i / (double)(n - 1);     // 0.0 → 1.0
        lambdas[i] = lambda_max * pow(lambda_min / lambda_max, t);  // 等比插值
    }
}
```

生成从 `lambda_max` 到 `lambda_max × 0.001` 的**等比数列**（共 30 个）。等比意味着在**对数尺度上等距**，这是 Lasso/弹性网络超参数搜索的常见做法——因为 λ 的效应在低端变化更快，等比数列能在低端取更多样值。

---

## 8. UI 辅助函数（第 235–266 行）

### draw_button() — 绘制按钮（第 236–245 行）

```c
void draw_button(const char* text, Rectangle bounds, Color normal, Color hover, Color text_col, Font f) {
    bool hov = CheckCollisionPointRec(GetMousePosition(), bounds);  // 鼠标是否在按钮区域内？
    DrawRectangleRec(bounds, hov ? hover : normal);  // 悬停时用高亮色，否则用正常色
    DrawRectangleLinesEx(bounds, 1, (Color){60, 60, 60, 255});  // 画边框（深灰色）
    Vector2 ts = MeasureTextEx(f, text, 18, 1.0);    // 测量文本的宽度和高度
    DrawTextEx(f, text,
        (Vector2){bounds.x + (bounds.width - ts.x) / 2,    // 水平居中
                  bounds.y + (bounds.height - ts.y) / 2},   // 垂直居中
        18, 1.0, text_col);
}
```

**没有用 raylib 的 GUI 模块**，手动绘制按钮：画矩形背景 + 画边框 + 居中文本。悬停检测用 `CheckCollisionPointRec`（检查鼠标位置是否在矩形内）。

### button_clicked() — 检测按钮点击（第 247–249 行）

```c
int button_clicked(Rectangle bounds) {
    return CheckCollisionPointRec(GetMousePosition(), bounds)
        && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);  // 鼠标左键刚松开
}
```

**注意**：检测的是**松开**（`MOUSE_BUTTON_RELEASED`）而不是按下（`PRESSED`），这样用户体验更好——用户可以按下按钮后反悔移开鼠标，不会误触。

---

## 9. 导航栏（第 260–295 行）

```c
void draw_nav_bar(SceneId* current, Font f) {
    Rectangle bar = {0, 0, winsize.x, tabbar_height};  // 顶部横条
    DrawRectangleRec(bar, (Color){45, 45, 50, 255});    // 深色背景

    const char* names[SCENE_COUNT] = {"Home", "Data View", "Train", "Predict", "About"};

    float bw = winsize.x / (float)SCENE_COUNT;  // 每个按钮宽度 = 1400/5 = 280
    for (int i = 0; i < SCENE_COUNT; i++) {
        Rectangle btn = {i * bw, 0, bw, tabbar_height};  // 第 i 个按钮的位置
        bool hov = CheckCollisionPointRec(GetMousePosition(), btn);
        Color bg = (i == *current) ? (Color){80, 120, 210, 255}  // 当前场景 → 蓝色
                 : (hov ? (Color){70, 70, 80, 255}                // 悬停 → 亮灰色
                        : (Color){45, 45, 50, 255});              // 默认 → 深灰色
        DrawRectangleRec(btn, bg);
        // ... 居中绘制按钮文本 ...
        if (hov && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
            *current = (SceneId)i;  // 点击切换场景
        }
    }
}
```

**场景切换就是改 `current` 指针**：导航栏绘制时检测鼠标点击，如果点中了第 i 个按钮，就把 `*current` 改成 `i`。主循环的 `switch (current_scene)` 自然就会绘制不同的内容。

**当前激活的场景**用蓝色 `{80, 120, 210}` 高亮，点击后立即切换绘制内容——无需额外状态管理。

---

## 10. 封面场景（第 297–328 行）

```c
void scene_cover_draw(AppState* state) {
    // 绘制大标题（40号字体，居中）
    // 绘制副标题（20号字体，居中）
    // 绘制简介（16号字体，居中）
    // 绘制提示文字

    if (state->train_status == TS_DONE) {
        // 若模型已训练，显示最佳超参数和 MSE
        sprintf(buf, "Model trained: alpha = %.4f, lambda = %.6f, MSE = %.4f", ...);
        // 绘制绿色文字
    }
}
```

**纯信息展示**：如果模型已经训练好，封面会额外显示"Model trained"提示和最佳参数——这是用户重新打开程序时快速了解模型状态的方式。

---

## 11. 数据视图场景（第 330–404 行）

```c
void scene_data_draw(AppState* state) {
    const size_t n = state->ds.data.shape.lines;  // 样本数

    if (n == 0) {
        draw_label_sz("No data loaded.", 20, tabbar_height + 20, 20, GRAY, f);
        return;  // 没有数据就提示并返回
    }

    // 把 vMatrix 的两列转成 LVector2（点集），然后调用 PlotScatter 画散点图
    LVector2 points = {(Vec2*)calloc(n, sizeof(Vec2)), n};
    vMatrix_row_to_LVector2(state->ds.data, &points,
                            state->plot_col_x, state->plot_col_y);
    PlotScatter(points, plot_pos, plot_sz, "Feature Data (normalized)",
                "Feature", "Feature", uiconf);
    free(points.vector);  // 用完释放

    // 右侧：特征选择器 + 数据信息
    // ...
    if (button_clicked(...) || IsKeyPressed(KEY_LEFT))  // 点击或按←切换X轴
    if (button_clicked(...) || IsKeyPressed(KEY_RIGHT)) // 点击或按→切换Y轴
}
```

**数据可视化**：右侧显示数据信息（样本数、特征数、目标名、模型参数），中间是大散点图。用户可以自由切换 X/Y 轴的特征，探索不同特征与硬度的关系。

**为什么需要 `free()`**：C 语言不会自动回收内存。`calloc` 分配的内存必须手动 `free`，否则会造成**内存泄漏**。

---

## 12. 训练更新函数（第 406–514 行）——核心训练逻辑

### 12.1 状态机入口（第 408–409 行）

```c
void scene_train_update(AppState* state) {
    if (state->train_status == TS_IDLE || state->train_status == TS_DONE) return;
    // 空闲或已完成 → 没什么要更新的
```

**每帧调用一次**，但只在 `TS_SEARCHING` 或 `TS_RETRAINING` 状态下干活。

### 12.2 TS_SEARCHING 状态：网格搜索（第 411–495 行）

```c
const double alpha_vals[6] = {0.1, 0.2, 0.4, 0.6, 0.8, 1.0};
double alpha = alpha_vals[state->search_ai];  // 当前要搜的 alpha

double lmax = compute_lambda_max(state->search_ds, alpha);  // 计算当前 alpha 下的 λ_max
double lambdas[N_LAMBDA];                                    // 临时数组
generate_lambda_sequence(lambdas, N_LAMBDA, lmax, LAMBDA_RATIO);
double lambda = lambdas[state->search_li];                   // 当前要搜的 lambda

// 400次坐标下降迭代
for (int it = 0; it < MAX_ITER; it++) {
    elasticNet_corrod_drop_iter(&state->model, ds_tr, lambda, alpha);
    // 每 20 次迭代记录一次损失（画曲线用）
    if (rp == N_REPEATS - 1 && it % 20 == 0 && ...) {
        // 计算当前 MSE，存入 loss_history
    }
}

// 在测试集上评估
double* out = (double*)calloc(ds_te.data.shape.lines, sizeof(double));
pred_nd_linear_batch_vMatrix_arr(state->model, ds_te.data, out);
mse_sum += calc_mse_carr(ds_te.target.y_reg, out, ds_te.data.shape.lines);

// 3 次重复取平均
double ave_mse = mse_sum / N_REPEATS;
if (ave_mse < state->best_mse) {  // 比当前最好还要好 → 更新
    state->best_mse = ave_mse;
    state->best_alpha = alpha;
    state->best_lambda = lambda;
}

// 前进到下一个格子
state->search_li++;
if (state->search_li >= N_LAMBDA) {
    state->search_li = 0;
    state->search_ai++;
    if (state->search_ai >= N_ALPHA) {
        // 所有格子搜完 → 切换到 TS_RETRAINING
        Dataset_free(&state->search_ds);             // 释放子集数据
        memset(&state->search_ds, 0, sizeof(Dataset));  // 清空
        state->train_status = TS_RETRAINING;
        return;
    }
}
```

**每帧只算一个格子**，所以搜索完 6×30=180 个格子需要 180 帧。30FPS 下大约 6 秒完成搜索。

**为什么重复 3 次**：单次训练/测试集划分可能运气好或差（恰好把简单样本分到测试集），3 次重复取平均能减少随机波动的影响。

### 12.3 TS_RETRAINING 状态：全数据重训练（第 497–514 行）

```c
if (state->train_status == TS_RETRAINING) {
    for (int it = 0; it < MAX_ITER; it++) {
        elasticNet_corrod_drop_iter(&state->model, state->ds,  // 用全部数据
                                    state->best_lambda, state->best_alpha);
        if (it % 10 == 0 && ...) {
            // 每隔 10 次记录一次损失（画曲线）
        }
    }
    state->train_status = TS_DONE;
    snprintf(state->search_status, sizeof(state->search_status), "Training complete!");
}
```

**一次性跑完**（不分帧），因为全数据上跑 400 次坐标下降只需 ~5ms，不会卡界面。

---

## 13. 训练绘制函数（第 516–762 行）

左侧是控制面板：

```text
┌─────────────────────────────────────────────────────┐
│  Training Controls                                  │
│  Dataset: 620 samples, 11 features                  │
│  [Load / Reload Data]                               │
│  max_iter:  400                                     │
│  alphas:    0.1 0.2 0.4 0.6 0.8 1.0                 │
│  lambdas:   30/alpha (lambda_max path)              │
│  repeats:   3 (on subset)                           │
│  [Start Training]       ████████░░ 80%              │
│  Search: alpha=0.4 lambda=0.0023 [120/180]          │
│  Best alpha = 0.8000                                │
│  Best lambda = 0.001234                             │
│  MSE    = 0.234567  (search subset)                 │
│  Full MSE = 0.212345                                │
│  Full R^2  = 0.8765                                 │
│  Orig RMSE = 0.5432                                 │
└─────────────────────────────────────────────────────┘
```

右侧是训练损失曲线图（第 714–761 行），手动绘制坐标轴和数据线：

```c
if (state->loss_count > 1) {
    // 计算 loss 的最小值和最大值（用于缩放）
    double loss_min = INFINITY, loss_max = -INFINITY;
    for (size_t i = 0; i < state->loss_count; i++) {
        if (isfinite(state->loss_history[i])) {
            if (state->loss_history[i] < loss_min) loss_min = ...;
        }
    }
    // 画坐标轴（两根黑线）
    DrawLine(rx, ry + rh, rx + rw, ry + rh, BLACK);  // X 轴
    DrawLine(rx, ry, rx, ry + rh, BLACK);             // Y 轴
    // 逐段画蓝色折线
    for (size_t i = 1; i < state->loss_count; i++) {
        float x1 = rx + (i-1)/(count-1) * rw;   // 第 i-1 个点的屏幕 X 坐标
        float y1 = ry + rh - (loss[i-1] - min) / range * rh;  // 屏幕 Y 坐标
        float x2 = rx + i/(count-1) * rw;       // 第 i 个点的屏幕 X 坐标
        float y2 = ry + rh - (loss[i] - min) / range * rh;    // 屏幕 Y 坐标
        DrawLineEx((Vector2){x1, y1}, (Vector2){x2, y2}, 2, BLUE);
    }
}
```

**损失曲线**：横轴是迭代次数，纵轴是 MSE。曲线下降说明模型在收敛。

---

## 14. 预测场景（第 764–887 行）

### 14.1 文本输入框（第 766–771 行）

```c
void draw_text_input_box(Rectangle bounds, int focused, Font f) {
    Color c = focused ? (Color){200, 220, 255, 255}  // 聚焦 → 淡蓝色背景
                      : (Color){240, 240, 245, 255};  // 未聚焦 → 浅灰色
    DrawRectangleRec(bounds, c);
    DrawRectangleLinesEx(bounds, focused ? 2 : 1,
                         focused ? BLUE : (Color){180, 180, 190, 255});
}
```

聚焦的输入框用**蓝色边框**和**淡蓝背景**高亮显示。

### 14.2 绘制和交互（第 773–887 行）

```c
// 3 列网格布局，每个输入框展示一个特征
int cols = 3;
float cell_w = 280, cell_h = 56;
float start_x = px, start_y = py;

for (int i = 0; i < n_features; i++) {
    int col = i % cols;      // 第几列
    int row = i / cols;      // 第几行
    float cx = start_x + col * (cell_w + 20);
    float cy = start_y + row * (cell_h + 10);

    draw_label(feature_names[i], cx, cy, DARKGRAY, f);  // 特征名
    draw_text_input_box(ibox, i == state->pred_focus, f);  // 输入框

    // 鼠标点击 → 切换焦点
    if (button_clicked(ibox)) state->pred_focus = i;

    // 键盘输入处理（只看当前聚焦的框）
    if (i == state->pred_focus) {
        int key = GetCharPressed();  // 获取用户按下的字符
        while (key > 0) {
            // 只接受数字、小数点、负号
            if ((key >= '0' && key <= '9') || key == '.' || key == '-') {
                // 负号：只能在开头
                if (key == '-' && len == 0)  // 允许
                // 小数点：只能有一个
                else if (key == '.' && !strchr(buf, '.'))  // 允许
                // 数字：随时允许
                else /* 数字 */;  // 允许
                buf[len++] = (char)key;  // 追加到字符串
                buf[len] = '\0';
                pred_input[i] = atof(buf);  // 同步转换为 double
            }
            key = GetCharPressed();
        }
        // Backspace：删除最后一个字符
        if (IsKeyPressed(KEY_BACKSPACE)) {
            if (len > 0) { buf[--len] = '\0'; pred_input[i] = atof(buf); }
        }
        // Tab：跳到下一个输入框
        if (IsKeyPressed(KEY_TAB)) {
            state->pred_focus = (state->pred_focus + 1) % n_features;
        }
    }
}
```

### 14.3 执行预测（第 856–872 行）

```c
if (button_clicked(pred_btn)) {
    double normed[11];
    for (int i = 0; i < n_features; i++) {
        double a = state->nconf._info[i].ave;     // 训练时该特征的均值
        double s = state->nconf._info[i].stdvar;  // 训练时该特征的标准差
        normed[i] = (s > 1e-12) ? (state->pred_input[i] - a) / s : 0.0;
        // 归一化：用训练集的统计量，不是重新算！这点很重要
    }
    double pred_norm = pred_nd_linear_arr(state->model, normed, n_features);
    // 反归一化：把预测值从归一化空间转回原始莫氏硬度
    state->pred_result = denorm_prediction_Zscore(pred_norm, state->nconf, n_features);
    state->pred_done = 1;
}
```

### 14.4 显示结果（第 875–882 行）

```c
if (state->pred_done) {
    // 绘制 "Prediction Result:" 标签
    // 绘制 "Mohs Hardness = 4.5678" 结果（蓝色、28号字体）
}
```

底部还显示一条提示："Click a value box, then press Tab to move between fields"。

---

## 15. 关于场景（第 889–931 行）

纯文本展示，显示项目作者、课程信息、技术细节、数据集来源和参考文献。所有文字用 `draw_label_sz()` 逐行绘制。

---

## 16. 应用初始化与清理（第 933–991 行）

### app_init() — 初始化（第 943–973 行）

```c
void app_init(AppState* state) {
    memset(state, 0, sizeof(AppState));  // 将所有字段设为 0/NULL

    resolve_data_path(state->data_filename, sizeof(state->data_filename));
    // 尝试多个路径找到 CSV 文件

    state->plot_col_x = 0;  // 散点图 X 轴默认选第一个特征
    state->plot_col_y = 1;  // Y 轴默认选第二个特征

    // 给 11 个输入框设置默认值（让用户直接点 Predict 也能出结果）
    double defaults[11] = {200.0, 25.0, 15.0, 4.0, 30.0, 10.0, 2.5, 1.8, 1.0, 0.5, 5.0};
    for (int i = 0; i < 11; i++) {
        state->pred_input[i] = defaults[i];
        snprintf(state->pred_input_buf[i], 32, "%.2f", defaults[i]);
    }

    // 尝试加载 Cascadia Code 字体（搜索多个位置）
    state->font = GetFontDefault();  // 默认字体作为后备
    const char* candidates[] = {
        "res/fonts/ttf/CascadiaCode.ttf",
        // ...
    };
    for (int fi = 0; candidates[fi]; fi++) {
        if (FileExists(candidates[fi])) {
            state->font = LoadFontEx(candidates[fi], 64, 0, 250);
            break;
        }
    }
}
```

**`memset` 的作用**：把整个结构体清为零，避免任何字段含有未初始化的垃圾值（垃圾值会导致程序行为不可预测）。

---

### app_cleanup() — 清理内存（第 976–982 行）

```c
void app_cleanup(AppState* state) {
    if (state->ds.data.data) Dataset_free(&state->ds);              // 释放主数据集
    if (state->search_ds.data.data) Dataset_free(&state->search_ds);// 释放搜索子集
    if (state->model.para.k) free(state->model.para.k);             // 释放模型参数
    if (state->rownorminfos) free(state->rownorminfos);             // 释放归一化统计量
    if (state->loss_history) free(state->loss_history);             // 释放损失历史
}
```

**为什么需要手动清理**：C 语言没有垃圾回收器。每个 `malloc`/`calloc` 都必须有对应的 `free`，否则程序退出时操作系统虽然会回收内存，但长期运行的程序不释放内存会导致**内存泄漏**（占用越来越多）。

---

## 17. main() 主函数（第 995–1041 行）

```c
int main() {
    srand((unsigned int)time(NULL));  // 用当前时间初始化随机数种子（rand() 用）

    InitWindow(winsize.x, winsize.y, "Elastic Net — Mohs Hardness Predictor");
    SetTargetFPS(30);                 // 设置目标帧率（每秒 30 帧）

    AppState state;
    app_init(&state);                 // 初始化所有状态

    SceneId current_scene = SCENE_COVER;  // 默认显示封面

    while (!WindowShouldClose()) {    // 主循环：直到用户点击关闭窗口
        scene_train_update(&state);   // 更新训练进度（每帧一步）

        BeginDrawing();
        ClearBackground(RAYWHITE);    // 白色背景

        draw_nav_bar(&current_scene, state.font);  // 绘制顶部导航

        switch (current_scene) {      // 根据当前场景绘制不同内容
            case SCENE_COVER:   scene_cover_draw(&state);   break;
            case SCENE_DATA:    scene_data_draw(&state);    break;
            case SCENE_TRAIN:   scene_train_draw(&state);   break;
            case SCENE_PREDICT: scene_predict_draw(&state); break;
            case SCENE_ABOUT:   scene_about_draw(&state);   break;
        }

        EndDrawing();                 // 结束绘制，将内容显示到屏幕
    }

    app_cleanup(&state);              // 释放所有动态内存
    CloseWindow();                    // 关闭 raylib 窗口
    return 0;                         // 程序正常退出
}
```

### 主循环的时间线

```
帧 1:  封面绘制
帧 2:  封面绘制
...    （用户点击 "Train" 标签）
帧 N:  导航栏检测到点击 → current_scene = SCENE_TRAIN
帧 N+1: 训练场景绘制（用户点击 "Start Training"）
帧 N+2: scene_train_update() 执行格子1（alpha=0.1, lambda_0）
帧 N+3: scene_train_update() 执行格子2（alpha=0.1, lambda_1）
...
帧 N+181: scene_train_update() 完成所有格子（切换到 TS_RETRAINING）
帧 N+182: scene_train_update() 全数据重训练（一次性完成）
帧 N+183: 训练完成，显示评估指标
```

### 为什么设置为 30 FPS

- 比 60 FPS 节省 CPU/GPU 计算量
- 对于这种非实时交互的 ML 工具，30 FPS 足够流畅
- 每帧多出来的时间刚好用来跑一个网格搜索格子

---

## 18. 关键数据流总结

```
┌─────────────┐     ┌──────────────┐     ┌────────────┐     ┌──────────┐
│  CSV 文件    │────→│ readcsv_     │────→│ Dataset     │────→│ Z-score  │
│  (磁盘)      │     │ mineraldataset│     │ (内存)      │     │ 归一化   │
└─────────────┘     └──────────────┘     └────────────┘     └──────────┘
                                                                    │
                                                                    ↓
┌──────────────┐     ┌──────────────┐     ┌──────────────┐     ┌──────────┐
│ 预测结果      │←────│ denorm_      │←────│ 归一化预测值   │←────│ 网格搜索 + │
│  (莫氏硬度)   │     │ prediction_  │     │ (double)     │     │ 坐标下降   │
└──────────────┘     │ Zscore       │     └──────────────┘     │ 400 次   │
                     └──────────────┘                          └──────────┘
                                                                    │
                                                                    ↓
                                                              ┌──────────┐
                                                              │ model.   │
                                                              │ para.k[] │
                                                              │ (系数)     │
                                                              └──────────┘
```

---

## 19. 编译和构建

该目标在 Makefile 中定义为 `opb`：

```bash
make opb
```

编译命令大致为：

```bash
clang -o opb ourproj/c.c \
    utils/dataset.c utils/matrix.c utils/regression.c \
    utils/smath.c utils/plot.c utils/func.c utils/random.c \
    utils/knn.c test/b.c -I. -Iutils -Iinclude \
    -Llib -lraylib -lgdi32 -lwinmm
```

**链接的库文件**：
- `raylib.lib` — 图形库（窗口、绘图、字体、输入）
- `gdi32`, `winmm` — Windows 系统库（raylib 依赖）

**注意**：`utils/` 下的所有 `.c` 文件必须一起编译并链接，因为它们之间有交叉引用（如 `regression.c` 用了 `matrix.c` 的 `vMatrix_get`）。