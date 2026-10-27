# ourproj/f.c — 弹性网络矿物硬度预测器 完整文档

> 本文档面向**不擅长 C 语言**的读者，力求用通俗语言解释程序**整体架构、训练预测流程和 GUI 交互机制**。
> 所有数学公式使用 LaTeX 排版。
> 本文档基于 **f.c**（最新版本），之前的版本（c.c → d.c → e.c → f.c）逐步迭代至此。

---

## 1. 程序概述

`ourproj/f.c` 是一个**基于 raylib 图形库的机器学习桌面应用**，使用**弹性网络回归（Elastic Net Regression）** 来预测矿物的**莫氏硬度（Mohs Hardness）**。

用户通过图形界面完成：

1. 加载矿物特征数据集（CSV 文件）
2. 用网格搜索（Grid Search）自动寻找最佳超参数
3. 训练弹性网络模型
4. 输入 11 种矿物特征值，实时预测硬度

---

## 2. 核心数据结构

程序围绕一个全局结构体 `AppState` 组织所有状态。这是程序的大脑——记录了所有数据和当前状态。

```c
typedef struct {
    // === 已加载的数据 ===
    Dataset ds;                       // 主数据集（含特征矩阵 + 目标值）
    linear_Nd_model model;            // 训练好的线性模型
    norm_info nconf;                  // 归一化配置（Z-score 的均值和标准差）
    row_statistics_info* rownorminfos; // 每个特征的归一化统计量

    // === 训练状态 ===
    TrainStatus train_status;         // 训练进行到哪一步了？
    double best_alpha;                // 网格搜索找到的最佳 alpha
    double best_lambda;               // 网格搜索找到的最佳 lambda
    double best_mse;                  // 对应的最小均方误差

    // === 训练过程记录（用于画热力图） ===
    double* loss_history;             // 每次迭代的损失值数组
    size_t loss_count;                // 已记录了多少个点
    size_t loss_capacity;             // 数组容量

    // === 网格搜索中间状态 ===
    Dataset search_ds;                // 用于搜索的子数据集（只取 300 条，加速）
    int search_ai;                    // 当前搜索到第几个 alpha
    int search_li;                    // 当前搜索到第几个 lambda
    int search_rp;                    // 当前第几次重复实验
    int search_iter;                  // 当前迭代步数
    int search_rseed;                 // 随机种子（用于训练/测试集划分）
    double search_mse_acc;            // 累加 MSE
    int search_total;                 // 总共需要搜多少个格子
    char search_status[128];          // 搜索进度文本

    // === 数据可视化（散点图） ===
    int plot_col_x;                   // X 轴选哪个特征
    int plot_col_y;                   // Y 轴选哪个特征

    // === 预测输入 ===
    double pred_input[11];            // 11 个特征的数值
    char pred_input_buf[11][32];      // 每个输入框的字符串缓冲区
    int pred_focus;                   // 当前聚焦的输入框编号
    double pred_result;               // 预测结果
    int pred_done;                    // 是否已执行过预测

    // === 文件路径 ===
    char data_filename[1024];         // CSV 数据文件路径
    size_t actual_lines;              // 实际样本数

    // === 字体 ===
    Font font;                        // raylib 字体对象

    // === 热力图数据 ===
    vMatrix mse_grid;                 // 存储每个 (alpha, lambda) 格子的平均 MSE
} AppState;
```

### AppState 新增字段说明

| 字段 | 版本 | 说明 |
|------|------|------|
| `mse_grid` | **f.c 新增** | `vMatrix` 类型 (10×30)，存储网格搜索中每个 (alpha, lambda) 组合的 MSE，用于绘制热力图 |

### 关键子结构体说明

| 结构体 | 含义 |
|--------|------|
| `Dataset` | 数据集：包含 `vMatrix`（特征矩阵）+ 目标值数组 `y_reg` |
| `vMatrix` | 矩阵：用 `double*` 一维数组 + `Mshape{lines, rows}` 表示二维矩阵 |
| `linear_Nd_model` | N 维线性模型：`para.k[]` 是系数数组（k[0]=偏置 bias，k[1..n]=各特征权重） |
| `norm_info` | 归一化信息：每个特征的均值（ave）和标准差（stdvar），用于 Z-score 标准化和反标准化 |
| `TrainStatus` | 枚举：TS_IDLE(空闲) → TS_SEARCHING(网格搜索中) → TS_RETRAINING(用全数据重训练中) → TS_DONE(完成) |

---

## 3. 训练流程详解

### 3.1 整体流程

```text
加载 CSV → Z-score 归一化 → 网格搜索（300样本子集）→ 用最优参数在全集上重训练 → 完成
```

### 3.2 第一步：加载数据

- **文件格式**：CSV（逗号分隔值），13 列：id, Hardness, 以及 11 个矿物特征。
- **读取函数** `readcsv_mineraldataset()`：
  1. 跳过表头行
  2. 逐行读取，用 `sscanf` 解析 13 个 `double` 值
  3. 第 1 列（id）跳过，第 2 列（Hardness）存入 `dataset->target.y_reg`（目标值）
  4. 第 3~13 列（11 个特征）存入 `dataset->data`（vMatrix 特征矩阵）
- **数据文件路径**由 `resolve_data_path()` 自动查找：
  - 先找可执行文件同级目录下的 `data/` 文件夹
  - 再找当前工作目录下的 `ourproj/data/` 文件夹

### 3.3 第二步：Z-score 归一化

归一化是将数据**缩放**，使得每个特征的**均值为 0、标准差为 1**。

公式：

$$x_{\text{normed}} = \frac{x - \mu}{\sigma}$$

其中 $\mu$ 是均值（mean），$\sigma$ 是标准差（standard deviation）。

```c
Dataset_norm_Zscore(&state->ds, state->nconf);        // 特征归一化
Dataset_target_norm_Zscore(&state->ds, state->nconf); // 目标值也归一化
```

**为什么要做？** 不同特征的单位差异巨大（如原子量 ~200 vs 密度 ~5），归一化让每个特征对模型的影响公平。弹性网络中的正则化项对尺度敏感，**必须归一化**。

### 3.4 第三步：网格搜索超参数（核心训练环节）

弹性网络有两个关键超参数：

- **alpha (α)**：控制 L1 和 L2 正则化的混合比例。α=1 相当于 Lasso，α=0 相当于 Ridge。
- **lambda (λ)**：控制正则化的整体强度。λ 越大，模型系数被压缩得越厉害。

搜索空间：

| 参数 | 取值 |
|------|------|
| alpha | `{0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0}` 共 **10** 个（f.c 扩展到 10 个，c.c 仅为 6 个） |
| lambda | 从 `lambda_max` 到 `lambda_max × 0.001` 的等比数列，共 30 个 |
| 重复次数 | 每组 (alpha, lambda) 重复 3 次取平均 |

**总计：10 × 30 × 3 = 900 次训练循环**（c.c 为 540 次）

#### 评价指标：MSE

每个网格格子对测试集做评估，使用的指标：

**均方误差（MSE, Mean Squared Error）**：衡量预测值与真实值的平均平方偏差，值越小越好。

$$\text{MSE} = \frac{1}{n} \sum_{i=1}^{n} (y_i - \hat{y}_i)^2$$

#### 3.4.1 lambda_max 路径

`compute_lambda_max()` 计算**所有系数刚好被压缩到零的最大 lambda 值**（理论推导来自 Lasso 的 KKT 条件），然后从大到小等比衰减。这样既能探索强正则化（大部分系数为零），也能探索弱正则化（更多特征被保留）。

$$\lambda_{\max} = \frac{1}{\alpha} \cdot \max_{j} \left| \frac{1}{n} \sum_{i=1}^{n} x_{ij} (y_i - \bar{y}) \right|$$

#### 3.4.2 性能优化：使用子集

搜索时只取数据集的前 **300 条样本**（而不是全部 ~620 条），每搜索完一个网格格子就绘制一笔，边搜边显示进度——避免用户干等。

#### 3.4.3 评价流程（每个格子）

1. 用随机种子 `split_seed` 将子集按 **80% 训练 / 20% 测试** 划分
2. 在训练集上跑 **400 次**弹性网络坐标下降迭代
3. 计算在测试集上的 MSE（均方误差）
4. 重复 3 次，取平均 MSE
5. 若平均 MSE 比当前最好值还小，记录下来为 `best_alpha`, `best_lambda`, `best_mse`
6. 将平均 MSE 存入 `mse_grid` 矩阵，供热力图绘制使用

### 3.5 第四步：坐标下降算法（Coordinate Descent）

`elasticNet_corrod_drop_iter()` 是弹性网络的核心训练函数。

**思路**：每次只更新**一个**模型系数（固定其他所有系数），逐个优化，迭代多轮直到收敛。

数学基础：

对于第 j 个特征，更新公式如下（全程使用已归一化的数据）：

**残差（residual）**：当前模型对所有样本的预测误差

$$r_i = y_i - \hat{y}_i, \quad i = 1, \ldots, n$$

**相关系数和二阶矩**：

$$\rho_j = \sum_{i=1}^{n} r_i \cdot x_{ij}$$

$$z_j = \sum_{i=1}^{n} x_{ij}^2$$

**无正则化估计（OLS）**：

$$\hat{\beta}_j^{\text{ols}} = \frac{\rho_j}{z_j}$$

**弹性网络更新公式**（核心）：使用软阈值函数（soft-thresholding）同时施加 L1 和 L2 惩罚

$$\beta_j^{\text{new}} = \frac{\operatorname{soft}\left( \frac{\rho_j}{z_j},\; \frac{\lambda \cdot \alpha}{z_j / n} \right)}{1 + \dfrac{\lambda \cdot (1 - \alpha)}{z_j / n}}$$

其中软阈值函数定义为：

$$\operatorname{soft}(z, \gamma) = \operatorname{sign}(z) \cdot \max(|z| - \gamma, 0)$$

**直观理解**：
- 先算出在没有正则化时这个系数应该取多少（OLS 估计）
- 用软阈值函数把小的系数**直接砍到零**（L1 正则化的效果——特征选择）
- 同时除以 `1 + ...` **等比缩小**剩下的系数（L2 正则化的效果——防止过拟合）
- 更新残差 r，再算下一个系数

**一轮迭代结束后**，重新计算偏置项（bias）$b = k[0]$：

$$b = \frac{1}{n} \sum_{i=1}^{n} \left( y_i - \sum_{j=1}^{p} k_j \cdot x_{ij} \right)$$

即：先减去所有特征的贡献，再取平均得到偏置。

### 3.6 第五步：全数据重训练

网格搜索完成后，用找到的最佳 (alpha, lambda)，在**全部数据**上再跑 400 次迭代，得到最终模型。这次的损失曲线记录在 `loss_history` 中。

---

## 4. 预测流程

用户输入 11 个特征的原始值，系统：

1. **用训练时记录的均值和标准差**对输入做 Z-score 归一化
2. 调用 `pred_nd_linear_arr()` 计算归一化空间中的预测值
3. **反归一化**：`denorm_prediction_Zscore()` 将预测值转换回原始莫氏硬度值

```c
// 归一化
normed[i] = (input[i] - mean) / std;

// 预测（在归一化空间）
pred_norm = k[0] + k[1]*x1 + k[2]*x2 + ... + k[11]*x11;

// 反归一化回原始尺度
result = pred_norm * target_std + target_mean;
```

训练好的模型是一个线性公式（在归一化空间）：

$$\hat{y} = k_0 + k_1 \cdot x_1 + k_2 \cdot x_2 + \cdots + k_{11} \cdot x_{11}$$

经过反归一化后得到原始莫氏硬度值：

$$\text{Hardness} = \hat{y} \cdot \sigma_{\text{target}} + \mu_{\text{target}}$$

其中 $\mu_{\text{target}}$ 和 $\sigma_{\text{target}}$ 是训练时目标值的均值和标准差。

---

## 5. GUI 交互机制

程序使用 **raylib** 图形库绘制窗口和处理输入。主循环结构简单：

```c
while (!WindowShouldClose()) {           // 每帧循环（30 FPS）
    scene_train_update(&state);          // 更新训练进度（每帧跑一小步）
    BeginDrawing();
    ClearBackground(RAYWHITE);
    draw_nav_bar(&current_scene, font);  // 绘制导航栏
    switch (current_scene) {             // 根据当前场景绘制不同内容
        case SCENE_COVER:   scene_cover_draw();   break;
        case SCENE_DATA:    scene_data_draw();    break;
        case SCENE_TRAIN:   scene_train_draw();   break;
        case SCENE_PREDICT: scene_predict_draw(); break;
        case SCENE_ABOUT:   scene_about_draw();   break;
    }
    EndDrawing();
}
```

### 5.1 场景切换（Scene）

场景由枚举 `SceneId` 定义：

| 场景 | 枚举值 | 功能 |
|------|--------|------|
| Home（封面） | `SCENE_COVER` | 显示标题、项目简介、训练完成后的最佳参数摘要 |
| Data View | `SCENE_DATA` | 散点图查看特征分布 + 特征选择面板 |
| Train | `SCENE_TRAIN` | 训练控制面板 + MSE 网格热力图 |
| Predict | `SCENE_PREDICT` | 输入特征 → 预测硬度 |
| About | `SCENE_ABOUT` | 项目信息、团队、参考数据集 |

**切换方式**：点击顶部的**导航栏按钮**。导航栏在每帧绘制时检测鼠标点击：

```c
if (hov && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
    *current = (SceneId)i;   // 切换到对应场景
}
```

当前激活的场景按钮用**蓝色高亮**（RGB `{80, 120, 210}`），其他按钮用暗色。

### 5.2 键盘输入处理

#### 在训练场景中（训练完成后）

- **←/→ 键**：调整 `max_iter`（每次 ±10，最小为 1）
- **↑/↓ 键**：调整 `n_repeats`（每次 ±1，最小为 1）
- 点击 **"Start Training"** 按钮启动网格搜索
- 训练一旦开始，按钮变为灰色 "Training..." 并**不可点击**
- 训练完成后按钮变为绿色 "Retrain Model"

#### 在预测场景中

- 点击输入框获得焦点（`pred_focus` 记录当前选中哪个框）
- **数字键** `0-9`、小数点 `.`、负号 `-` 被接受，其他字符被忽略
- **Backspace** 删除最后一个字符
- **Tab** 跳到下一个输入框
- **点击"Predict Hardness"按钮**执行预测

特别处理：
- 负号只能在字符串开头
- 小数点只能出现一次（防止 `"3.5.2"` 这样的非法数字）
- 每次按键后立即用 `atof()` 解析为 double 存入 `pred_input[i]`

### 5.3 按钮系统

程序没有使用 raylib 的 GUI 模块，而是**手写了按钮逻辑**：

```c
int button_clicked(Rectangle bounds) {
    return CheckCollisionPointRec(GetMousePosition(), bounds)  // 鼠标在区域内？
        && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);           // 鼠标左键松开？
}
```

`draw_button()` 绘制按钮：矩形背景 + 边框 + 居中文本。鼠标悬停时颜色变亮。

### 5.4 数据视图的交互

在数据视图场景中：
- **点击 X 轴标签区域**或按 **Left 键**，将 X 轴切换到前一个特征
- **点击 Y 轴标签区域**或按 **Right 键**，将 Y 轴切换到后一个特征
- 左侧列显示当前选中的特征名和数据统计概要

右侧散点图用 `PlotScatter()` 绘制，需要将 `vMatrix` 的两列转换为 `LVector2`（raylib 可绘制的点集）。

### 5.5 训练场景：MSE 热力图（f.c 新增特色）

训练场景右侧不再绘制手写损失曲线，而是使用 `PlotHeatmap_text()` 绘制一个 **MSE 网格热力图**（f.c 核心改动）：

- X 轴：lambda 值（30 个，从大到小等比衰减）
- Y 轴：alpha 值（10 个，0.1 ~ 1.0）
- 每个格子的颜色代表该 (alpha, lambda) 组合在测试集上的平均 MSE
- 使用 `heatmap_value_to_color_green_red` 配色方案：**绿色 = MSE 低（好）→ 红色 = MSE 高（差）**
- 热力图单元格内同时显示数值，方便精确比较

```c
PlotHeatmap_text(state->mse_grid, "", "", "",
    N_ALPHA, N_LAMBDA,
    (iVec2){rx, ry}, (iVec2){rw, rh},
    "grid search", "alpha", "lambda",
    uiconf,
    heatmap_value_to_color_green_red);
```

**这个热力图让使用者一眼就能看出哪些超参数组合表现最好，比单纯的数字表格直观得多。**

---

## 6. 训练过程的增量更新机制

这是代码的一个精巧设计：**网格搜索不是一次性算完的，而是每帧算一个格子**。

```c
void scene_train_update(AppState* state) {
    if (state->train_status == TS_IDLE || state->train_status == TS_DONE) return;
    
    if (state->train_status == TS_SEARCHING) {
        // ... 只算一个 (alpha, lambda) 格子 ...
        state->search_li++;  // 前进到下一个 lambda
        // 如果所有 lambda 算完，前进到下一个 alpha
        // 如果所有 alpha 算完，切换到 TS_RETRAINING
    }
}
```

**好处**：
- 界面不会卡死（30 FPS 每一帧只算一个格子，其余时间用于绘制和响应输入）
- 用户能实时看见搜索进度条、状态文本和热力图逐格填充
- 重训练阶段直接在 `TS_RETRAINING` 状态中一次性跑完 400 次迭代（因为 ~5ms 足够快，不需要分帧）

---

## 7. 关键函数调用链

### 训练链
```
main() 每帧调用
  -> scene_train_update()
    -> [TS_SEARCHING]
      compute_lambda_max()           // 算当前 alpha 下的 lambda_max
      generate_lambda_sequence()     // 生成 30 个 lambda 值
      Dataset_split()                // 划分训练/测试集
      elasticNet_corrod_drop_iter()  // 单次坐标下降迭代（循环 400 次）
      pred_nd_linear_batch_vMatrix_arr()  // 批量预测
      calc_mse_carr()                // 计算 MSE
      vMatrix_set(mse_grid, ...)     // 存入热力图数据  ← f.c 新增
      -> 更新 best_alpha/best_lambda/best_mse
    -> [TS_RETRAINING]
      elasticNet_corrod_drop_iter()  // 用最佳参数在全集上再训练 400 次
      -> train_status = TS_DONE
```

### 预测链
```
scene_predict_draw() -> 用户点击 "Predict Hardness"
  -> Z-score 归一化每个输入值
  -> pred_nd_linear_arr(model, normed_inputs, 11)  // 线性预测
  -> denorm_prediction_Zscore()                    // 反归一化
  -> 显示结果
```

---

## 8. 依赖的外部库函数

| 函数 | 所在文件 | 作用 |
|------|----------|------|
| `Dataset_init` | `utils/dataset.c` | 初始化数据集结构体 |
| `Dataset_free` | `utils/dataset.c` | 释放数据集内存 |
| `Dataset_norm_Zscore` | `utils/dataset.c` | 数据集特征 Z-score 归一化 |
| `Dataset_target_norm_Zscore` | `utils/dataset.c` | 目标值 Z-score 归一化 |
| `Dataset_split` | `utils/dataset.c` | 按比例划分训练/测试集 |
| `vMatrix_init` | `utils/matrix.c` | 初始化矩阵 |
| `vMatrix_get` | `utils/matrix.c` | 获取矩阵中某个元素 |
| `vMatrix_set` | `utils/matrix.c` | 设置矩阵中某个元素（f.c 新增用于 mse_grid） |
| `vMatrix_line_from_arr` | `utils/matrix.c` | 将数组写入矩阵的某一行 |
| `vMatrix_row_to_LVector2` | `utils/matrix.c` | 将矩阵的两列转为点集（用于绘图） |
| `elasticNet_corrod_drop_iter` | `utils/regression.c` | 单次弹性网络坐标下降迭代 |
| `pred_nd_linear_arr` | `utils/regression.c` | 用模型预测单个样本 |
| `pred_nd_linear_batch_vMatrix_arr` | `utils/regression.c` | 批量预测整个数据集 |
| `denorm_prediction_Zscore` | `utils/dataset.c` | 将归一化的预测值还原为原始尺度 |
| `PlotScatter` | `utils/plot.c` | 绘制散点图（raylib） |
| `PlotHeatmap_text` | `utils/plot.c` | 绘制带数值的 MSE 热力图（f.c 新增） |
| `heatmap_value_to_color_green_red` | `utils/plot.c` | 绿→红配色方案（低 MSE=绿，高 MSE=红） |

---

## 9. 版本演进（c.c → f.c）

| 特性 | c.c（旧版） | f.c（最新版） |
|------|------------|--------------|
| alpha 搜索数量 | 6 个 (0.1~1.0 step 0.2) | **10 个** (0.1~1.0 step 0.1) |
| 网格搜索循环数 | 6×30×3 = 540 | **10×30×3 = 900** |
| 训练场景可视化 | 手绘损失曲线（蓝色折线） | **MSE 热力图**（PlotHeatmap_text） |
| 超参数调整 | 无交互式调整 | **键盘 ←→↑↓ 调整 max_iter / n_repeats** |
| mse_grid 存储 | 无 | `vMatrix mse_grid` 存储所有格子 MSE |
| 全量评估展示 | MSE 和 R² | **MSE + Orig RMSE**（原始尺度），R² 注释掉 |
| 初始 loss 记录 | 无 | 网格搜索和重训练开始时记录参数全零时的 loss |

---

## 10. 常见问题 FAQ

### 为什么训练时要取子集（300 条）而不是用全量数据？
网格搜索要跑 10×30×3 = 900 次完整训练，每次要在测试集上评估。如果每次都用 620 条数据，总速度会慢很多。300 条子集足以比较不同超参数的相对优劣。

### 为什么坐标下降每轮只更新一个系数？
这是该类算法（坐标下降）的设计哲学：把复杂的高维优化问题拆成一系列简单的一维优化问题。每个一维问题有**解析解**（直接用公式算出最佳值），不需要调整学习率，比梯度下降更稳定。

### 弹性网络相比普通线性回归有什么优势？
- **L1 部分（Lasso）**：会将不重要的特征系数压缩为零，自动做特征选择
- **L2 部分（Ridge）**：防止过拟合，让模型在测试集上表现更好
- **两者结合**：既能做特征选择，又能处理特征间有多重共线性的情况

### 为什么先归一化再训练？
弹性网络的正则化项对所有特征系数施加同样的惩罚。如果特征尺度不同（如原子量 ~200 vs 密度 ~5），大的特征系数会被不公平地惩罚。归一化让所有特征都在同一起跑线上。

### 什么是软阈值函数（soft-thresholding）？
软阈值函数 $\operatorname{soft}(z, \gamma) = \operatorname{sign}(z) \cdot \max(|z| - \gamma, 0)$ 的作用是：如果 $|z|$ 小于 $\gamma$，直接输出 0；否则让 $z$ 向零方向缩小 $\gamma$。在弹性网络中，这个函数是 **L1 正则化产生稀疏解（很多系数为零）的直接原因**。

### CSV 为什么有 13 列但特征只有 11 个？
13 列分别是：id（序号，无用）、Hardness（目标值，莫氏硬度）、以及 11 个矿物物理化学特征（如原子量、密度、电离能等）。代码中的 `data_arr + 2` 跳过了前两列。

### 热力图的颜色代表什么？
热力图使用绿色到红色的渐变配色：**绿色表示该 (alpha, lambda) 组合的 MSE 较低（预测效果更好）**，红色表示 MSE 较高。通过热力图可以直观地看到最佳超参数所在的区域。