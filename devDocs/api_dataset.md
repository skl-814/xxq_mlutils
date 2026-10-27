# API 参考：utils/dataset.c / dataset.h

> 本文档聚焦 `ourproj/f.c` 中实际调用的 Dataset API，按使用频率排序。

---

## 数据结构

### `Dataset` —— 统一数据集容器

```c
typedef enum { TASK_REGRESSION, TASK_CLASSIFICATION, TASK_UNLABELED } TaskType;

typedef struct {
    vMatrix data;        // 特征矩阵（shape = {样本数, 特征数}）
    TaskType task;       // 任务类型
    union {
        double* y_reg;   // 回归目标值（TASK_REGRESSION）
        int* y_class;    // 分类标签（TASK_CLASSIFICATION）
    } target;
    LabelTable labtable; // 标签名 ↔ 整数映射
    bool normized;       // 是否已归一化
} Dataset;
```

### `norm_info` —— Z-score 归一化统计量

```c
typedef struct {
    double ave;    // 均值 μ
    double var;    // 方差 σ²
    double stdvar; // 标准差 σ
} row_statistics_info;

typedef struct {
    str norm_type;           // 归一化类型名称（如 "zscore"）
    int norm_type_id;        // 类型 ID
    row_statistics_info* _info;  // 每个特征（+ 目标值）的统计量
    size_t _info_count;      // 统计量个数
} norm_info;
```

---

## API（f.c 使用）

### `Dataset_init()` —— 初始化数据集

```c
Dataset* Dataset_init(Dataset* ds, const Mshape shape,
                      const TaskType task, const LabelTable labtable);
```

- **功能**：为特征矩阵分配 `shape.lines × shape.rows` 的空间，为目标值数组分配 `shape.lines` 个 `double` 空间。
- **参数**：
  - `ds` — 目标指针
  - `shape` — {样本数, 特征数}
  - `task` — `TASK_REGRESSION`（本程序固定回归）
  - `labtable` — 标签表（回归任务传 `(LabelTable){0}`）
- **返回**：`ds`（失败返回 NULL）
- **f.c 调用位置**：第 577、675 行
  ```c
  // 主数据集初始化
  Dataset_init(&state->ds, (Mshape){lines - 1, n_features},
               TASK_REGRESSION, (LabelTable){0});

  // 搜索子集初始化（300 条）
  Dataset_init(&state->search_ds, (Mshape){search_n, n_features},
               TASK_REGRESSION, (LabelTable){0});
  ```

---

### `Dataset_free()` —— 释放数据集

```c
void Dataset_free(Dataset* ds);
```

- **功能**：释放特征矩阵 (`vMatrix_free`) 和目标值数组，释放标签表。
- **f.c 调用位置**：多处
  ```c
  // 每轮重复后释放训练/测试子集
  Dataset_free(&ds_tr);
  Dataset_free(&ds_te);
  ```

---

### `Dataset_norm_Zscore()` —— 特征 Z-score 归一化

```c
int Dataset_norm_Zscore(Dataset* ds, norm_info nconf);
```

- **功能**：对特征矩阵的**每一列**做 Z-score 归一化：`x' = (x - μ) / σ`。计算每列的 μ 和 σ 存入 `nconf._info`。
- **参数**：
  - `ds` — 数据集（`data` 矩阵会被就地修改）
  - `nconf` — 预先分配好 `_info` 数组（至少 `features + 1` 个元素）
- **返回**：0 成功，非 0 失败。
- **前置条件**：`nconf._info` 已 `calloc` 好 `n_features + 1` 个元素。
- **f.c 调用位置**：第 590、665 行
  ```c
  Dataset_norm_Zscore(&state->ds, state->nconf);
  ```

---

### `Dataset_target_norm_Zscore()` —— 目标值 Z-score 归一化

```c
int Dataset_target_norm_Zscore(Dataset* ds, norm_info nconf);
```

- **功能**：对目标值数组 `y_reg[]` 做 Z-score 归一化。均值/标准差保存在 `nconf._info[n_features]` 位置（最后一个槽位）。
- **f.c 调用位置**：第 591、666 行
  ```c
  // 目标值也必须归一化——模型在归一化空间中学习
  Dataset_target_norm_Zscore(&state->ds, state->nconf);
  ```

---

### `Dataset_split()` —— 训练/测试集划分

```c
int Dataset_split(const Dataset ds, Dataset* ds_train, Dataset* ds_test,
                  const double test_size, const int rseed);
```

- **功能**：随机打乱索引后划分为训练集和测试集。**不修改原始数据集**，为新数据集分配内存。
- **参数**：
  - `ds` — 完整数据集（只读）
  - `ds_train`, `ds_test` — 输出，需未初始化或已 free
  - `test_size` — 测试集比例（如 0.2 = 20%）
  - `rseed` — 随机种子（保证可复现）
- **返回**：0 成功。
- **f.c 调用位置**：第 434 行
  ```c
  Dataset_split(state->search_ds, &ds_tr, &ds_te, 0.2, split_seed);
  // 每帧一次划分，不同格子用不同 split_seed
  ```

---

### `denorm_prediction_Zscore()` —— 预测值反归一化

```c
double denorm_prediction_Zscore(double normed_value,
                                const norm_info nconf, size_t target_row);
```

- **功能**：将归一化空间中的预测值还原为原始尺度：`raw = normed × σ + μ`
- **参数**：
  - `normed_value` — 模型输出的归一化预测值
  - `nconf` — 训练时保存的归一化统计量
  - `target_row` — 目标值在 `_info` 数组中的索引（通常是 `n_features`）
- **返回**：原始尺度的预测值。
- **f.c 调用位置**：第 948 行
  ```c
  state->pred_result = denorm_prediction_Zscore(pred_norm, state->nconf, n_features);
  // 将归一化空间的 ŷ 还原为莫氏硬度
  ```

---

## f.c 中的典型用法模式

```c
// === 1. 初始化 norm_info 结构 ===
state->nconf = (norm_info){
    (str){"zscore", strlen("zscore")},  // 类型名
    1,                                    // 类型 ID
    state->rownorminfos,                  // 预先 calloc 好的数组
    n_features                            // 统计量个数（特征数，不含目标）
};

// === 2. 加载 CSV 后归一化 ===
Dataset_norm_Zscore(&state->ds, state->nconf);          // 归一化特征
Dataset_target_norm_Zscore(&state->ds, state->nconf);   // 归一化目标

// === 3. 每次预测时反归一化 ===
double pred_raw = denorm_prediction_Zscore(pred_norm, state->nconf, n_features);

// === 4. 使用结束后释放 ===
Dataset_free(&state->ds);
```

---

## `LabelTable` 结构（分类任务用，f.c 的回归任务不使用）

```c
typedef struct {
    size_t len;
    int* indexs;
    str* Labels;
} LabelTable;

// 回归任务初始化：(LabelTable){0} 即可
// 分类任务需：
LabelTable* LabelTable_init(LabelTable* labtable,
    const int* indexs, const str* label_names, const size_t count);
void LabelTable_free(LabelTable* labtable);
```

在弹性网络回归中（f.c），`task = TASK_REGRESSION`，标签表始终传 `(LabelTable){0}`，分类相关的函数不会被调用。