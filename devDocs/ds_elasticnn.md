# Elastic Net - Mohs Hardness Predictor (f.c)

## 项目状态 ✅ 已完成

`ourproj/f.c` 实现了完整的弹性网络回归桌面应用，使用 raylib 图形库。

## 工作流（已实现）

- [x] CSV 读取器（`readcsv_mineraldataset`）
- [x] 存储到 `Dataset` ds
- [x] Z-score 归一化（特征 + 目标值）
- [x] 训练模型 — 网格搜索 + 坐标下降

### 训练流程

1. 读取 mineral CSV（13 列，11 特征，~620 样本）
2. 归一化（Z-score）
3. 网格搜索子集（300 样本）：10 alpha × 30 lambda × 3 repeats = 900 次循环
4. 每帧一个格子，实时更新进度条 + MSE 热力图
5. 搜索完成后用最佳参数在全数据集上重训练

## GUI 五场景

### 1. Cover（封面）
- 标题、简介、训练状态摘要

### 2. Data View（数据视图）
- 散点图展示任意两个特征
- 点击/←→键切换 X/Y 轴特征
- 信息面板显示样本数、特征数、目标字段

### 3. Train（训练场景）
- **左侧**：控制面板
  - 加载/重新加载数据按钮
  - 训练参数显示（max_iter, alpha 范围, lambda 数量, repeats）
  - 训练完成后可键盘调整 max_iter（←/→）和 n_repeats（↑/↓）
  - 开始训练/重训练按钮
  - 进度条 + 状态文本
  - 训练完成后显示最佳 alpha、lambda、MSE、Orig RMSE
- **右侧**：MSE 网格热力图（`PlotHeatmap_text`）
  - X 轴：lambda（30 个，等比衰减）
  - Y 轴：alpha（10 个，0.1~1.0）
  - 颜色：绿色=低 MSE（好）→ 红色=高 MSE（差）
  - 每个格子显示 MSE 数值

### 4. Predict（预测）
- 11 个特征输入框（三列布局），含默认值
- Tab 切换焦点，键盘输入数字/./-
- 点击 "Predict Hardness" 进行预测
- 显示预测的莫氏硬度值
- 内部自动归一化 → 预测 → 反归一化

### 5. About（关于）
- 项目名称、作者、课程信息
- 技术栈说明，数据来源

## 关键特性

- **增量训练**：网格搜索按帧推进，界面不卡死
- **MSE 热力图**：直观显示超参数搜索空间
- **键盘调整参数**：训练后可调整 max_iter / n_repeats 立即重训练
- **全自动流程**：从数据加载到搜索到重训练一键完成

## 数据

- 数据集：Mineral Dataset Supplementary Info（~620 samples）
- 来源：https://data.mendeley.com/datasets/jm79zfps6b/1
- 特征：11 个矿物物理化学属性
- 目标：莫氏硬度（Mohs Hardness）