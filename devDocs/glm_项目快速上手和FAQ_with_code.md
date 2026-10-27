# 弹性网络矿物硬度预测器 — 项目协助开发者入门文档
> **目标读者**：理工类（非计科专业）大学生，学过高等数学（微积分），但线性代数和概率统计基础较弱。
> **文档目标**：帮助读者快速上手项目，理解整体架构、数学原理、C 语言代码实现细节，并能协助后续开发与调试。
---
## 第一部分：架构总览与代码骨架
### 1. 程序定位与技术栈
本程序是一个基于 **raylib** 图形库开发的桌面机器学习应用。它使用 **弹性网络回归** 算法，通过输入矿物的 11 种物理化学特征来预测其**莫氏硬度**。整个项目完全使用 C 语言编写，没有借助任何现成的机器学习框架，从数据读取、矩阵运算到图形界面的按钮，均采用**底层手写**实现。
### 2. 核心数据结构：AppState (程序的"大脑")
C 语言没有面向对象的类，本项目通过一个名为 `AppState` 的全局结构体（struct）来集中管理程序运行时的所有状态。你可以将它理解为程序的大脑，它包含了以下几块区域：
```c
typedef struct {
    // === 数据区 ===
    Dataset ds;                 // 主数据集（特征矩阵 + 目标硬度值）
    linear_Nd_model model;      // 训练好的线性模型，核心是系数数组 para.k[]
    norm_info nconf;            // 归一化配置（记录每个特征的均值和标准差）
    // === 训练状态区 ===
    TrainStatus train_status;   // 状态机：记录当前训练到哪一步了
    double best_alpha;          // 网格搜索找到的最佳 alpha
    double best_lambda;         // 网格搜索找到的最佳 lambda
    double best_mse;            // 对应的最小均方误差
    // === 搜索中间态 ===
    int search_ai, search_li;   // 当前搜索到第几个 alpha / lambda
    double search_mse_acc;      // 累加 MSE 用于求平均
    // === 预测输入区 ===
    double pred_input[11];      // 存储用户输入的 11 个数值
    char pred_input_buf[11][32];// 存储用户敲击的字符串
    int pred_focus;             // 当前哪个输入框被高亮选中
} AppState;
```
**代码亮点**：在程序初始化时 `app_init()` 中，使用了一行 `memset(state, 0, sizeof(AppState));`。这在 C 语言中非常关键，它把结构体里的所有字节都清零，避免了未初始化的内存残留"垃圾值"导致程序随机崩溃的问题。
### 3. 状态机设计：TrainStatus
训练过程被设计为一个**状态机**，包含 4 个阶段：
```c
typedef enum {
    TS_IDLE = 0,      // 空闲（还没开始训练）
    TS_SEARCHING,     // 网格搜索中（每帧算一点）
    TS_RETRAINING,    // 用最优参数在全集上重新训练
    TS_DONE           // 训练完成
} TrainStatus;
```
在主循环中，程序通过 `switch` 语句或 `if` 判断当前状态，决定每一帧要执行什么操作。状态转换严格遵循：`IDLE → SEARCHING → RETRAINING → DONE`。
### 4. 帧驱动机制与主循环
raylib 是一个基于"游戏循环"的图形库。程序以每秒 30 帧（30 FPS）的速度不断刷新窗口。主循环代码结构如下：
```c
while (!WindowShouldClose()) { // 用户点叉才退出
    scene_train_update(&state); // 每帧推进一格训练进度
    BeginDrawing();
    ClearBackground(RAYWHITE);
    draw_nav_bar(&current_scene, state.font); // 绘制顶部导航栏
    switch (current_scene) {                  // 根据当前场景绘制不同内容
        case SCENE_TRAIN: scene_train_draw(&state); break;
        // ... 其他场景
    }
    EndDrawing();
}
```
**技术亮点**：将耗时的网格搜索拆分成 540 个小任务，每帧只执行一个任务。这样在训练期间界面不会卡死，用户能实时看到进度条更新和损失曲线的动态绘制。
---
## 第二部分：训练算法详解与代码实现（数学原理篇）
本部分结合高等数学知识与 C 语言代码实现，解释算法是如何落地的。
### 1. 弹性网络的损失函数与正则化
我们要预测矿物硬度 $y$，假设它与 11 个特征 $x_1, \dots, x_{11}$ 满足线性关系 $\hat{y} = k_0 + \sum k_j x_j$。普通线性回归容易过拟合，弹性网络引入了正则化惩罚项：
$$ \text{Loss} = \frac{1}{2n} \sum (y_i - \hat{y}_i)^2 + \lambda \left[ \alpha \sum |k_j| + (1-\alpha) \sum k_j^2 \right] $$
- $\lambda$ 控制整体惩罚力度。
- $\alpha$ 控制 L1 (Lasso) 和 L2 (Ridge) 的比例。L1 产生稀疏解（系数为 0），L2 防止过拟合。
### 2. Z-score 归一化的代码实现
不同特征尺度差异极大，在微积分视角下，大数值特征的一点点扰动会掩盖小数值特征的作用。因此必须做 Z-score 归一化：
$$ x_{\text{normed}} = \frac{x - \mu}{\sigma} $$
在预测场景的代码中，这一步被精确实现：
```c
double normed[11];
for (int i = 0; i < n_features; i++) {
    double a = state->nconf._info[i].ave;    // 训练时记录的均值 μ
    double s = state->nconf._info[i].stdvar; // 训练时记录的标准差 σ
    // s > 1e-12 是为了防止除以 0 导致程序崩溃
    normed[i] = (s > 1e-12) ? (state->pred_input[i] - a) / s : 0.0; 
}
```
### 3. 坐标下降算法
求解弹性网络没有直接的矩阵求逆公式（因为 L1 项不可导）。代码采用了**坐标下降法**：每次固定其他所有系数，只优化一个系数 $k_j$。这把高维优化问题变成了一元函数求极值问题，可以直接得到解析解。
核心更新公式为：
$$ k_j^{\text{new}} = \frac{\operatorname{soft}\left( \frac{\rho_j}{z_j},\; \frac{\lambda \alpha}{z_j / n} \right)}{1 + \frac{\lambda (1-\alpha)}{z_j / n}} $$
其中分子用到了软阈值函数：
$$ \operatorname{soft}(z, \gamma) = \operatorname{sign}(z) \cdot \max(|z| - \gamma, 0) $$
**通俗理解**：如果特征 $x_j$ 与当前残差的相关性 $\rho_j$ 不够大，算出来的 $z$ 小于阈值 $\gamma$，软阈值函数直接输出 0——这就是 L1 正则化自动剔除不重要特征的数学原理。分母中的 $1 + \dots$ 项则是 L2 正则化带来的等比缩小效果。
在代码中，这个算法封装在 `utils/regression.c` 的 `elasticNet_corrod_drop_iter()` 中。在 `f.c`（最新版）中被循环调用 400 次：
```c
for (int it = 0; it < MAX_ITER; it++) { // MAX_ITER 宏定义为 400
    elasticNet_corrod_drop_iter(&state->model, ds_tr, lambda, alpha);
    // 每隔一定次数记录一次 MSE，用于画右侧的损失曲线
}
```
### 4. 网格搜索与 $\lambda_{\max}$ 路径推导
网格搜索遍历 6 个 $\alpha$ $\times$ 30 个 $\lambda$ $\times$ 3 次重复 = 540 次训练。$\lambda$ 的取值不是随便定的，而是基于 KKT 条件推导出的最大值 $\lambda_{\max}$：
$$ \lambda_{\max} = \frac{1}{\alpha} \cdot \max_{j} \left| \frac{1}{n} \sum_{i=1}^{n} x_{ij} (y_i - \bar{y}) \right| $$
这个公式表示：**让所有系数刚好被压缩到零的最大 lambda 临界值**。代码实现如下：
```c
double compute_lambda_max(const Dataset ds, double alpha) {
    // ... 计算 y_bar (硬度的均值) ...
    for (size_t j = 0; j < p; j++) {       // 遍历每个特征
        for (size_t i = 0; i < n; i++) {   // 遍历每个样本
            sum_xy += xi * (ds.target.y_reg[i] - y_bar);
        }
        double val = fabs(sum_xy) / (double)n; // 取绝对值除以 n
        if (val > lambda_max) lambda_max = val;
    }
    return lambda_max / effective_alpha * 1.01; // 乘 1.01 确保覆盖
}
```
然后通过 `generate_lambda_sequence()` 生成从 $\lambda_{\max}$ 到 $\lambda_{\max} \times 0.001$ 的**等比数列**。在对数尺度上等距取点，是因为 $\lambda$ 在低端变化更敏感。
### 5. CSV 数据读取的指针魔法
读取 CSV 时，每行有 13 列：`id, Hardness, f1, f2, ..., f11`。程序使用 `sscanf` 解析出 13 个 `double` 放入临时数组 `data_arr[13]`。然后：
```c
// 将特征写入矩阵的第 i 行
vMatrix_line_from_arr(dataset->data, data_arr + 2, i);
// 将硬度值存入目标数组
dataset->target.y_reg[i] = data_arr[1];
```
**代码细节**：`data_arr + 2` 是 C 语言特有的**指针偏移**语法。它表示从数组的第 3 个元素（索引 2）开始传参，刚好跳过了前面的 `id` 和 `Hardness`，只把后 11 个特征值塞进特征矩阵中。
---
## 第三部分：GUI 交互与底层数据处理细节
### 1. 手写按钮与碰撞检测
程序没有用复杂的 GUI 库，而是用最基础的画矩形函数 `DrawRectangleRec` 手写了按钮。检测点击的逻辑极其精简：
```c
int button_clicked(Rectangle bounds) {
    return CheckCollisionPointRec(GetMousePosition(), bounds) // 鼠标是否在区域内？
        && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);          // 鼠标左键是否松开？
}
```
**技术亮点**：检测的是**松开**（Released）而不是按下（Pressed）。这是优秀的 UI 设计——如果用户按下后发现点错了，只需按住鼠标移出按钮区域再松开，就不会触发点击，降低了误操作率。
### 2. 输入框的键盘过滤与焦点切换
C 语言的字符串处理非常底层，为了防止用户输入非法字符导致 `atof()` 转换崩溃，代码手动过滤了键盘输入：
```c
int key = GetCharPressed();
while (key > 0) {
    // 只接受数字、小数点、负号
    if ((key >= '0' && key <= '9') || key == '.' || key == '-') {
        if (key == '-' && len > 0) { /* 负号不在开头，拒绝 */ }
        else if (key == '.' && strchr(buf, '.')) { /* 已有小数点，拒绝 */ }
        else {
            buf[len++] = (char)key; // 追加字符
            buf[len] = '\0';        // 必须手动加字符串结束符 \0
            pred_input[i] = atof(buf); // 立即转换为 double 存储
        }
    }
    key = GetCharPressed(); // 处理队列中的下一个按键
}
```
如果用户按下 `Backspace`，代码会 `buf[--len] = '\0';` 截断最后一个字符。按下 `Tab` 键则让 `pred_focus` 加 1，跳到下一个输入框。
### 3. 数据视图与内存回收
在数据视图场景中，需要将特征矩阵的两列提取出来画散点图。由于绘图函数需要连续的点集数组，代码临时分配了内存：
```c
LVector2 points = {(Vec2*)calloc(n, sizeof(Vec2)), n}; // 动态分配 n 个点
vMatrix_row_to_LVector2(state->ds.data, &points, state->plot_col_x, state->plot_col_y);
PlotScatter(points, ...);
free(points.vector); // 用完必须立即释放！
```
**避坑指南**：C 语言没有垃圾回收机制。如果在 30 FPS 的主循环中 `calloc` 了内存却不 `free`，几秒钟内存就会占满导致程序崩溃。程序在退出时也通过 `app_cleanup()` 严格释放了所有 `malloc` 的资源。
---
## 第四部分：常见问题 FAQ
**Q1: 为什么网格搜索时用 300 条子集，而不直接用全部 620 条数据？**
540 次完整训练如果每次都用全量数据，总耗时会显著增加，导致界面长时间卡顿。300 条子集足以反映不同超参数组合的相对优劣。找到最佳组合后，再在第四步用全量数据进行最终训练，兼顾了搜索效率与最终模型精度。
**Q2: 为什么每帧只算一个网格格子？**
为了保持 30 FPS 的流畅交互。如果在一帧内跑完 540 次训练，界面会"假死"几秒钟。拆分到每帧一个格子后，用户能实时看到进度条走动、状态文本更新，以及右侧损失曲线的动态绘制。代码中通过 `search_li++; if (search_li >= N_LAMBDA) {...}` 实现了逐帧推进。
**Q3: 为什么在预测场景中，必须用训练集的均值和方差进行归一化？**
模型是在归一化后的数据空间中训练出来的，它认识的只是归一化后的 $x_{\text{normed}}$。如果用新数据重新计算 $\mu$ 和 $\sigma$，会导致预测空间错位。代码中特意读取了 `state->nconf._info[i].ave`（训练时保存的均值），确保空间映射一致。
**Q4: 为什么程序里到处都能看到 `1e-12` 这种极小的数字？**
为了**防止除以零**。在计算 $R^2$ 或标准差时，分母可能是某些项的求和。极端情况下分母为 0 会导致 C 语言计算出 `NaN` (Not a Number) 甚至崩溃。加上 `1e-12` 作为保底，既不影响正常数值精度，又保证了程序健壮性。
**Q5: 为什么 CSV 有 13 列但特征只有 11 个？**
13 列分别是：`id`（序号，无用）、`Hardness`（目标值，莫氏硬度）、以及 11 个矿物特征。代码中的 `data_arr + 2` 巧妙地利用指针偏移，跳过了前两列，只把后 11 个特征写入矩阵。
**Q6: 内存管理有哪些坑？为什么用完 `calloc` 必须 `free`？**
C 语言没有自动垃圾回收。如果动态分配了内存却不释放，程序运行期间占用的内存会越来越大，称为**内存泄漏**。在本程序的主循环中，如果散点图临时点集不 `free`，几分钟内程序就会吃光内存崩溃。因此必须严格遵循"谁分配，谁释放"的原则。
---
## 第五部分：技术关键点与亮点总结
如果你要接手或优化这个项目，请重点关注以下亮点：
1. **增量计算架构**：将重度计算任务（网格搜索）拆解到每一帧的 `scene_train_update` 中，是 GUI 应用处理耗时任务的最佳实践，无需引入复杂的多线程锁机制。
2. **底层字符串与指针操作**：利用 `sscanf` 解析 CSV，利用指针偏移 (`data_arr + 2`) 灵活切分数据，利用 `strchr` 防止重复小数点。这些是 C 语言底层处理数据的经典手法。
3. **Z-score 空间的对偶映射**：训练在归一化空间进行，预测时严格使用训练集的 $\mu$ 和 $\sigma$ 进行正向归一化和反向反归一化，保证了数学逻辑的严密性。
4. **坐标下降解析解**：绕开了梯度下降需要调学习率的痛点，利用一元函数求导得到软阈值解析解，训练极其稳定且快速。
5. **KKT 条件推导搜索上界**：基于最优化理论推导出 $\lambda_{\max}$，使得网格搜索的取值范围科学合理，不浪费算力在无效的超参数区间。
6. **防御性编程**：代码中大量使用 `1e-12` 防除零、`memset` 清空结构体防野指针、输入字符过滤防非法字符串，体现了较强的工程健壮性意识。
