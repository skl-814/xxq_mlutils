根据您的要求，我将 `ds_岭回归Lasso弹性网络C实现.md` 中的原有代码示例，替换为参考项目中实际的 C 语言代码实现。以下是更新后的文档内容：
---
# ds_岭回归Lasso弹性网络C实现
下面我用中文为你梳理岭回归、Lasso 回归与弹性网络的原理，并结合提供的项目代码，给出可运行的 C 语言实现片段。
---
## 1. 线性回归与正则化
对于多变量线性模型：
$$ \hat{y} = \beta_0 + \beta_1 x_1 + \dots + \beta_p x_p $$
普通最小二乘法（OLS）的目标是最小化残差平方和。当特征较多或数据较少时，容易过拟合。**正则化**通过在损失函数中加入参数大小的惩罚项来限制模型复杂度。
在参考项目中，模型由 `linear_Nd_model` 结构体表示，系数存储在 `para.k` 数组中（其中 `k[0]` 为偏置项）。
---
## 2. 岭回归 – L2 正则化
损失函数：
$$ J_{\text{ridge}} = \frac{1}{2n}\sum (y_i - \hat{y}_i)^2 + \frac{\lambda}{2} \sum_{j=1}^{p} \beta_j^2 $$
参考项目 `regression.c` 中实现了 Ridge 回归的梯度计算函数。
### C 语言实现（梯度下降计算）
```c
// 来源于 regression.c: calc_Nd_linear_grad_loss_j_ridge
void calc_Nd_linear_grad_loss_j_ridge(const linear_Nd_model* model, const size_t para_id,
                                      const vMatrix src, const vVecN expect,
                                      const double lambda, const double learn_rate,
                                      const size_t max_iter) {
    const size_t count = src.shape.lines;
    double grad_k_tmp[model->para.degree+1];
    
    for (size_t iter = 0; iter < max_iter; iter++) {
        // 清空梯度
        for (size_t i = 0; i <= model->para.degree; i++) grad_k_tmp[i] = 0.0;
        // 遍历所有样本计算梯度
        for (size_t j = 0; j < src.shape.lines; j++) {
            double pred = pred_nd_linear_arr(*model, vMatrix_getline_arr(src, j), model->para.degree);
            double err = expect.vector[j] - pred;
            
            grad_k_tmp[0] += -err; // 偏置项梯度
            for (size_t i = 1; i <= model->para.degree; i++) {
                double x = vMatrix_get(src, (Mposition) {j, i-1});
                grad_k_tmp[i] += -err * x;
            }
        }
        
        // 更新参数（包含 L2 正则化项）
        grad_k_tmp[0] /= count;
        model->para.k[0] -= learn_rate * grad_k_tmp[0];
        
        for (size_t i = 1; i <= model->para.degree; i++) {
            grad_k_tmp[i] /= count;
            grad_k_tmp[i] += lambda * model->para.k[i]; // L2 惩罚项梯度
            model->para.k[i] -= learn_rate * grad_k_tmp[i];
        }
    }
}
```
---
## 3. Lasso 回归 – L1 正则化
损失函数：
$$ J_{\text{lasso}} = \frac{1}{2n}\sum (y_i - \hat{y}_i)^2 + \lambda \sum_{j=1}^{p} |\beta_j| $$
参考项目使用**坐标下降法**，并在更新系数时使用软阈值函数。
### 3.1 软阈值算子
```c
// 来源于 regression.c
double soft_threshhloding(const double zeta, const double gamma) {
    double tmp = fabs(zeta) - gamma;
    double max = tmp > 0 ? tmp : 0;
    return sign(zeta) * max;
}
```
### 3.2 坐标下降法实现
```c
// 来源于 regression.c: lasso_corrod_drop_iter
void lasso_corrod_drop_iter(linear_Nd_model* model, const Dataset ds,
                            const double learn_rate, const double lambda) {
    const size_t n = ds.data.shape.lines;
    double r[n]; // 残差数组
    
    // 计算初始残差
    for (size_t i = 0; i < n; i++) {
        r[i] = ds.target.y_reg[i] - model->para.k[0];
    }
    // 遍历每个特征系数进行更新
    for (size_t i = 1; i <= model->para.degree; i++) {
        double sumrx = 0.0, sumxx = 0.0;
        
        // 计算相关系数和二阶矩
        for (size_t j = 0; j < n; j++) {
            double xi = vMatrix_get(ds.data, (Mposition) {j, i-1});
            sumrx += r[j] * xi;
            sumxx += xi * xi;
        }
        
        // OLS 解
        double a_ols = sumrx / sumxx;
        // 软阈值处理（L1 惩罚）
        double lambda1 = lambda * n / sumxx;
        double a_new = soft_threshhloding(a_ols, lambda1);
        
        model->para.k[i] = a_new;
        
        // 更新残差
        for (size_t j = 0; j < n; j++) {
            double xi = vMatrix_get(ds.data, (Mposition) {j, i-1});
            r[j] -= a_new * xi;
        }
    }
    // 最后更新偏置项
    model->para.k[0] = 0.0;
    double b_new = 0.0;
    for (size_t i = 0; i < n; i++) {
        b_new += ds.target.y_reg[i] - pred_nd_linear_arr(*model, vMatrix_getline_arr(ds.data, i), model->para.degree);
    }
    model->para.k[0] = b_new / n;
}
```
---
## 4. 弹性网络
结合 L1 与 L2 惩罚：
$$ J_{\text{en}} = \frac{1}{2n}\sum (y_i - \hat{y}_i)^2 + \lambda \left( \alpha \|\boldsymbol{\beta}\|_1 + \frac{1-\alpha}{2} \|\boldsymbol{\beta}\|_2^2 \right) $$
更新公式为：
$$ \beta_j^{\text{new}} = \frac{\operatorname{soft}\left( \rho_j / z_j,\; \lambda \alpha / \bar{z_j} \right)}{1 + \lambda(1-\alpha)/\bar{z_j}} $$
### C 语言实现
```c
// 来源于 regression.c: elasticNet_corrod_drop_iter
void elasticNet_corrod_drop_iter(linear_Nd_model* model, const Dataset ds,
                                 const double lambda, const double alpha) {
    const size_t n = ds.data.shape.lines;
    double r[n];
    
    for (size_t i = 0; i < n; i++) {
        r[i] = ds.target.y_reg[i] - model->para.k[0];
    }
    
    for (size_t i = 1; i <= model->para.degree; i++) {
        double sumrx = 0.0, sumxx = 0.0;
        for (size_t j = 0; j < n; j++) {
            double xi = vMatrix_get(ds.data, (Mposition) {j, i-1});
            sumrx += r[j] * xi;
            sumxx += xi * xi;
        }
        
        if (sumxx < 1e-12) {
            model->para.k[i] = 0.0;
            continue;
        }
        
        double a_ols = sumrx / sumxx;
        double sumxx_ave = sumxx / n;
        
        // 弹性网络特有的更新公式：先软阈值，再缩放
        double a_new = soft_threshhloding(a_ols, lambda * alpha / sumxx_ave) / 
                       (1 + lambda * (1 - alpha) / sumxx_ave);
        
        model->para.k[i] = a_new;
        
        for (size_t j = 0; j < n; j++) {
            double xi = vMatrix_get(ds.data, (Mposition) {j, i-1});
            r[j] -= a_new * xi;
        }
    }
    
    // 更新偏置项
    model->para.k[0] = 0.0;
    double b_new = 0.0;
    for (size_t i = 0; i < n; i++) {
        b_new += ds.target.y_reg[i] - pred_nd_linear_arr(*model, vMatrix_getline_arr(ds.data, i), model->para.degree);
    }
    model->para.k[0] = b_new / n;
}
```
---
## 5. 超参数选择：网格搜索与交叉验证
参考项目使用了**网格搜索**结合**重复随机划分**的方法，并使用了 `Dataset` 结构体来管理数据。
### 数据集划分
使用 `Dataset_split` 进行训练集与测试集的划分：
```c
// 来源于 dataset.c
// 将数据集 ds 按 test_size 比例划分为 ds_train 和 ds_test
int Dataset_split(const Dataset ds, Dataset* ds_train, Dataset* ds_test,
                  const double test_size, const int rseed);
```
### 网格搜索核心逻辑
根据 `ourproj_c_line_reader.md` 描述，搜索过程如下：
1.  **计算 Lambda 范围**：基于当前 Alpha 计算 `lambda_max`，并生成衰减序列。
2.  **迭代训练与评估**：对于每组 `(alpha, lambda)`，重复多次随机划分实验。
```c
// 伪代码逻辑示意 (基于 ourproj_c_line_reader.md 和 regression.c)
void perform_grid_search(AppState* state) {
    // f.c（最新版）使用 10 个 alpha，旧版仅 6 个
    const double alpha_vals[10] = {0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0};
    // lambda 序列生成参考 regression.c 的 generate_lambda_sequence 函数
    
    for (int ai = 0; ai < 10; ai++) {
        double alpha = alpha_vals[ai];
        // 计算 lambda_max 并生成序列...
        
        for (int li = 0; li < 30; li++) {
            double lambda = lambdas[li];
            double mse_sum = 0.0;
            
            // 重复实验以减少方差
            for (int rp = 0; rp < 3; rp++) {
                Dataset ds_train, ds_test;
                // 数据集划分
                Dataset_split(state->ds, &ds_train, &ds_test, 0.2, state->rseed);
                
                // 坐标下降训练 (调用 regression.c 中的函数)
                for (int iter = 0; iter < 400; iter++) {
                    elasticNet_corrod_drop_iter(&model, ds_train, lambda, alpha);
                }
                
                // 在测试集上预测并计算 MSE
                double mse = evaluate_model(model, ds_test);
                mse_sum += mse;
            }
            
            // 记录平均 MSE 最小的参数组合
            update_best_params(state, alpha, lambda, mse_sum / 3);
        }
    }
}
```
---
## 总结
| 方法 | 核心函数 | 特点 |
|------|----------|------|
| 岭回归 | `calc_Nd_linear_grad_loss_j_ridge` | 梯度下降，系数收缩但不为零 |
| Lasso | `lasso_corrod_drop_iter` | 坐标下降，系数可压缩为零（特征选择） |
| 弹性网络 | `elasticNet_corrod_drop_iter` | 坐标下降，结合软阈值与缩放因子 |
以上代码片段直接取自参考项目，展示了在 C 语言环境下实现正则化回归的实际结构，特别是如何利用 `vMatrix` 和 `Dataset` 结构体来管理多维数据。
