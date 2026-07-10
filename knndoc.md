# KNN toturial

## this is from deepseek

---

好的，我们来专注于 **k 近邻算法（k-Nearest Neighbors, KNN）在 C 语言中的理解和实现**，只在最后简单提一下如何用 raylib 做可视化演示（不是重点）。

---

## 1. KNN 算法核心思想

KNN 是一种**监督学习**算法，常用于分类（也可用于回归）。  
思路非常简单：  

- 已有一些带标签的训练样本（知道每个点的坐标和它属于哪一类）。  
- 来了一个新的查询点（未知类别），计算它到所有训练样本的距离。  
- 找出距离最近的 **k** 个训练样本。  
- 看这 k 个邻居中哪个类别最多，就把这个类别赋给新点。

**例子**：平面上有两类点，红色和蓝色，现在想知道绿色问号点属于哪一类。

```text
红   蓝
  红    蓝
    ？ 
蓝   红
 红
```

如果 k=3，离问号最近的3个点里有两个红色一个蓝色，那么问号就分类为红色。

---

## 2. C 语言实现的关键步骤

要在 C 中实现 KNN 分类器，你需要处理以下几个部分：

1. **定义数据结构**：点坐标 + 标签。
2. **计算距离**（通常用欧氏距离）。
3. **找出距离最近的 k 个点**（对距离排序或部分排序）。
4. **投票决定类别**（统计 k 个邻居中各类出现的次数）。

---

## 3. 代码实现（纯 C，不依赖 raylib）

### 3.1 数据结构

假设我们处理 2 维空间的问题，每个点有一个浮点坐标和一个整数类别标签。

```c
typedef struct {
    float x;
    float y;
    int label;    // 类别，比如 0 和 1 表示两类
} Point;
```

### 3.2 距离计算

```c
#include <math.h>

float euclidean_distance(Point a, Point b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx*dx + dy*dy);
}
```

### 3.3 辅助结构：距离-索引对

为了方便排序，我们建立一个结构体存储“距离”和“对应训练样本的索引”。

```c
typedef struct {
    float dist;
    int index;   // 训练集中的下标
} DistIndex;
```

### 3.4 比较函数（用于 `qsort`）

```c
int compare_dist(const void* a, const void* b) {
    float diff = ((DistIndex*)a)->dist - ((DistIndex*)b)->dist;
    if (diff > 0) return 1;
    if (diff < 0) return -1;
    return 0;
}
```

### 3.5 KNN 分类函数

函数接收：训练集数组、训练集大小、k 值、查询点。  
返回预测的类别。

```c
int knn_classify(Point train[], int n, int k, Point query) {
    // 1. 分配距离数组
    DistIndex* distances = (DistIndex*)malloc(n * sizeof(DistIndex));
    if (distances == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }

    // 2. 计算所有距离
    for (int i = 0; i < n; i++) {
        distances[i].dist = euclidean_distance(train[i], query);
        distances[i].index = i;
    }

    // 3. 按距离从小到大排序
    qsort(distances, n, sizeof(DistIndex), compare_dist);

    // 4. 统计前 k 个邻居中各类别出现的次数
    //    假设标签是从 0 开始的连续整数，最大类别数可以预定义或动态处理
    //    这里我们简单假设标签为 0 或 1，你可以用数组或哈希表。
    int class_count[2] = {0};  // 只有两类的情况
    for (int i = 0; i < k; i++) {
        int idx = distances[i].index;
        int label = train[idx].label;
        if (label >= 0 && label < 2) {
            class_count[label]++;
        } else {
            // 处理更多类别时可以改为更通用的结构
        }
    }

    // 5. 返回出现次数最多的类别
    int predicted = 0;
    if (class_count[1] > class_count[0]) {
        predicted = 1;
    }
    // 如果平局，可以保持为 0 或者随机选择，这里保持 0

    free(distances);
    return predicted;
}
```

### 3.6 完整示例（main 函数）

```c
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

// ... 上面的结构体和函数 ...

int main() {
    // 构建训练数据（两类，0 和 1）
    Point train[] = {
        {1.0f, 1.0f, 0},
        {2.0f, 1.5f, 0},
        {1.5f, 2.0f, 0},
        {4.0f, 4.0f, 1},
        {4.5f, 3.5f, 1},
        {3.5f, 4.5f, 1}
    };
    int train_size = sizeof(train) / sizeof(train[0]);
    int k = 3;

    // 查询点
    Point query = {2.5f, 2.5f, -1}; // label 未知

    int result = knn_classify(train, train_size, k, query);
    printf("预测类别: %d\n", result);

    return 0;
}
```

---

## 4. 代码解读与注意事项

- **距离计算**：上面用的是欧氏距离，也可以换成曼哈顿距离等，取决于你的应用场景。
- **寻找最近 k 个点**：这里简单用了 `qsort` 全排序，时间复杂度 O(n log n)。如果 n 很大，可以改用**部分排序**（比如只维护一个大小为 k 的最大堆），但这只是性能优化，初学不用过度纠结。
- **投票**：如果你的类别数不确定，可以用一个动态的计数器（比如遍历前 k 个邻居时建立一个从标签到计数的映射）。对于简单问题，固定数组就够。
- **k 值选择**：k 一般取奇数以避免平局（对于二分类），交叉验证选择最优 k。
- **数据归一化**：如果特征维度之间的尺度差异很大（比如一个维度是身高（cm），一个是体重（kg）），必须先将所有特征缩放到相似范围，否则距离会被大数值维度主导。

---

## 5. 关于 raylib 演示（简略说明，不是重点）

题目要求“用 raylib 演示”，但你特别说**不要关注演示部分**，所以只给一个思路：

- 用 raylib 画窗口。
- 将训练点画成不同颜色的圆（红/蓝）。
- 可以鼠标点击或移动时，把鼠标坐标作为查询点。
- 调用我们写的 `knn_classify` 得到预测类别，然后在该位置画一个对应颜色的小圆或矩形。
- 甚至可以遍历每个像素，计算类别，绘制决策区域（类似热力图），展示 KNN 的分类边界。  
这需要多次调用分类函数，可能计算量较大，可适当降采样。

你不必写出完整的 raylib 代码，只要把上面的 C 语言 KNN 逻辑封装好，就能方便地接入 raylib 的绘图循环。

---

**总结**：  
KNN 在 C 中的核心就是**算距离 → 排序取前 k 个 → 投票**。把数据结构定义清楚，算法就非常直接。上面的代码已经可以直接编译运行。如果还有不理解的地方，欢迎继续提问。
