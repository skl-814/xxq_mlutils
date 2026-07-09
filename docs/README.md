# 线性回归与矩阵运算工具包文档

(由于作者太懒不想写文档，该文档由ChatGLM生成)

---

## 1. 项目概述

本项目是一个基于 C 语言的轻量级数学与机器学习工具库，主要包含以下功能：

1. **基础数据结构**：定义了 2D/3D 向量、动态数组等结构。
2. **简单线性回归模型**：实现了基于最小二乘法的二维线性回归模型训练与评估（包含 MSE、$R^2$、RMSE 指标）。
3. **矩阵运算**：提供了基础的 2x2 矩阵及 N 维矩阵的初始化与乘法运算。
4. **测试与数据生成**：包含用于验证矩阵乘法、线性回归的测试文件以及带噪声的线性数据生成器。

## 2. 目录结构 (仅核心文件)

```text
.
├── Makefile                 # 项目构建脚本
├── compile_flags.txt        # 编译器参数配置
├── a.c                      # 线性回归基础测试主程序
├── mb.c                      # 矩阵乘法测试主程序
├── test.c                   # 随机数据生成与线性回归测试主程序
└── utils                    # 核心工具库
    ├── matrix.c             # 矩阵运算实现
    ├── matrix.h             # 矩阵运算头文件
    ├── smath.c              # 统计与线性回归实现
    └── smath.h              # 统计与线性回头文件
```

## 3. 构建与运行

### 3.1 Makefile

使用 `clang` 作为默认编译器，支持以下构建目标：

- `make all` (或直接 `make`)：编译并生成 `test` 可执行文件。
- `make test`：编译 `test.c` 及其依赖的 `utils/smath.c`。
- `make a`：编译 `a.c`，生成基础线性回归测试程序。
- `make b`：编译 `mb.c`，生成矩阵乘法测试程序。
- `make lr`：编译 `a.c` 并链接 `tinyfiledialogs` 等外部库（生成带有对话框功能的 `lr` 程序）。
- `make clean`：清理生成的 `.exe`, `.a`, `.o` 文件。

### 3.2 compile_flags.txt

为支持 LSP (如 clangd) 的代码补全与语义分析，配置了头文件与链接库的搜索路径：

- 包含目录：`include`, `tinyfiledialogs`, `utils`
- 链接库：`raylib`, `gdi32`, `winmm`

---

## 4. 核心模块说明

### 4.1 `smath` 模块 (统计与线性回归)

**文件**: `utils/smath.h`, `utils/smath.c`

#### 4.1.1 数据结构

| 结构体名 | 描述 |
| :--- | :--- |
| `Vec2` / `Vec3` | 二维 / 三维双精度浮点向量。 |
| `LVector2` / `LVector3` | 动态数组，包含 `Vec2`/`Vec3` 指针和长度 `len`。 |
| `Array` | 一维双精度动态数组。 |
| `Array2d` | 二维动态数组，包含 `Array*` 和形状 `shape`。 |
| `data_1d_feature` | 一维数据统计特征（均值、最大/小值、求和、长度）。 |
| `model_evaluation` | 模型评估指标（MSE, $R^2$, 调整后 $R^2$, RMSE）。 |
| `linear2d_para` | 二维线性回归参数（斜率 `k`，截距 `b`）。 |
| `linear_2d_model` | 二维线性回归模型（包含参数 `para` 和评估结果 `evaluation`）。 |

#### 4.1.2 核心函数

- **数据初始化与 I/O**
  - `Array2d_init(Array2d* vec, Vec2 shape)`: 初始化二维数组并分配内存。
  - `print_LVector2(LVector2* lvec2, int prec)`: 格式化打印二维向量集。
  - `save_vec_to_file(...)`: 将向量数据保存至文件。
- **统计与特征计算**
  - `get_data_1d_feature(...)`: 计算一维数组的基础统计特征（最大、最小、均值、求和）。
- **模型训练与评估**
  - `calc_2d_linear_least_squares(linear_2d_model* model, const LVector2 data, const bool need_evaluate)`: 
    - **核心方法**：使用最小二乘法公式计算线性回归参数 $k$ 和 $b$。
    - 若 `need_evaluate` 为 `true`，则同时计算 MSE、$R^2$ 和 RMSE 指标。
  - `fn_mse_model_with_data(...)`: 计算模型在给定数据上的均方误差 (MSE)。
  - `fn_R_2_model_with_data(...)`: 计算决定系数 ($R^2$)。
- **模型预测**
  - `pred_2d_linear(...)`: 单点预测。
  - `pred_2d_linear_vec(...)`: 批量预测，将结果直接写入 `LVector2` 的 `y` 分量。
- **信息展示**
  - `show_linear_2d_model_info(...)`: 在控制台打印模型方程及各项评估指标。

---

### 4.2 `matrix` 模块 (矩阵运算)

**文件**: `utils/matrix.h`, `utils/matrix.c`

#### 4.2.1 数据结构

| 结构体名 | 描述 |
| :--- | :--- |
| `Mshape` | 矩阵形状（行数 `lines`，列数 `rows`）。 |
| `Matrixlf2` | 固定 2x2 矩阵（元素 `a11, a12, a21, a22`）。 |
| `MatrixNN` | 动态 N 维矩阵（二维指针 `**matrix` 和形状 `shape`）。 |

#### 4.2.2 核心函数

- `get_integer_length(long long num)`: 获取数字的十进制位数（用于打印对齐）。
- `print_Matrixlf2(Matrixlf2 m)`: 打印 2x2 矩阵。
- `mul_Matrixlf2(...)`: 执行 2x2 矩阵乘法，结果存入 `mrt`。
- `init_MatrixNN(...)`: 动态分配 N 维矩阵内存，并使用指定值 `fillwith` 填充。
- `print_MatrixNN(...)`: (实现中) 动态格式化打印 N 维矩阵。

---

## 5. 测试程序说明

### 5.1 `a.c` - 基础线性回归测试

- **功能**：手动构造一个长度为 20 的数据集 `y = x + 2`。
- **流程**：调用 `print_LVector2` 打印数据集，随后调用 `calc_2d_linear_least_squares` 训练模型，最后调用 `show_linear_2d_model_info` 输出结果。
- **预期**：模型应拟合出 $k \approx 1$, $b \approx 2$，且 MSE 接近 0，$R^2$ 接近 1。

### 5.2 `mb.c` - 2x2 矩阵乘法测试

- **功能**：初始化两个 2x2 矩阵 `ma` 和 `mb`，调用 `mul_Matrixlf2` 将其相乘。
- **流程**：打印原矩阵和乘积结果矩阵 `mc`。

### 5.3 `test.c` - 随机数据回归测试

- **功能**：包含一个自定义的随机数生成函数 `randint2`，用于生成带有随机偏置的测试数据。
- **核心函数**：
  - `randint2(Vec2 range)`: 根据给定的范围生成随机浮点数。
  - `gen_test_data_linear_2d_vec(...)`: 生成指定数量、指定定义域和值域范围、且带有一定噪声的一元线性数据点。
- **流程**：生成 20 组带噪声的数据点，在控制台打印，然后训练线性回归模型并输出评估指标。
