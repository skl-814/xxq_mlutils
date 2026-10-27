# API 参考：utils/matrix.c / matrix.h

> 本文档聚焦 `ourproj/f.c` 中实际调用的 vMatrix API，按使用频率排序。

---

## 数据结构

### `vMatrix` —— 扁平储存的二维矩阵

```c
typedef struct {
    double* data;   // 一维 double 数组（行优先：row-major）
    Mshape shape;   // {lines, rows} = {行数, 列数}
} vMatrix;

typedef struct { size_t lines, rows; } Mshape;
typedef struct { size_t line, row; }   Mposition;
```

**内存布局**：`data[line * rows + row]`。例如一个 3×4 矩阵，`(line=1, row=2)` 对应 `data[1*4 + 2] = data[6]`。

---

## API（f.c 使用）

### `vMatrix_init()` —— 初始化矩阵

```c
vMatrix* vMatrix_init(vMatrix* m, Mshape shape);
```

- **功能**：为 `vMatrix` 分配 `shape.lines × shape.rows` 个 `double` 的空间，数据**未初始化**（需手动写入）。
- **参数**：`m` — 目标指针；`shape` — {行数, 列数}
- **返回**：`m`（失败返回 NULL）
- **f.c 调用位置**：第 707 行
  ```c
  vMatrix_init(&state->mse_grid, (Mshape){N_ALPHA, N_LAMBDA});
  // 分配 10×30 = 300 个 double 的热力图矩阵
  ```

---

### `vMatrix_free()` —— 释放矩阵

```c
void vMatrix_free(vMatrix* m);
```

- **功能**：释放 `data` 字段的 `malloc` 内存，并将指针置为 NULL。
- **f.c 调用位置**：第 706 行
  ```c
  if (state->mse_grid.data) vMatrix_free(&state->mse_grid);
  // 重新训练前释放旧的热力图矩阵
  ```

---

### `vMatrix_get()` —— 读取元素

```c
double vMatrix_get(const vMatrix m, Mposition pos);
```

- **功能**：获取 `m[pos.line][pos.row]` 的值。
- **实现**：`m.data[pos.line * m.shape.rows + pos.row]`
- **f.c 调用位置**：第 226 行 (compute_lambda_max 内层循环)

---

### `vMatrix_set()` —— 写入元素

```c
double* vMatrix_set(vMatrix m, Mposition pos, double value);
```

- **功能**：将 `value` 写入 `m[pos.line][pos.row]`。
- **返回**：`m.data` 指针（链式调用用）
- **f.c 调用位置**：第 508、711、714 行
  ```c
  // 搜索时：每个格子算完 MSE 立即写入
  vMatrix_set(state->mse_grid, (Mposition){state->search_ai, state->search_li}, ave_mse);

  // 预热：用 1.8 填充（初值），再把 (0,0) 设为 0.5 做颜色参考
  vMatrix_set(state->mse_grid, (Mposition){i, j}, 1.8);
  vMatrix_set(state->mse_grid, (Mposition){0, 0}, 0.5);
  ```

---

### `vMatrix_line_from_arr()` —— 从数组写入一行

```c
size_t vMatrix_line_from_arr(vMatrix matrix, const double* arr, size_t line);
```

- **功能**：将 `arr[0]`~`arr[rows-1]` 复制到矩阵的第 `line` 行。
- **返回**：写入的列数（等于 `matrix.shape.rows`），出错返回 0。
- **f.c 调用位置**：第 180 行（CSV 解析核心）
  ```c
  // data_arr + 2 跳过 id 和 Hardness 列，只写入 11 个特征
  st = vMatrix_line_from_arr(dataset->data, data_arr + 2, i);
  ```

---

### `vMatrix_row_to_LVector2()` —— 两列转点集（用于绘图）

```c
size_t vMatrix_row_to_LVector2(const vMatrix m, LVector2* lvec, size_t row1, size_t row2);
```

- **功能**：将矩阵的两列（`row1` 和 `row2`）提取为 `{x, y}` 点的数组。
- **前置条件**：`lvec->vector` 必须已分配好足够空间（≥ `m.shape.lines` 个 Vec2）。
- **返回**：实际写入的点数（等于 `m.shape.lines`）。
- **f.c 调用位置**：第 351 行（数据视图散点图）
  ```c
  LVector2 points = {(Vec2*)calloc(n, sizeof(Vec2)), n};  // 先分配
  vMatrix_row_to_LVector2(state->ds.data, &points,
                          state->plot_col_x, state->plot_col_y);
  PlotScatter(points, ...);
  free(points.vector);  // 必须手动释放！
  ```

---

### `vMatrix_copy()` —— 深拷贝矩阵

```c
vMatrix* vMatrix_copy(const vMatrix src, vMatrix* dst);
```

- **功能**：将 `src` 的数据完整复制到 `dst`（重新分配内存）。
- **返回**：`dst`（失败返回 NULL）。
- **注意**：`dst` 必须未初始化（或已 free），函数会为其分配新的 `data` 空间。

---

## 其他 API（f.c 未直接调用，但供 regression.c 等依赖链使用）

| 函数 | 签名 | 作用 |
|------|------|------|
| `vMatrix_transpose` | `vMatrix* vMatrix_transpose(const vMatrix ma, vMatrix* mb)` | 矩阵转置 |
| `vMatrix_mul` | `int vMatrix_mul(const vMatrix ma, const vMatrix mb, vMatrix* mc)` | 矩阵乘法 |
| `vMatrix_add` | `int vMatrix_add(const vMatrix ma, const vMatrix mb, vMatrix* mc)` | 矩阵加法 |
| `vMatrix_scalar_mul` | `int vMatrix_scalar_mul(const vMatrix m, double scalar, vMatrix* rt)` | 标量乘法 |
| `vMatrix_trace` | `double vMatrix_trace(const vMatrix m)` | 矩阵迹（对角线元素和） |
| `vMatrix_getline_arr` | `double* vMatrix_getline_arr(const vMatrix m, size_t line)` | 获取整行指针 |
| `vMatrix_getrow_arr` | `double* vMatrix_getrow_arr(const vMatrix m, size_t row)` | 获取整列指针 |

---

## 常见用法模式（f.c）

```c
// 1. 创建矩阵
vMatrix_init(&m, (Mshape){lines, rows});

// 2. 逐行写入（CSV 解析时）
for (size_t i = 0; i < lines; i++)
    vMatrix_line_from_arr(m, row_data, i);

// 3. 读取值
double val = vMatrix_get(m, (Mposition){l, r});

// 4. 写入值
vMatrix_set(m, (Mposition){l, r}, new_val);

// 5. 转绘点集
LVector2 pts = {(Vec2*)calloc(n, sizeof(Vec2)), n};
vMatrix_row_to_LVector2(m, &pts, col_x, col_y);
// 使用 ...
free(pts.vector);  // ← 千万别忘！

// 6. 释放
vMatrix_free(&m);
```

---

## 内存管理规则

1. **谁分配，谁释放**：`vMatrix_init` 分配的 `data` 必须由 `vMatrix_free` 释放。
2. **`vMatrix_row_to_LVector2` 不分配内存**：调用者必须预先 `calloc` 好 `LVector2.vector`。
3. **`vMatrix_line_from_arr` 执行 `memcpy`**：传入的 `arr` 必须在调用期间有效。