# API 参考：utils/plot.c / plot.h

> 本文档聚焦 `ourproj/f.c` 中实际调用的绘图 API。所有函数基于 raylib 实现。

---

## 数据结构

### `Uiconfig` —— 绘图配置

```c
typedef struct {
    Font font;         // raylib 字体
    str theme;         // 主题名（预留）
    Color bg_color;    // 背景色
} Uiconfig;
```

**f.c 中的典型使用**：
```c
Uiconfig uiconf = {state->font, (str){0}, RAYWHITE};
// 使用当前加载的自定义字体，白色背景
```

---

## API（f.c 使用）

### `PlotScatter()` —— 散点图

```c
Rectangle PlotScatter(const LVector2 data, const iVec2 pos, const iVec2 size,
                      const char* title, const char* xtitle, const char* ytitle,
                      Uiconfig uiconf);
```

- **功能**：在窗口的 `(pos, pos+size)` 区域内绘制散点图，自动计算坐标轴范围并留边距。
- **参数**：
  - `data` — 点集（`Vec2* vector` + `len`）
  - `pos` — 绘图区域左上角像素坐标
  - `size` — 绘图区域宽高（像素）
  - `title, xtitle, ytitle` — 图表标题、X 轴标签、Y 轴标签
  - `uiconf` — 字体/颜色配置
- **返回**：实际绘图区域的 `Rectangle`（用于外部叠加绘制）。
- **绘制内容**：
  1. 白色背景矩形
  2. 黑色坐标轴（底部 + 左侧）
  3. 刻度标签（根据数据范围自动计算）
  4. 蓝色圆点（每个数据点半径为 3）
  5. 标题和图例（用户提供的字体渲染）

**f.c 调用位置**（第 353–358 行）：
```c
LVector2 points = {(Vec2*)calloc(n, sizeof(Vec2)), n};
vMatrix_row_to_LVector2(state->ds.data, &points,
                        state->plot_col_x, state->plot_col_y);
PlotScatter(points,
    (iVec2){20, tabbar_height + 20},                // 位置
    (iVec2){winsize.x - sidebar_width - 50,          // 宽度
            winsize.y - tabbar_height - 130},        // 高度
    "Feature Data (normalized)", "Feature", "Feature", uiconf);
free(points.vector);  // ← 必须释放
```

**注意**：`LVector2.vector` 是外部 `calloc` 的，`PlotScatter` **不会**释放它。

---

### `PlotHeatmap_text()` —— 带数值的网格热力图

```c
Rectangle PlotHeatmap_text(const vMatrix data,
    const char* xmaxstr, const char* ymaxstr, const char* corner_numstr,
    const size_t xcount, const size_t ycount,
    const iVec2 pos, const iVec2 size,
    const char* title, const char* xtitle, const char* ytitle,
    Uiconfig uiconf,
    Color (*value_to_color)(double val, double min, double max));
```

- **功能**：绘制带数值标注的网格热力图。每个格子用一个带颜色的矩形表示，矩形中央显示该格子的数值。
- **参数详解**：
  - `data` — 网格数据矩阵（shape = {ycount, xcount}，即 {lines × rows}）
  - `xmaxstr, ymaxstr, corner_numstr` — 左上角三处的额外文字（空串则不显示）
  - `xcount` — X 方向格数（lambda 个数 = 30）
  - `ycount` — Y 方向格数（alpha 个数 = 10）
  - `pos` — 热力图左上角像素坐标
  - `size` — 热力图宽高（像素）
  - `title, xtitle, ytitle` — 标题、X 轴标签、Y 轴标签
  - `uiconf` — 字体/颜色配置
  - `value_to_color` — 回调函数，决定每个格子的颜色
- **返回**：绘图区域的 `Rectangle`。
- **绘制流程**：
  1. 扫描 `data` 所有值，找到最小值和最大值
  2. 对每个格子的值调用 `value_to_color(val, min, max)` 获取颜色
  3. 绘制带颜色的矩形格子
  4. 在每个格子中央用 `sprintf("%.3f", val)` 绘制数值
  5. 绘制坐标轴、刻度标签、标题

**f.c 调用位置**（第 783–787 行，训练场景右侧）：
```c
PlotHeatmap_text(state->mse_grid, "", "", "",
    N_ALPHA, N_LAMBDA,                          // 10 × 30
    (iVec2){rx, ry}, (iVec2){rw, rh},           // 热力图位置和尺寸
    "grid search", "alpha", "lambda",
    uiconf,
    heatmap_value_to_color_green_red);           // 绿(低MSE) → 红(高MSE)
```

---

### `heatmap_value_to_color_green_red()` —— 绿→红配色

```c
Color heatmap_value_to_color_green_red(double val, double min, double max);
```

- **功能**：将 `[min, max]` 区间的值映射到 绿色(低) → 黄色(中) → 红色(高) 渐变。
- **插值算法**：
  ```c
  double t = (val - min) / (max - min + 1e-12);  // 归一化到 [0, 1]
  // t=0 → (50, 200, 50)  绿色（好）
  // t=0.5 → (220, 220, 50) 黄色
  // t=1 → (220, 50, 50)  红色（差）
  ```
- **为什么用 green_red（绿→红）而不是 red_green（红→绿）**：MSE 越低越好，低值用绿色（\"好\"）更符合直觉。旧版 red_green 会把低 MSE 映射到红色，容易误导。

**配套函数**：
```c
Color heatmap_value_to_color_gray(double val, double min, double max);
// 灰度版本（黑→白），调试用

Color heatmap_value_to_color_red_green(double val, double min, double max);
// 红→绿版本（低=红, 高=绿），与 green_red 相反
```

---

### `PlotScatter_with_color()` / `PlotScatter_nocut()` / `PlotScatter_nocut_with_color()`

散点图变体，f.c 未直接使用，但在 `akmeans.c`、`bknn.c` 等程序中用到：

```c
// 带颜色控制的基本散点图
Rectangle PlotScatter_with_color(const LVector2 data,
    const iVec2 pos, const iVec2 size,
    const char* title, const char* xtitle, const char* ytitle,
    Uiconfig uiconf, Pointconfing pconf);

// 不裁剪超出绘图区边界的点的版本
Rectangle PlotScatter_nocut(const LVector2 data, ...);

// 不裁剪 + 颜色控制
Rectangle PlotScatter_nocut_with_color(const LVector2 data, ..., Pointconfing pconf);
```

**`Pointconfing` 结构**：
```c
typedef struct {
    Color point_color;   // 点颜色
    double size;         // 点半径
} Pointconfing;
```

---

### `PlotScatter_with_clusters()` —— 带聚类标注的散点图

```c
Rectangle PlotScatter_with_clusters(const Dataset ds,
    int col_x, int col_y, int col_label,
    const iVec2 pos, const iVec2 size,
    const char* title, const char* xtitle, const char* ytitle,
    Uiconfig uiconf,
    const Color* colors, int num_colors,
    const Point2d* clus, const int clus_count);
```

各聚类用不同颜色显示，并可叠加绘制聚类中心（`clus` 数组）。

在 `akmeans.c` 中使用，f.c **未调用**。

---

### `PlotScatter_with_2d_linear_model_pred()` —— 2D 线性回归预测线

```c
void PlotScatter_with_2d_linear_model_pred(const linear_2d_model model,
    const LVector2 data, const iVec2 pos, const iVec2 size,
    const char* title, const char* xtitle, const char* ytitle,
    Uiconfig uiconf);
```

在散点图上叠加一条预测直线（一维特征 + 一维目标时的线性回归可视化）。

用在 `a.c`（基本线性回归 demo）中，f.c **未调用**（f.c 是 11 维弹性网络，无法用 2D 直线可视化）。

---

## f.c 中的绘图流程

```c
// ===== 数据视图场景 =====
// 1. 从 vMatrix 取两列转为 LVector2 点集
LVector2 pts = {(Vec2*)calloc(n, sizeof(Vec2)), n};
vMatrix_row_to_LVector2(state->ds.data, &pts, col_x, col_y);

// 2. 绘制散点图
PlotScatter(pts, plot_pos, plot_sz,
    "Feature Data (normalized)", "Feature", "Feature",
    (Uiconfig){state->font, (str){0}, RAYWHITE});

// 3. 释放临时内存
free(pts.vector);


// ===== 训练场景 =====
// 右侧绘制 MSE 热力图（替代旧版手绘损失曲线）
PlotHeatmap_text(state->mse_grid, "", "", "",
    N_ALPHA, N_LAMBDA,
    (iVec2){rx, ry}, (iVec2){rw, rh},
    "grid search", "alpha", "lambda",
    (Uiconfig){state->font, (str){0}, RAYWHITE},
    heatmap_value_to_color_green_red);
```

---

## 图形栈整体架构

```
f.c (业务逻辑)
  |
  ├── PlotScatter() ─────────────── raylib DrawCircle() / DrawLine()
  ├── PlotHeatmap_text() ────────── raylib DrawRectangleRec() / DrawTextEx()
  |   └── heatmap_value_to_color_green_red() (纯数值映射，不依赖 raylib)
  |
  └── LVector2 / vMatrix_row_to_LVector2() ─────────── utils/matrix.c
```

所有绘图函数都基于 raylib 的基本图元（矩形、圆、线段、文本），**没有使用 raylib GUI 模块或第三方 UI 库**。