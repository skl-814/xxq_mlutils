# API 参考：utils/regression.c / regression.h

> 本文档聚焦 `ourproj/f.c` 中实际调用的回归 API。弹性网络坐标下降是 f.c 模型训练的核心算法。

---

## 数据结构

### `linear_Nd_model` —— N 维线性模型

```c
typedef struct {
    double* k;       // 系数数组：k[0] = bias, k[1..degree] = 各特征权重
    size_t degree;   // 特征数（= n_features = 11）
} linear_model_para_Pn;

typedef struct {
    linear_model_para_Pn para;
    model_evaluation evaluation;  // MSE, R², R²_adj, RMSE 等评估值
} linear_Nd_model;
```

**模型含义**（在归一化空间）：
$$ \hat{y}_{\text{normed}} = k_0 + k_1 x_1 + k_2 x_2 + \cdots + k_{11} x_{11} $$

---

## API（f.c 使用）

### `elasticNet_corrod_drop_iter()` —— 一次坐标下降迭代

```c
void elasticNet_corrod_drop_iter(linear_Nd_model* model, const Dataset ds,
                                  const double lambda, const double alpha);
```

- **功能**：对模型执行**一轮**坐标下降迭代（遍历所有 11 个特征，依次更新系数）。每轮复杂度 $O(n \cdot p)$ = 样本数 × 特征数。
- **参数**：
  - `model` — 模型，`para.k[]` 会被就地更新
  - `ds` — 训练数据（特征矩阵 + 目标值），**需已 Z-score 归一化**
  - `lambda` — 正则化强度 $λ$（整体惩罚力度）
  - `alpha` — L1/L2 混合比 $α$（1 = 纯 Lasso，0 = 纯 Ridge）
- **返回**：无（`model->para.k[]` 原地修改）

**更新公式**（对每个特征 $j$）：

$$ \beta_j^{\text{new}} = \frac{\operatorname{soft}\left( \frac{\rho_j}{z_j},\; \frac{\lambda \alpha}{z_j / n} \right)}{1 + \dfrac{\lambda (1-\alpha)}{z_j / n}} $$

其中：
- $\rho_j = \sum_i r_i \cdot x_{ij}$ — 残差与特征的相关系数
- $z_j = \sum_i x_{ij}^2$ — 特征二阶矩
- $\operatorname{soft}(z, \gamma) = \operatorname{sign}(z) \cdot \max(|z| - \gamma, 0)$ — 软阈值函数

**偏置更新**（一轮迭代结束后）：
$$ k_0 = \frac{1}{n} \sum_{i=1}^{n} \left( y_i - \sum_{j=1}^{p} k_j \cdot x_{ij} \right) $$

**f.c 调用位置**：第 448、526 行
```c
// 网格搜索中的训练
for (int it = 0; it < max_iter; it++) {
    elasticNet_corrod_drop_iter(&state->model, ds_tr, lambda, alpha);
}

// 全集重训练
for (int it = 0; it < max_iter; it++) {
    elasticNet_corrod_drop_iter(&state->model, state->ds,
                                state->best_lambda, state->best_alpha);
}
```

---

### `pred_nd_linear_arr()` —— 单个样本预测

```c
double pred_nd_linear_arr(const linear_Nd_model model,
                          const double* inputs, const size_t count);
```

- **功能**：用已训练好的模型对单个样本做线性预测。
- **参数**：
  - `model` — 训练好的模型
  - `inputs` — 长度为 `count` 的 **归一化** 特征值数组
  - `count` — 特征数（= `model.para.degree`）
- **返回**：归一化空间中的预测值 $\hat{y}_{\text{normed}}$

```c
// 实现本质：k[0] + k[1]*x[0] + k[2]*x[1] + ... + k[degree]*x[degree-1]
double result = model.para.k[0];
for (size_t i = 0; i < count; i++)
    result += model.para.k[i + 1] * inputs[i];
return result;
```

**f.c 调用位置**：第 947 行（预测场景核心）
```c
double pred_norm = pred_nd_linear_arr(state->model, normed, n_features);
// 然后反归一回原始尺度
state->pred_result = denorm_prediction_Zscore(pred_norm, state->nconf, n_features);
```

---

### `pred_nd_linear_batch_vMatrix_arr()` —— 批量预测

```c
size_t pred_nd_linear_batch_vMatrix_arr(const linear_Nd_model model,
                                         const vMatrix matrix, double* output);
```

- **功能**：对 `matrix` 的每一行应用 `pred_nd_linear_arr`，结果写入 `output[]`。
- **参数**：
  - `model` — 训练好的模型
  - `matrix` — 特征矩阵（每行一个样本）
  - `output` — 预先分配好的数组（需 `matrix.shape.lines` 个元素）
- **返回**：预测的样本数（等于 `matrix.shape.lines`）

**f.c 调用位置**：多处（第 440、455、466、531 行等）
```c
// 评估测试集 MSE 时批量预测
double* out = calloc(ds_te.data.shape.lines, sizeof(double));
pred_nd_linear_batch_vMatrix_arr(state->model, ds_te.data, out);
double mse = calc_mse_carr(ds_te.target.y_reg, out, ds_te.data.shape.lines);
free(out);
```

---

### `soft_threshholding()` —— 软阈值函数

```c
double soft_threshholding(const double zeta, const double gamma);
```

- **功能**：实现软阈值算子 $\operatorname{soft}(z, \gamma)$。
- **数学定义**：
  $$
\operatorname{soft}(z, \gamma) = 
\begin{cases}
z - \gamma & \text{if } z > \gamma \\
0 & \text{if } |z| \le \gamma \\
z + \gamma & \text{if } z < -\gamma
\end{cases}
  $$

- **等价形式**：$\operatorname{sign}(z) \cdot \max(|z| - \gamma, 0)$
- **f.c 不直接调用**，由 `elasticNet_corrod_drop_iter()` 内部使用。

```c
// 实现完全等价于公式
double soft_threshholding(const double zeta, const double gamma) {
    if (zeta > gamma) return zeta - gamma;
    if (zeta < -gamma) return zeta + gamma;
    return 0.0;
}
```

---

### 辅助函数（f.c 未直接使用，但为完整注册）

```c
// 符号函数
int sign(const double x);

// Lasso 坐标下降（单次迭代）
void lasso_corrod_drop_iter(linear_Nd_model* model, const Dataset ds,
                             const double learn_rate, const double lambda);

// 单样本预测（数组传入）
double pred_nd_linear_arr(const linear_Nd_model model,
                          const double* inputs, const size_t count);
// 单样本预测（VecN 传入）
double pred_nd_linear_vecn(const linear_Nd_model model, const VecN inputs);

// 批量预测（二维 double 数组）
size_t pred_nd_linear_batch_arr_arr(const linear_Nd_model model,
                                     const double** inputs,
                                     const size_t count, double* output);

// Ridge 回归梯度下降（单参数更新）
void calc_Nd_linear_grad_loss_j_ridge(const linear_Nd_model* model,
    const size_t para_id, const vMatrix src, const vVecN expect,
    const double lambda, const double learn_rate, const size_t max_iter);

// 损失函数计算
double fn_loss_j_ridge(const linear_Nd_model model, const double lambda,
                       const double* src, const double* output, const size_t count);
double fn_loss_j_lasso(const linear_Nd_model model, const double lambda,
                       const double* src, const double* output, const size_t count);

// 打印模型系数（调试用）
void show_linear_Nd_model(const linear_Nd_model model);
```

---

## 典型训练调用序列（f.c）

```c
// 1. 初始化模型参数为零
memset(model.para.k, 0, k_size * sizeof(double));

// 2. 循环调用坐标下降
for (int it = 0; it < max_iter; it++) {
    elasticNet_corrod_drop_iter(&model, ds_train, lambda, alpha);
    // 每 N 次记录一次损失
}

// 3. 批量预测 + MSE 评估
double* out = calloc(ds_test.data.shape.lines, sizeof(double));
pred_nd_linear_batch_vMatrix_arr(model, ds_test.data, out);
double mse = calc_mse_carr(ds_test.target.y_reg, out, ds_test.data.shape.lines);
free(out);

// 4. 单样本预测（用户输入时）
double normed_input[11];  // 从用户输入归一化得来
double pred_norm = pred_nd_linear_arr(model, normed_input, 11);
double pred_raw = denorm_prediction_Zscore(pred_norm, nconf, 11);
```

---

## 重要注意事项

1. **数据必须归一化**：坐标下降假设数据已 Z-score 归一化。如果输入原始数据，算法行为不可预测。
2. **lambda_max 路径**：λ 从大到小等比衰减，搜索空间覆盖从"全部为零"到"几乎无正则化"的全范围。
3. **坐标下降的特性**：每次只更新一个系数（解析解），不需要设置学习率，训练稳定且快速。
4. **弹性网络 = L1 + L2**：L1（软阈值）做特征选择；L2（分母缩放）防止过拟合。α 控制二者比重。