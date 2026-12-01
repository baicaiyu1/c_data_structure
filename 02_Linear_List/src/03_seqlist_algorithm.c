/*
 * ============================================================
 * 03_seqlist_algorithm.c —— 顺序表经典算法题
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 用顺序表解决 408 算法题里最常见的 5 种问题：
 *   ① Reverse        原地逆置
 *   ② DeleteMin      删除最小值（408 经典：用最后一个元素填补空缺）
 *   ③ DeleteAllX     删除所有值为 x 的元素（O(n) 双指针法）
 *   ④ MergeOrdered   合并两个有序顺序表
 *   ⑤ BinarySearch   有序顺序表的二分查找
 *
 * 【生活比喻】
 * 顺序表算法题的核心就一句话：**用下标当"读写指针"**。
 * 一个下标负责"读"（扫描原数据），另一个下标负责"写"（把要保留的数据
 * 往前放），这样一趟扫描就能完成删除、去重、合并——这就是"双指针"。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall 03_seqlist_algorithm.c -o 03_seqlist_algorithm.exe
 *   ./03_seqlist_algorithm.exe
 * ============================================================
 */

#include <stdio.h>

#define MaxSize 20          /* 本文件的表容量（合并后的表最大 20） */

typedef struct {
    int data[MaxSize];
    int length;
} SqList;

/* ============================================================
 * 一、工具函数
 * ============================================================ */

/* 初始化：只设 length = 0 */
void InitList(SqList *L)
{
    L->length = 0;
}

/* 用数组内容构造顺序表，n 不能超过 MaxSize */
int BuildList(SqList *L, const int arr[], int n)
{
    if (n < 0 || n > MaxSize) {
        return 0;
    }
    for (int i = 0; i < n; i++) {
        L->data[i] = arr[i];
    }
    L->length = n;
    return 1;
}

/* 打印表 */
void PrintList(const char *name, SqList L)
{
    printf("  %s（length=%d）: ", name, L.length);
    if (L.length == 0) {
        printf("（空）");
    } else {
        for (int i = 0; i < L.length; i++) {
            printf("%d ", L.data[i]);
        }
    }
    printf("\n");
}

/* ============================================================
 * 二、算法 ①：原地逆置
 * ============================================================
 *
 * 【题目】将顺序表就地逆置，空间复杂度 O(1)。
 *
 * 【思路】首尾配对交换：
 *   i 指向头，j 指向尾；交换 data[i] 和 data[j]；i++、j--；
 *   直到 i >= j。
 *
 * 【图解】[1, 2, 3, 4, 5]
 *   第1轮：交换 1 和 5 → [5, 2, 3, 4, 1]
 *   第2轮：交换 2 和 4 → [5, 4, 3, 2, 1]
 *   i=2, j=2，i >= j，停止
 *
 * 【复杂度】时间 O(n)，空间 O(1)。
 */
void Reverse(SqList *L)
{
    int i = 0;                      /* 左指针，从下标 0 开始 */
    int j = L->length - 1;          /* 右指针，从最后一个下标开始 */

    while (i < j) {
        /* 三步交换（需要临时变量 temp） */
        int temp = L->data[i];
        L->data[i] = L->data[j];
        L->data[j] = temp;

        i++;                        /* 左指针右移 */
        j--;                        /* 右指针左移 */
    }
}

/* ============================================================
 * 三、算法 ②：删除最小值
 * ============================================================
 *
 * 【题目】从顺序表中删除最小值元素，并用最后一个元素填补它的位置。
 *         要求返回被删的最小值，空表返回 0。
 *
 * 【思路】
 *   ① 遍历一遍，找到最小值的【下标】minIdx（不是值！要下标才能删）
 *   ② 用 *min 带回最小值
 *   ③ 用最后一个元素覆盖 data[minIdx]
 *   ④ length--
 *
 * 【为什么用最后一个元素填补？】
 * 因为删除中间元素要移动后面所有元素 O(n)，而"用最后一个覆盖 + 长度减 1"
 * 只需要 O(1)，配合前面的 O(n) 查找，总时间还是 O(n)，但常数更小。
 * 这是 408 的标准解法，别写成"找到后整体前移"。
 *
 * 【易错】空表要单独处理，否则 minIdx = 0 会访问 data[0] 的垃圾值。
 */
int DeleteMin(SqList *L, int *min)
{
    /* ① 空表直接返回失败 */
    if (L->length == 0) {
        return 0;
    }

    /* ② 找最小值的下标。假设第 0 个最小，然后往后比 */
    int minIdx = 0;
    for (int i = 1; i < L->length; i++) {
        if (L->data[i] < L->data[minIdx]) {
            minIdx = i;
        }
    }

    /* ③ 带回最小值 */
    *min = L->data[minIdx];

    /* ④ 用最后一个元素填坑（如果最小值就是最后一个，等于自己覆盖自己） */
    L->data[minIdx] = L->data[L->length - 1];

    /* ⑤ 表长减 1 */
    L->length--;

    return 1;
}

/* ============================================================
 * 四、算法 ③：删除所有值为 x 的元素
 * ============================================================
 *
 * 【题目】删除顺序表中所有值为 x 的元素，要求时间 O(n)、空间 O(1)。
 *
 * 【错误做法】找到一个删一个，每次删除都整体前移 → O(n^2)。
 *
 * 【正确做法：双指针（读写指针）】
 *   k 是"写指针"，表示下一个要保留的元素应该放到哪；
 *   i 是"读指针"，从头到尾扫描。
 *   如果 data[i] != x，就 data[k++] = data[i]；
 *   如果 == x，跳过（不写）。
 *   最后 length = k。
 *
 * 【图解】[3, 1, 3, 2, 3]，删除 3
 *   i=0: 3 == x，跳过                  k=0
 *   i=1: 1 != x，data[0]=1            k=1
 *   i=2: 3 == x，跳过
 *   i=3: 2 != x，data[1]=2            k=2
 *   i=4: 3 == x，跳过
 *   length = 2，结果 [1, 2]
 *
 * 【优点】每个元素只读写一次，O(n)；只用了 k 一个额外变量，O(1)。
 */
int DeleteAllX(SqList *L, int x)
{
    int k = 0;                      /* 写指针：下一个保留元素的位置 */
    int deleted = 0;                /* 记录删了几个，方便输出 */

    for (int i = 0; i < L->length; i++) {
        if (L->data[i] != x) {
            L->data[k] = L->data[i];    /* 保留：写到 k 位置 */
            k++;
        } else {
            deleted++;                  /* 删除：不写，直接跳过 */
        }
    }

    L->length = k;                  /* 新表长就是写指针的位置 */
    return deleted;
}

/* ============================================================
 * 五、算法 ④：合并两个有序顺序表
 * ============================================================
 *
 * 【题目】A、B 都是递增有序顺序表，合并成 C，C 仍然递增有序。
 *
 * 【思路】双指针 i、j 分别扫 A、B，每次把较小的放进 C，谁先扫完就把
 *         另一个剩下的整段复制过去。
 *
 * 【图解】
 *   A = [1, 3, 5]   B = [2, 4, 6]
 *   1<2 → C=[1], i=1
 *   3>2 → C=[1,2], j=1
 *   3<4 → C=[1,2,3], i=2
 *   5>4 → C=[1,2,3,4], j=2
 *   5<6 → C=[1,2,3,4,5], i=3（A 结束）
 *   把 B 剩下的 6 复制 → C=[1,2,3,4,5,6]
 *
 * 【复杂度】时间 O(m+n)，空间 O(m+n)（C 需要新空间）。
 *         如果题目要求"就地合并"，那是另一道题，需要从后往前放。
 */
int MergeOrdered(SqList A, SqList B, SqList *C)
{
    /* ① 容量检查：C 必须装得下 */
    if (A.length + B.length > MaxSize) {
        printf("  [合并失败] 结果长度 %d 超过容量 %d\n",
               A.length + B.length, MaxSize);
        return 0;
    }

    int i = 0;                      /* A 的读指针 */
    int j = 0;                      /* B 的读指针 */
    int k = 0;                      /* C 的写指针 */

    /* ② 谁小放谁 */
    while (i < A.length && j < B.length) {
        if (A.data[i] <= B.data[j]) {
            C->data[k] = A.data[i];
            i++;
        } else {
            C->data[k] = B.data[j];
            j++;
        }
        k++;
    }

    /* ③ A 有剩，全搬过去 */
    while (i < A.length) {
        C->data[k] = A.data[i];
        i++;
        k++;
    }

    /* ④ B 有剩，全搬过去 */
    while (j < B.length) {
        C->data[k] = B.data[j];
        j++;
        k++;
    }

    /* ⑤ 设置 C 的表长 */
    C->length = k;
    return 1;
}

/* ============================================================
 * 六、算法 ⑤：二分查找
 * ============================================================
 *
 * 【题目】在递增有序顺序表中查找 key，找到返回位序（1 开始），
 *         找不到返回 0。
 *
 * 【思路】low、high 框定候选区间，每次取中间 mid：
 *   - data[mid] == key：找到
 *   - data[mid] < key ：key 只可能在右半，low = mid + 1
 *   - data[mid] > key ：key 只可能在左半，high = mid - 1
 *   直到 low > high，说明没有。
 *
 * 【复杂度】时间 O(log2n)，空间 O(1)。
 *
 * 【易错】
 *   1. mid = (low + high) / 2 在 low+high 很大时可能溢出，
 *      更稳的写法是 mid = low + (high - low) / 2。
 *   2. 循环条件必须是 low <= high（有等号），否则会漏掉最后一个元素。
 *   3. 返回的是位序 mid+1，不是下标 mid。
 */
int BinarySearch(SqList L, int key)
{
    int low = 0;
    int high = L.length - 1;

    while (low <= high) {                       /* 注意有等号 */
        int mid = low + (high - low) / 2;       /* 防溢出写法 */

        if (L.data[mid] == key) {
            return mid + 1;                     /* 下标 → 位序 */
        } else if (L.data[mid] < key) {
            low = mid + 1;                      /* 去右半找 */
        } else {
            high = mid - 1;                     /* 去左半找 */
        }
    }

    return 0;                                   /* 没找到 */
}

/* ============================================================
 * 七、测试
 * ============================================================ */
int main(void)
{
    SqList L, A, B, C;
    int minVal;

    printf("========== 顺序表经典算法测试 ==========\n\n");

    /* ---------- ① 逆置 ---------- */
    printf("【算法 ①】原地逆置\n");
    int a1[] = {1, 2, 3, 4, 5};
    BuildList(&L, a1, 5);
    PrintList("逆置前", L);
    Reverse(&L);
    PrintList("逆置后", L);
    printf("  （偶数个也测一下）\n");
    int a2[] = {10, 20, 30, 40};
    BuildList(&L, a2, 4);
    PrintList("逆置前", L);
    Reverse(&L);
    PrintList("逆置后", L);
    printf("\n");

    /* ---------- ② 删除最小值 ---------- */
    printf("【算法 ②】删除最小值（用最后一个元素填补）\n");
    int a3[] = {5, 2, 9, 1, 7, 3};
    BuildList(&L, a3, 6);
    PrintList("删除前", L);
    if (DeleteMin(&L, &minVal)) {
        printf("  被删除的最小值 = %d\n", minVal);
    }
    PrintList("删除后", L);
    printf("  （注意：最小值的位置被最后一个元素 3 填补了）\n");
    printf("  空表测试：");
    InitList(&L);
    printf("%s\n\n", DeleteMin(&L, &minVal) ? "成功" : "失败（空表，正确）");

    /* ---------- ③ 删除所有 x ---------- */
    printf("【算法 ③】删除所有值为 3 的元素\n");
    int a4[] = {3, 1, 3, 2, 3, 5, 3};
    BuildList(&L, a4, 7);
    PrintList("删除前", L);
    int cnt = DeleteAllX(&L, 3);
    printf("  删除了 %d 个 3\n", cnt);
    PrintList("删除后", L);
    printf("\n");

    /* ---------- ④ 合并有序表 ---------- */
    printf("【算法 ④】合并两个有序顺序表\n");
    int a5[] = {1, 3, 5, 7};
    int a6[] = {2, 4, 6, 8, 10};
    BuildList(&A, a5, 4);
    BuildList(&B, a6, 5);
    PrintList("A", A);
    PrintList("B", B);
    if (MergeOrdered(A, B, &C)) {
        PrintList("C（合并结果）", C);
    }
    printf("\n");

    /* ---------- ⑤ 二分查找 ---------- */
    printf("【算法 ⑤】二分查找\n");
    int a7[] = {11, 22, 33, 44, 55, 66, 77};
    BuildList(&L, a7, 7);
    PrintList("有序表", L);
    int keys[] = {1, 11, 44, 77, 88};
    for (int i = 0; i < 5; i++) {
        int pos = BinarySearch(L, keys[i]);
        if (pos != 0) {
            printf("  查找 %2d：找到，位序 = %d（下标 = %d）\n",
                   keys[i], pos, pos - 1);
        } else {
            printf("  查找 %2d：未找到\n", keys[i]);
        }
    }
    printf("\n");

    /* ---------- 边界：空表二分 ---------- */
    printf("【边界】空表二分查找：");
    InitList(&L);
    printf("%s\n", BinarySearch(L, 1) == 0 ? "返回 0（正确）" : "出错");

    printf("\n========== 测试结束 ==========\n");
    return 0;
}
