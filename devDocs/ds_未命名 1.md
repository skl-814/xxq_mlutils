# 1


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
   $r_i = y_i - b$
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
\[
J_{\text{en}}(a,b) = \frac{1}{2n}\sum_{i=1}^n (y_i - b - a x_i)^2 + \lambda \left( \alpha|a| + \frac{1-\alpha}{2} a^2 \right)
\]
- `α = 1` 时为 Lasso，`α = 0` 时为 Ridge。
- 仍然可以用坐标下降，更新 `a` 时相当于先做岭收缩再做软阈值。

**单变量更新规则**：
先计算未惩罚解 \( a_{\text{ols}} \)，然后
\[
a_{\text{new}} = \frac{\mathcal{S}(a_{\text{ols}},\; \lambda \alpha / \bar{x^2})}{1 + \lambda(1-\alpha)/\bar{x^2}}
\]
其中 \(\bar{x^2} = \frac{1}{n}\sum x_i^2\)。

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
| 岭回归 | L2: \(a^2\) | 收缩但不为零 | 梯度下降 |
| Lasso | L1: \(\|a\|\) | 可为零（稀疏） | 坐标下降+软阈值 |
| 弹性网络 | 混合 L1+L2 | 稀疏且稳定 | 坐标下降（先岭后软阈值） |

上面的 C 代码给出了单变量情形下三种方法的简洁实现，你可以直接集成到 raylib 中进行可视化。如果需要扩展到多变量（多个特征），坐标下降的思想完全相同，只需逐个更新每个系数即可。






# 3

你提的归一化方法不太对，我帮你理清思路，然后告诉你在实现 Elastic Net 时该怎么做标准化。

---

## 你原来的想法为什么不行？
你写的是：

$$
x_{\text{norm}} = \frac{x}{\max - \min} \times \left(\frac{\text{MAX\_DOUBLE}}{2}\right)
$$

这个做法有几个严重问题：

1. **和实际数据分布无关**  
   乘上 `MAX_DOUBLE/2`（约 10³⁰⁸）会让所有数值变得巨大无比，之后的平方和、内积很容易**溢出成 inf**，或者因为数值范围太大导致舍入误差，模型根本不收敛。

2. **没有中心化**  
   直接除以范围再放大，数据的**均值不一定是 0**，比如全部是正数，那么均值也是个大正数。截距项 \(\beta_0\) 就会承载很大的偏置，而正则化惩罚通常不惩罚截距，这样会扭曲正则化的效果。

3. **不利用数据的标准差**  
   不同特征的离散程度不同，你只用范围，不能真正让它们处在“同等地位”上。

所以**千万不要**乘以 `MAX_DOUBLE` 之类的东西，数值计算的尺度要保持在合理范围内（通常让数据绝对值在 1 的数量级附近）。

---

## 正确的标准化方法：Z-score 标准化（推荐）

在 Elastic Net（包括 Ridge、Lasso）里，**每条特征**都必须经过**相同方式**的标准化，最标准的做法是：

$$
x'_{ij} = \frac{x_{ij} - \mu_j}{\sigma_j}
$$

其中：
- $\mu_j$ = 第 j 个特征在所有训练样本上的**均值**
- $\sigma_j$ = 第 j 个特征在所有训练样本上的**标准差**

### 这样做的目的
- 每个特征变换后**均值 = 0，标准差 = 1**
- 所有特征都在同一个数量级上，\(\lambda\) 对每个系数的惩罚才公平
- 新数据来的时候，用训练集上保存的 \(\mu_j, \sigma_j\) 去转换，不能重新算

---

## 具体操作步骤（和你写 C 代码有关）

### 1. 只对训练集求统计量
假设你有 N 个样本，P 个特征，数据存在二维数组 `X[N][P]`。

对每个特征 j：
```c
// 计算均值
sum = 0;
for (i = 0; i < N; i++) sum += X[i][j];
mean[j] = sum / N;

// 计算标准差
sum_sq = 0;
for (i = 0; i < N; i++) {
    diff = X[i][j] - mean[j];
    sum_sq += diff * diff;
}
std[j] = sqrt(sum_sq / N);   // 有时候用 N-1，影响不大，保持一致即可
```

### 2. 标准化训练集
```c
for (i = 0; i < N; i++)
    for (j = 0; j < P; j++)
        if (std[j] > 1e-12)    // 防止除以0
            X_norm[i][j] = (X[i][j] - mean[j]) / std[j];
        else
            X_norm[i][j] = 0;  // 常数特征，没有信息
```

目标值 Y 呢？  
对于回归问题，通常**也对 Y 做标准化**（减均值除标准差），这样预测完再反变换回去。  
或者你可以不对 Y 标准化，但需要小心截距的处理。为了简单稳妥，建议 Y 也标准化。

### 3. 预测时用同样的 mean, std
拿到了新的输入 `x_new[P]`：
```c
for (j = 0; j < P; j++)
    x_new_norm[j] = (x_new[j] - mean[j]) / std[j];
```
然后用模型预测得到 y_pred_norm，再反变换：
$$
y_{\text{pred}} = y_{\text{pred\_norm}} \times \sigma_y + \mu_y
$$

---

## 备选：Min-Max 归一化（你原来想法修正）

如果你坚持要用 min/max 的范围缩放，应该缩放到一个合理区间，如 \([0, 1]\) 或 \([-1, 1]\)，**不要乘以巨大的数**。

缩放公式：
$$
x' = \frac{x - \min}{\max - \min} \quad\text{得到 } [0,1]
$$
或者要对称：
$$
x' = 2 \times \frac{x - \min}{\max - \min} - 1 \quad\text{得到 } [-1,1]
$$

这样做虽然也可以，但对**离群点敏感**（一个极大值就把整个范围拉偏），通常不如 Z-score 稳健。Elastic Net 原论文和标准实现都用 Z-score 标准化。

---

## 为什么 Elastic Net 尤其需要标准化

Elastic Net 的损失函数是：
$$
\text{Loss} = \sum (y_i - \hat{y}_i)^2 + \lambda \left( \alpha \sum |\beta_j| + \frac{1-\alpha}{2} \sum \beta_j^2 \right)
$$
里面同时包含 L1 和 L2 惩罚，而这些惩罚直接作用在**系数大小**上。如果特征 A 的数量级是 1000，特征 B 是 0.001，那么要想达到相同的预测贡献，A 的系数会很小，B 的系数会很大，L1 惩罚会不公平地倾向于把 B 压成 0。标准化之后，所有特征对惩罚的“感受”相同，正则化才能正确工作。

---

## 直接给你的总结
- **不要**用 `max-min` 缩放再乘 `MAX_DOUBLE`。
- **一定要**用 Z-score 标准化：每个特征减均值除以标准差。
- 对预测目标 Y 也建议同样标准化，最后反变换回来。
- 训练时算出的均值和标准差必须保留，用于所有未来的数据。
- 注意处理标准差为 0 的特征（直接删除或置零）。
- 在 C 里实现的时候，先遍历数据算出均值和标准差，第二遍转换，然后开始跑弹性网络的坐标下降或其他优化。

你按这样做，数值稳定，模型表现也会正常。有什么不清楚的可以继续问。