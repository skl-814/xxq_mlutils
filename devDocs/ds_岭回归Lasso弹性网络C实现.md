
下面我用中文为你梳理岭回归、Lasso 回归与弹性网络的原理，并给出可运行的 C 语言实现。最后简要说明如何用 raylib 绘制数据点和回归线来展示效果（不会花大量篇幅在 raylib 上）。

---

## 1. 线性回归与正则化

对于简单的单变量线性模型  
$$
\hat{y} = b + a x
$$
普通最小二乘法（OLS）的目标是最小化残差平方和：
$$
J(a,b) = \frac{1}{2n}\sum_{i=1}^n (y_i - (b + a x_i))^2
$$
当特征较多或数据较少时，容易过拟合。**正则化**通过在损失函数中加入参数大小的惩罚项来限制模型复杂度。

通常**截距 `b` 不参与正则化**，只惩罚斜率 `a`。

---

## 2. 岭回归 (Ridge Regression) – L2 正则化

损失函数：
$$
J_{\text{ridge}}(a,b) = \frac{1}{2n}\sum_{i=1}^n (y_i - b - a x_i)^2 + \frac{\lambda}{2} a^2
$$
- L2 惩罚 `a^2` 会使斜率收缩但不会变为 0。
- 有解析解（对单变量可公式求解），但我们用**梯度下降**实现，通用性更好。

**梯度计算**（只对 `a` 正则化）：
$$
\frac{\partial J}{\partial a} = -\frac{1}{n}\sum (y_i - b - a x_i)\,x_i + \lambda a
$$
$$
\frac{\partial J}{\partial b} = -\frac{1}{n}\sum (y_i - b - a x_i)
$$

### C 语言实现（梯度下降）

```c
// 岭回归梯度下降
void ridge_fit(float *x, float *y, int n, float *a, float *b,
               float lambda, float lr, int iterations) {
    *a = 0.0f;
    *b = 0.0f;
    for (int iter = 0; iter < iterations; iter++) {
        float grad_a = 0.0f, grad_b = 0.0f;
        for (int i = 0; i < n; i++) {
            float error = y[i] - (*b + *a * x[i]);
            grad_a += -error * x[i];
            grad_b += -error;
        }
        grad_a = grad_a / n + lambda * (*a);  // 正则项梯度
        grad_b /= n;

        *a -= lr * grad_a;
        *b -= lr * grad_b;
    }
}
```

---

## 3. Lasso 回归 (Lasso Regression) – L1 正则化

损失函数：
$$
J_{\text{lasso}}(a,b) = \frac{1}{2n}\sum_{i=1}^n (y_i - b - a x_i)^2 + \lambda |a|
$$
- L1 惩罚 `|a|` 可以将某些系数精确压缩到 0，起到**特征选择**的作用。
- 不可导，通常用**坐标下降法**（coordinate descent）或次梯度法。

### 坐标下降法（单变量 Lasso）

更新 `a` 时分两步：
1. 计算残差除去 `a` 的部分：  
   $ r_i = y_i - b $
2. 最小二乘解（未正则化）：
   $$
   a_{\text{ols}} = \frac{\sum r_i x_i}{\sum x_i^2}
   $$
3. 软阈值算子（soft-thresholding）：
   $$
   a_{\text{new}} = \mathcal{S}(a_{\text{ols}},\; \lambda') \quad \text{其中 } \lambda' = \frac{\lambda}{\frac{1}{n}\sum x_i^2}
   $$
   软阈值函数：
   $$
   \mathcal{S}(z, \gamma) = \text{sign}(z) \cdot \max(|z| - \gamma, 0)
   $$
4. 更新 `b`：不考虑正则化，直接用均值残差：
   $$
   b = \frac{1}{n}\sum (y_i - a x_i)
   $$

### C 语言实现（坐标下降）

```c
#include <math.h>

float soft_threshold(float z, float gamma) {
    if (z > gamma) return z - gamma;
    if (z < -gamma) return z + gamma;
    return 0.0f;
}

void lasso_fit(float *x, float *y, int n, float *a, float *b,
               float lambda, int max_iter) {
    *a = 0.0f;
    *b = 0.0f;

    // 预计算 sum_x2
    float sum_x2 = 0.0f;
    for (int i = 0; i < n; i++) sum_x2 += x[i] * x[i];

    for (int iter = 0; iter < max_iter; iter++) {
        // 更新 b（无正则化）
        float sum_res = 0.0f;
        for (int i = 0; i < n; i++) {
            sum_res += y[i] - (*a) * x[i];
        }
        *b = sum_res / n;

        // 更新 a（Lasso 软阈值）
        float num = 0.0f;
        for (int i = 0; i < n; i++) {
            float r = y[i] - (*b);
            num += r * x[i];
        }
        float a_ols = num / sum_x2;
        float gamma = lambda / (sum_x2 / n);  // 注意推导中的缩放
        *a = soft_threshold(a_ols, gamma);
    }
}
```

---

## 4. 弹性网络 (Elastic Net)

结合 L1 与 L2 惩罚：
$$
J_{\text{en}}(a,b) = \frac{1}{2n}\sum_{i=1}^n (y_i - b - a x_i)^2 + \lambda \left( \alpha|a| + \frac{1-\alpha}{2} a^2 \right)
$$
- `α = 1` 时为 Lasso，`α = 0` 时为 Ridge。
- 仍然可以用坐标下降，更新 `a` 时相当于先做岭收缩再做软阈值。

**单变量更新规则**：
先计算未惩罚解 $ a_{\text{ols}} $，然后
$$
a_{\text{new}} = \frac{\mathcal{S}(a_{\text{ols}},\; \lambda \alpha / \bar{x^2})}{1 + \lambda(1-\alpha)/\bar{x^2}}
$$
其中 $\bar{x^2} = \frac{1}{n}\sum x_i^2$。

### C 语言实现

```c
void elastic_net_fit(float *x, float *y, int n, float *a, float *b,
                     float lambda, float alpha, int max_iter) {
    *a = 0.0f;
    *b = 0.0f;
    float sum_x2 = 0.0f;
    for (int i = 0; i < n; i++) sum_x2 += x[i] * x[i];
    float mean_x2 = sum_x2 / n;

    for (int iter = 0; iter < max_iter; iter++) {
        // 更新 b
        float sum_res = 0.0f;
        for (int i = 0; i < n; i++) sum_res += y[i] - (*a) * x[i];
        *b = sum_res / n;

        // 更新 a
        float num = 0.0f;
        for (int i = 0; i < n; i++) {
            float r = y[i] - (*b);
            num += r * x[i];
        }
        float a_ols = num / sum_x2;
        float l1 = lambda * alpha / mean_x2;
        float l2 = lambda * (1.0f - alpha) / mean_x2;
        *a = soft_threshold(a_ols, l1) / (1.0f + l2);
    }
}
```

---

## 5. 使用 raylib 演示

我们将生成一组带噪声的线性数据，用三种方法拟合并绘制结果。raylib 只负责画点和线，核心计算使用上面的函数。

### 完整代码框架

```c
#include "raylib.h"
#include <stdlib.h>
#include <math.h>
#include <time.h>

#define N 100                     // 数据点数量
#define WIDTH 800
#define HEIGHT 600

// 将数据坐标映射到屏幕坐标
float mapX(float x, float xmin, float xmax) {
    return (x - xmin) / (xmax - xmin) * (WIDTH - 80) + 40;
}
float mapY(float y, float ymin, float ymax) {
    return HEIGHT - ((y - ymin) / (ymax - ymin) * (HEIGHT - 80) + 40);
}

int main() {
    // 生成合成数据: y = 2x + 1 + noise
    srand(42);
    float true_a = 2.0f, true_b = 1.0f;
    float x[N], y[N];
    float xmin = 0, xmax = 10, ymin = 0, ymax = 25;
    for (int i = 0; i < N; i++) {
        x[i] = ((float)rand()/RAND_MAX) * (xmax - xmin);
        y[i] = true_a * x[i] + true_b + 1.5f * ((float)rand()/RAND_MAX - 0.5f) * 5;
        if (y[i] < ymin) ymin = y[i];
        if (y[i] > ymax) ymax = y[i];
    }

    // 拟合参数
    float a_ridge, b_ridge;
    float a_lasso, b_lasso;
    float a_en, b_en;

    // 梯度下降次数，坐标下降次数
    ridge_fit(x, y, N, &a_ridge, &b_ridge, 0.5f, 0.01f, 5000);
    lasso_fit(x, y, N, &a_lasso, &b_lasso, 0.8f, 100);
    elastic_net_fit(x, y, N, &a_en, &b_en, 0.8f, 0.5f, 100);

    InitWindow(WIDTH, HEIGHT, "Regularization Demo");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);

        // 画数据点
        for (int i = 0; i < N; i++) {
            DrawCircle(mapX(x[i], xmin, xmax), mapY(y[i], ymin, ymax), 3, BLACK);
        }

        // 画拟合直线
        float x0 = xmin, x1 = xmax;
        // Ridge (红色)
        DrawLine(mapX(x0,xmin,xmax), mapY(b_ridge + a_ridge*x0, ymin, ymax),
                 mapX(x1,xmin,xmax), mapY(b_ridge + a_ridge*x1, ymin, ymax), RED);
        // Lasso (蓝色)
        DrawLine(mapX(x0,xmin,xmax), mapY(b_lasso + a_lasso*x0, ymin, ymax),
                 mapX(x1,xmin,xmax), mapY(b_lasso + a_lasso*x1, ymin, ymax), BLUE);
        // Elastic Net (绿色)
        DrawLine(mapX(x0,xmin,xmax), mapY(b_en + a_en*x0, ymin, ymax),
                 mapX(x1,xmin,xmax), mapY(b_en + a_en*x1, ymin, ymax), GREEN);

        DrawText("RED: Ridge   BLUE: Lasso   GREEN: ElasticNet", 10, 10, 20, DARKGRAY);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
```

- 将上面三个拟合函数与 `soft_threshold` 放在同一个文件里，即可编译。
- 编译命令（假设 raylib 已安装）：
  ```bash
  gcc -o demo demo.c -lraylib -lm
  ```

运行后，你会看到三个方法拟合出的直线差别很小（因为 λ 和 α 设置较小），但若增大 λ，Lasso 线会向 0 收缩甚至变为水平（`a=0`），这是特征选择效果的直观体现。

---

## 总结

| 方法 | 惩罚项 | 系数特征 | 实现方式 |
|------|--------|----------|----------|
| 岭回归 | L2: $a^2$ | 收缩但不为零 | 梯度下降 |
| Lasso | L1: $\|a\|$ | 可为零（稀疏） | 坐标下降+软阈值 |
| 弹性网络 | 混合 L1+L2 | 稀疏且稳定 | 坐标下降（先岭后软阈值） |

上面的 C 代码给出了单变量情形下三种方法的简洁实现，你可以直接集成到 raylib 中进行可视化。如果需要扩展到多变量（多个特征），坐标下降的思想完全相同，只需逐个更新每个系数即可。


---


你已经完成了弹性网络（Elastic Net）的实现以及 Z‑score 标准化，接下来要解决的核心问题是：**如何自动选择最优的超参数 λ（正则化强度）和 α（L1/L2 混合比例）**。

下面我会从原理、评估方法到 C 代码实现，完整说明如何用 **k 折交叉验证 + 网格搜索** 来找到这两个最佳值。

---

## 1. 超参数的作用回顾

在弹性网络中，损失函数为：

$$
J(\beta_0, \boldsymbol{\beta}) = \frac{1}{2n}\sum_{i=1}^{n}(y_i - \beta_0 - \mathbf{x}_i^T\boldsymbol{\beta})^2
+ \lambda\left( \alpha\|\boldsymbol{\beta}\|_1 + \frac{1-\alpha}{2}\|\boldsymbol{\beta}\|_2^2 \right)
$$

- **λ ≥ 0**：控制正则化的整体强度。λ 越大，系数收缩越厉害，模型越简单。
- **α ∈ [0, 1]**：平衡 L1 与 L2 惩罚。  
  α = 1 → Lasso（产生稀疏解）  
  α = 0 → Ridge（系数收缩但不为零）

我们的目标是找到一对 `(α, λ)` 使得模型在**未见过的新数据**上预测误差最小。

---

## 2. 评估准则：均方误差（MSE）

对于回归问题，通常使用均方误差来衡量模型好坏（越小越好）：

$$
\text{MSE} = \frac{1}{m}\sum_{i=1}^{m} (y_i - \hat{y}_i)^2
$$

其中 $ \hat{y}_i $ 是模型预测值，$ m $ 是样本数。如果需要，也可以用 RMSE 或 R²，但 MSE 足够直接。

---

## 3. K 折交叉验证（K‑Fold Cross‑Validation）

直接在整个训练集上计算 MSE 会高估模型性能（过拟合）。交叉验证能更准确地评估泛化能力。

**步骤（K 折）**：
1. 将全部数据随机分成 K 个大小相近的折（fold）。
2. 对于每一折 i（i=1…K）：
   - 将第 i 折作为**验证集**，其余 K‑1 折合并作为**训练集**。
   - 用训练集拟合模型（调用你的 `elastic_net_fit`）。
   - 在验证集上计算 MSE（或平均误差）。
3. 将 K 次验证的 MSE 取平均，得到该超参数组合的**交叉验证误差** `CV_error(α, λ)`。

典型 K 取 5 或 10。K 越大，评估越稳定但计算量也越大。

---

## 4. 网格搜索（Grid Search）

我们需要在 α 和 λ 的候选值构成的空间中搜索最优组合。

### 候选值设置建议
- **α**：通常在 [0, 1] 内均匀取几个点，例如 `{0.0, 0.2, 0.4, 0.6, 0.8, 1.0}`。
- **λ**：跨度很大，常用对数等间隔取值。可以先找到使所有系数恰好为 0 的 `λ_max`，然后从 `λ_max` 递减到 `λ_max * 1e-4` 左右，取 50~100 个点。  
  对于你的实现，可以直接给定一个经验范围，如 `λ = {0.001, 0.01, 0.1, 1, 10, 100}` 然后再细化。

### 整体流程
```
best_error = +∞
best_α = 0, best_λ = 0
对于 α 的每个候选值:
    对于 λ 的每个候选值:
        cv_err = cross_validation_error(α, λ, data, K)
        如果 cv_err < best_error:
            best_error = cv_err
            best_α = α
            best_λ = λ
```

---

## 5. C 语言实现框架

假设你已经将弹性网络扩展到了**多元回归**（多个特征），函数签名类似：
```c
void elastic_net_fit(float **X, float *y, int n, int p, float *beta, float *beta0,
                     float lambda, float alpha, int max_iter);
```
如果是单变量，也可类比。下面给出网格搜索 + K 折交叉验证的核心代码。

### 5.1 数据划分与交叉验证函数

我们需要把索引随机打乱，然后按顺序分配折。

```c
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>

// 计算预测值 y_pred = beta0 + X * beta
void predict(float **X, int n, int p, float *beta, float beta0, float *y_pred) {
    for (int i = 0; i < n; i++) {
        float val = beta0;
        for (int j = 0; j < p; j++) {
            val += X[i][j] * beta[j];
        }
        y_pred[i] = val;
    }
}

// 计算 MSE
float compute_mse(float *y_true, float *y_pred, int m) {
    float sum = 0.0f;
    for (int i = 0; i < m; i++) {
        float err = y_true[i] - y_pred[i];
        sum += err * err;
    }
    return sum / m;
}

// 单次 K 折交叉验证返回指定 (alpha, lambda) 的平均 MSE
float cross_val_elastic_net(float **X, float *y, int n, int p,
                            float lambda, float alpha, int K, int max_iter) {
    // 为索引创建随机排列
    int *indices = (int*)malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) indices[i] = i;
    // Fisher-Yates 洗牌
    for (int i = n-1; i > 0; i--) {
        int j = rand() % (i+1);
        int tmp = indices[i];
        indices[i] = indices[j];
        indices[j] = tmp;
    }

    int fold_size = n / K;
    float total_mse = 0.0f;
    int valid_folds = 0;

    for (int fold = 0; fold < K; fold++) {
        int start = fold * fold_size;
        int end = (fold == K-1) ? n : start + fold_size;
        int valid_n = end - start;
        int train_n = n - valid_n;
        if (valid_n == 0) continue;

        // 分配训练集和验证集（这里用动态分配，简化处理）
        float **X_train = (float**)malloc(train_n * sizeof(float*));
        float *y_train = (float*)malloc(train_n * sizeof(float));
        float **X_valid = (float**)malloc(valid_n * sizeof(float*));
        float *y_valid = (float*)malloc(valid_n * sizeof(float));

        // 填充训练集（不在当前折中的样本）
        int idx_train = 0, idx_valid = 0;
        for (int i = 0; i < n; i++) {
            if (i >= start && i < end) { // 验证集
                X_valid[idx_valid] = X[indices[i]];
                y_valid[idx_valid] = y[indices[i]];
                idx_valid++;
            } else { // 训练集
                X_train[idx_train] = X[indices[i]];
                y_train[idx_train] = y[indices[i]];
                idx_train++;
            }
        }

        // 拟合模型
        float *beta = (float*)calloc(p, sizeof(float));
        float beta0 = 0.0f;
        elastic_net_fit(X_train, y_train, train_n, p, beta, &beta0,
                        lambda, alpha, max_iter);

        // 验证集预测并计算 MSE
        float *y_pred = (float*)malloc(valid_n * sizeof(float));
        predict(X_valid, valid_n, p, beta, beta0, y_pred);
        float mse = compute_mse(y_valid, y_pred, valid_n);
        total_mse += mse;
        valid_folds++;

        // 释放
        free(X_train); free(y_train);
        free(X_valid); free(y_valid);
        free(beta);
        free(y_pred);
    }

    free(indices);
    return total_mse / valid_folds;
}
```

### 5.2 网格搜索主循环

```c
void find_best_params(float **X, float *y, int n, int p,
                      float *best_alpha, float *best_lambda,
                      int K, int max_iter) {
    // 候选超参数
    float alpha_candidates[] = {0.0, 0.2, 0.5, 0.8, 1.0};
    int n_alpha = sizeof(alpha_candidates) / sizeof(alpha_candidates[0]);
    // lambda 建议使用对数范围，这里简单列举
    float lambda_candidates[] = {0.001, 0.01, 0.1, 1.0, 10.0, 100.0};
    int n_lambda = sizeof(lambda_candidates) / sizeof(lambda_candidates[0]);

    float best_cv = FLT_MAX;
    *best_alpha = alpha_candidates[0];
    *best_lambda = lambda_candidates[0];

    // 可以加入进度输出
    for (int i = 0; i < n_alpha; i++) {
        for (int j = 0; j < n_lambda; j++) {
            float a = alpha_candidates[i];
            float l = lambda_candidates[j];
            float cv_err = cross_val_elastic_net(X, y, n, p, l, a, K, max_iter);
            printf("alpha=%.2f lambda=%.3f  CV_MSE=%.4f\n", a, l, cv_err);
            if (cv_err < best_cv) {
                best_cv = cv_err;
                *best_alpha = a;
                *best_lambda = l;
            }
        }
    }
    printf("Best: alpha=%.2f lambda=%.3f  CV_MSE=%.4f\n",
           *best_alpha, *best_lambda, best_cv);
}
```

### 5.3 关于 Z‑score 标准化的注意点

在交叉验证中必须**避免数据泄露**：
- **正确做法**：在每一折循环内，**只用训练集**计算均值和标准差，然后对训练集和验证集都使用这些统计量进行标准化。
- **简单但可接受的做法**：如果数据量较大且分布稳定，可以先对整个数据集做一次全局标准化，再进行交叉验证。这样会轻微引入验证集信息，但通常影响很小，实现起来也更简单。

如果已经有了一个 `zscore_normalize` 函数，建议将其改为接收均值、标准差指针，以便在交叉验证内部针对训练集单独计算。如果你希望我提供这部分代码的修改建议，可以告诉我。

---

## 6. 加速技巧与注意事项

1. **λ 序列优化**：先在一个较粗的网格上找到大致范围，再在其附近细化。
2. **热启动（warm start）**：当 λ 从大到小递减时，可以用上一个 λ 的系数作为当前 λ 的初始值，显著加快收敛。你的 `elastic_net_fit` 可以增加参数 `float *init_beta` 来实现。
3. **并行化**：不同超参数组合的评估是独立的，可以多线程并行（如使用 OpenMP）加速。
4. **固定随机种子**：在交叉验证前设置 `srand(seed)` 可保证结果可复现。

---

## 7. 总结

用交叉验证 + 网格搜索选择 (α, λ) 的完整步骤：
1. 定义 α 和 λ 的候选值网格。
2. 对每一对 (α, λ) 进行 K 折交叉验证，计算平均 MSE。
3. 选择使 CV 误差最小的组合。
4. 用该组合在**全部训练数据**上重新训练最终模型（为了更好的系数估计）。

上面的 C 代码框架可以直接集成到你现有的弹性网络实现中，只需根据你的数据结构稍作调整。如果有多个特征，记得在 `predict` 中加上相应的循环。

这样你就能自动找到最佳的正则化参数，让演示程序真正“智能”地选择模型。

---


完全可以！你自己实现的 `random_split` 函数完全可以用来进行超参数选择，只是需要**重复多次**并取平均，而不是只做一次随机划分。

---

## 1. 你现有的方法本质是 Holdout 验证

```
随机划分 → 训练集 + 验证集 → 训练模型 → 评估 MSE
```

**优点**：实现简单，直接调用你写好的函数。  
**缺点**：只做**一次**划分，评估结果很依赖随机种子，方差大，不够稳定。

在超参数搜索时，如果仅凭一次划分的结果选择 `(α, λ)`，很可能选中一个只在该特定划分上表现好、泛化能力并不强的组合。

---

## 2. 改进：重复随机子抽样验证（Repeated Holdout / Monte Carlo CV）

把“随机划分 → 训练 → 验证”这个过程**重复多次**（例如 10、20 次），然后计算平均验证误差，就能得到更稳健的超参数评估。

对每一组候选 `(α, λ)`：
1. 循环 `N_repeats` 次：
   - 调用你的 `random_split` 函数，按比例（如 80% 训练 / 20% 验证）划分数据。
   - **在训练集上**计算 Z‑score 的均值和标准差，并用它们标准化训练集和验证集（避免数据泄露）。
   - 在训练集上拟合弹性网络。
   - 在验证集上计算 MSE。
2. 将 `N_repeats` 次 MSE 求平均，作为该超参数的交叉验证误差。
3. 选择平均 MSE 最小的超参数组合。

这种做法既保留了你已实现的随机划分逻辑，又通过重复大幅降低了方差。

---

## 3. 与 K 折交叉验证的关系

K 折交叉验证可以理解为一种**更有组织的**重复验证：
- 它把数据分成 K 块，每块轮流做验证集，保证所有数据都被用到。
- K 折是固定划分，而你的方法是完全随机划分，两者本质上都是重采样评估。

你的方法完全可以替代 K 折，特别是当你的 `random_split` 已经实现得很顺手时。只需注意**重复次数要足够多**（≥ 10），以得到稳定估计。

---

## 4. C 代码示例

假设你已有的函数签名类似：
```c
// 随机划分，返回训练集和验证集的指针（你需要根据自己实现调整）
void random_split(float **X, float *y, int n, int p, float ratio,
                  float ***X_train, float **y_train, int *n_train,
                  float ***X_valid, float **y_valid, int *n_valid);
```

那么，用于评估一组超参数的函数可以这样写：

```c
// 重复随机验证
float repeated_holdout_mse(float **X, float *y, int n, int p,
                           float lambda, float alpha,
                           float train_ratio, int n_repeats, int max_iter) {
    float sum_mse = 0.0f;
    for (int r = 0; r < n_repeats; r++) {
        // 1. 随机划分
        float **X_train, **X_valid, *y_train, *y_valid;
        int n_train, n_valid;
        random_split(X, y, n, p, train_ratio,
                     &X_train, &y_train, &n_train,
                     &X_valid, &y_valid, &n_valid);

        // 2. Z-score 标准化（基于训练集计算均值/标准差）
        // 这里假设你有函数 zscore_fit_transform 作用于训练集，并 transform 验证集
        float *mean = (float*)calloc(p, sizeof(float));
        float *std = (float*)calloc(p, sizeof(float));
        compute_mean_std(X_train, n_train, p, mean, std);  // 自己实现
        apply_zscore(X_train, n_train, p, mean, std);
        apply_zscore(X_valid, n_valid, p, mean, std);
        // 注意 y 通常不做标准化，如果做了需同样基于训练集计算

        // 3. 拟合模型
        float *beta = (float*)calloc(p, sizeof(float));
        float beta0 = 0.0f;
        elastic_net_fit(X_train, y_train, n_train, p, beta, &beta0,
                        lambda, alpha, max_iter);

        // 4. 预测并计算 MSE
        float *y_pred = (float*)malloc(n_valid * sizeof(float));
        predict(X_valid, n_valid, p, beta, beta0, y_pred);
        float mse = compute_mse(y_valid, y_pred, n_valid);
        sum_mse += mse;

        // 清理（注意 X_train, X_valid 等可能由 random_split 分配，需相应释放）
        free(mean); free(std);
        free(beta); free(y_pred);
        // 释放 random_split 分配的内存...
        free_split_data(X_train, y_train, X_valid, y_valid);  // 假设你有清理函数
    }
    return sum_mse / n_repeats;
}
```

然后在网格搜索中调用它：

```c
void grid_search(float **X, float *y, int n, int p,
                 float train_ratio, int n_repeats, int max_iter) {
    float alpha_list[] = {0.0, 0.2, 0.5, 0.8, 1.0};
    float lambda_list[] = {0.001, 0.01, 0.1, 1.0, 10.0, 100.0};
    float best_mse = FLT_MAX, best_alpha, best_lambda;

    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 6; j++) {
            float mse = repeated_holdout_mse(X, y, n, p,
                                             lambda_list[j], alpha_list[i],
                                             train_ratio, n_repeats, max_iter);
            printf("α=%.2f λ=%.3f → CV_MSE=%.4f\n", alpha_list[i], lambda_list[j], mse);
            if (mse < best_mse) {
                best_mse = mse;
                best_alpha = alpha_list[i];
                best_lambda = lambda_list[j];
            }
        }
    }
    printf("Best: α=%.2f λ=%.3f\n", best_alpha, best_lambda);
}
```

---

## 5. 几个关键提醒

1. **标准化必须防泄露**：每次划分后，均值/标准差**只能**从训练集计算，再应用到验证集。这是正确评估泛化能力的前提。
2. **重复次数**：建议 `n_repeats` 取 10～30 次。太少不稳定，太多计算量会大增。
3. **随机种子**：为了结果可复现，可以在循环开始时用固定种子（如 `srand(42)`）或记录每次划分的种子。
4. **最终模型**：用找到的最佳 `(α, λ)` 在**全部数据**上重新训练（不再划分），得到最终用于演示的系数。
5. **计算效率**：如果数据量较大，网格搜索 + 多次重复可能会慢。可以先在一个粗网格上搜索，然后在最优区域附近细化。

---

## 6. 总结

你的 `random_split` 完全可以直接用来做超参数选择，只需：
- 把它套在一个重复循环里，取多次验证误差的平均值；
- 注意标准化不泄露；
- 用平均误差最小的那个参数对。

这本质上就是**重复随机子抽样验证**，一种可靠且灵活的超参数调优方法。既保留了你已有的代码，又克服了单次划分的高方差问题。