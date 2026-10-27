# 代码理解总结 — 弹性网络矿物硬度预测器
我已仔细阅读 `ourproj/f.c`（最新版），对整体架构、训练流程、GUI 交互和代码细节有了完整理解。下面把理解的内容结构化整理，作为后续文档工作的基础。
---
## 一、程序定位与核心特性
| 维度 | 说明 |
|------|------|
| **目标** | 基于矿物 11 项物理化学特征预测莫氏硬度 |
| **算法** | 弹性网络回归（L1 + L2 正则化的线性模型） |
| **UI 框架** | raylib（手写按钮、输入框、绘图，未用 raylib GUI 模块） |
| **窗口** | 1400 × 900，30 FPS |
| **场景** | Home / Data View / Train / Predict / About 共 5 个 |
---
## 二、核心架构（三层次）
### 1. 状态层：`AppState` 全局结构体
程序的"大脑"，集中管理：
- **数据区**：`ds`（数据集）、`model`（线性模型 k[0..11]）、`nconf`（归一化统计量）、`rownorminfos`、`mse_grid`（10×30 MSE 热力图矩阵，f.c 新增）
- **训练状态区**：`train_status`、`best_alpha/lambda/mse`
- **损失曲线区**：`loss_history`（动态数组）+ count/capacity
- **网格搜索中间态**：`search_ds`（300 样本子集）、`search_ai/li/rp/iter/...`
- **可视化**：`plot_col_x/y`
- **预测输入**：`pred_input[11]`、`pred_input_buf[11][32]`、`pred_focus`
- **文件路径与字体**
### 2. 状态机：`TrainStatus`
```
TS_IDLE  →  TS_SEARCHING  →  TS_RETRAINING  →  TS_DONE
              (网格搜索)        (全集重训练)
```
关键设计：**每帧只算一个网格格子**，避免界面卡死，用户能实时看到进度条与损失曲线。
### 3. 主循环
```c
while (!WindowShouldClose()) {
    scene_train_update(&state);   // 每帧推进一格搜索
    BeginDrawing();
    draw_nav_bar(...);            // 顶部导航
    switch (current_scene) { ... }// 场景分发
    EndDrawing();
}
```
---
## 三、训练流水线（5 步）
```
CSV 加载 → Z-score 归一化 → 网格搜索(子集 300 条) → 全集重训练 → 完成
```
### Step 1：CSV 读取
- 13 列：`id, Hardness, f1..f11`
- `readcsv_mineraldataset()` 用 `sscanf` 解析；`data_arr + 2` 跳过前两列写入特征矩阵
- 路径自动解析：先找 `./data/`，再找 `./ourproj/data/`
### Step 2：Z-score 归一化
$$x_{\text{normed}} = \frac{x - \mu}{\sigma}$$
**必要性**：特征尺度差异巨大（原子量 ~200 vs 密度 ~5），正则化对尺度敏感，必须归一化。
### Step 3：网格搜索（核心）
- **搜索空间**：α ∈ {0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0}（**10 个**，f.c 从旧版 6 个扩展而来）× λ 序列（30 个，等比衰减）× 重复 3 次 = **900 次训练**
- **λ_max 公式**：$$\lambda_{\max} = \frac{1}{\alpha} \cdot \max_{j} \left| \frac{1}{n} \sum_{i} x_{ij}(y_i - \bar{y}) \right|$$
- **每格流程**：80/20 划分 → 400 次坐标下降 → 测试集 MSE → 3 次取平均 → 与 `best_mse` 比较
### Step 4：坐标下降
每次只更新一个系数（解析解），核心更新公式：
$$\beta_j^{\text{new}} = \frac{\operatorname{soft}\left( \rho_j/z_j,\; \lambda\alpha/(z_j/n) \right)}{1 + \lambda(1-\alpha)/(z_j/n)}$$
其中软阈值函数：
$$\operatorname{soft}(z, \gamma) = \operatorname{sign}(z) \cdot \max(|z| - \gamma, 0)$$
- L1 部分：软阈值把小系数直接砍到 0（特征选择）
- L2 部分：分母 `1 + ...` 等比缩小（防过拟合）
- 一轮结束后重新计算偏置 $b = \frac{1}{n}\sum_i (y_i - \sum_j k_j x_{ij})$
### Step 5：全集重训练
用最佳 (α, λ) 在全部 ~620 条样本上再跑 400 次迭代，**一次性完成**（~5ms 不分帧），并把损失曲线存入 `loss_history` 供绘图。
---
## 四、预测流程
```
用户输入 11 个原始特征值
   ↓ Z-score 归一化（用训练时的 μ, σ）
pred_nd_linear_arr() → 归一化空间的 ŷ = k₀ + Σ kᵢxᵢ
   ↓ 反归一化
Hardness = ŷ · σ_target + μ_target
```
**关键点**：归一化/反归一化都使用**训练时记录的统计量**，不能重新计算。
---
## 五、GUI 交互机制
### 1. 导航栏
- 5 个按钮均分顶部（每个宽 280px）
- 当前场景用蓝色 `{80,120,210}` 高亮
- 切换：`hov && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)` → 改 `*current`
### 2. 按钮系统（手写）
- `draw_button()`：矩形 + 边框 + 居中文本 + 悬停高亮
- `button_clicked()`：检测**松开**而非按下（允许用户反悔移开鼠标）
### 3. 输入框与键盘
- 聚焦框用蓝色边框 + 淡蓝背景
- 接受 `0-9`、`.`、`-`；负号只能在开头；小数点只能出现一次
- `Backspace` 删除；`Tab` 切换焦点
- 每次按键立即 `atof()` 同步到 `pred_input[i]`
### 4. 数据视图
- 散点图：`vMatrix_row_to_LVector2` → `PlotScatter`
- 左右键 / 点击切换 X/Y 轴特征
- 临时分配的 `LVector2.vector` 必须手动 `free()`
### 5. 训练场景
- 左侧：控制面板（按钮 + 进度条 + 评估指标 MSE / Orig RMSE；R² 已注释掉）
- 右侧：**MSE 网格热力图**（`PlotHeatmap_text`，绿→红配色，f.c 新增替代旧版手绘损失曲线）
---
## 六、关键代码段定位
| 功能 | 函数 | 行号范围 |
|------|------|----------|
| 文件行数统计 | `getfilelines()` | 118–131 |
| CSV 解析 | `readcsv_mineraldataset()` | 133–192 |
| MSE 计算 | `calc_mse_carr()` | 196–202 |
| R² 计算 | `calc_r2_carr()` | 204–214 |
| λ_max 计算 | `compute_lambda_max()` | 216–233 |
| λ 序列生成 | `generate_lambda_sequence()` | 235–241 |
| 按钮绘制 | `draw_button()` | 245–254 |
| 按钮点击 | `button_clicked()` | 256–258 |
| 导航栏 | `draw_nav_bar()` | 260–295 |
| 封面 | `scene_cover_draw()` | 297–328 |
| 封面 | `scene_cover_draw()` | 299–329 | 
| 数据视图 | `scene_data_draw()` | 333–404 |
| 训练更新 | `scene_train_update()` | 408–540 |
| 训练绘制 | `scene_train_draw()` | 545–838 |
| 预测场景 | `scene_predict_draw()` | 851–965 |
| 关于页面 | `scene_about_draw()` | 969–1009 |
| 初始化 | `app_init()` | 1030–1061 |
| 清理 | `app_cleanup()` | 1063–1069 |
| 主函数 | `main()` | 1073–1119 |
---
## 七、依赖外部函数（utils/ 模块）
| 模块 | 主要函数 |
|------|----------|
| `dataset.c` | `Dataset_init/free`、`Dataset_norm_Zscore`、`Dataset_target_norm_Zscore`、`Dataset_split`、`denorm_prediction_Zscore` |
| `matrix.c` | `vMatrix_init/get/set/free/line_from_arr/row_to_LVector2`（`set` 和 `free` 为 f.c 新增使用） |
| `regression.c` | `elasticNet_corrod_drop_iter`、`pred_nd_linear_arr`、`pred_nd_linear_batch_vMatrix_arr` |
| `plot.c` | `PlotScatter`、**`PlotHeatmap_text`**、**`heatmap_value_to_color_green_red`**（f.c 新增使用） |
| `smath.h` | `Vec2`、`iVec2`、`LVector2` 等基础类型 |
---
## 八、可整理的文档方向（建议）
为后续整理文档做准备，可从以下角度切入：
1. **架构总览文档** — 单页架构图 + 模块职责（适合新成员快速上手）
2. **训练算法详解** — 网格搜索 + 坐标下降的数学推导与代码对应（适合算法评审）
3. **GUI 交互手册** — 场景图、按钮逻辑、键盘焦点规则（适合测试 / UX 文档）
4. **数据流图** — CSV → 归一化 → 模型 → 预测 → 反归一化的端到端流程
5. **常见问题 FAQ** — 子集选择、归一化必要性、软阈值直观理解等
6. **代码注释版** — 在 `c.c` 源码上按段加注释（已有 linereader 文档可作底稿）
7. **构建与运行手册** — Makefile `opb` 目标、依赖库、字体路径等
---
## 请确认下一步
我已经完整理解代码。请告诉我接下来你想整理哪种类型的文档（例如：架构总览 / 算法详解 / 用户手册 / 代码注释版 / 其他），以及：
- **目标读者**是谁？（开发者 / 课程评审 / 用户 / 自己复习）
- **形式偏好**？（Markdown 长文 / 分章节多文件 / 流程图为主 / 注释型）
- **重点突出**哪些内容？
确认后我可以开始动手产出对应文档。
