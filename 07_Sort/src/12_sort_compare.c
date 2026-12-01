/*
 * ============================================================
 * 12_sort_compare.c —— 各种排序算法同台竞技（比较次数 / 移动次数 / 耗时）
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 前面 11 个文件是一个一个"单独练"，这个文件让它们"同台比武"：
 * 同一组随机数据，分别交给 9 种算法排序，统计三件事：
 *   ① 关键字比较次数  —— 谁比得多
 *   ② 元素移动/赋值次数 —— 谁搬得多
 *   ③ 实际耗时（毫秒）  —— 谁跑得快
 *
 * 【为什么"理论复杂度相同，实测速度差很多"？】
 *   因为大 O 只描述"增长趋势"，忽略了常数因子：
 *     - 快排内层循环极简（一次比较 + 一次赋值），常数极小；
 *     - 堆排序每次下沉都要算 2*i+1、2*i+2，还要跳着访问内存，缓存不友好；
 *     - 归并排序要开临时数组，来回拷贝。
 *   所以同样 O(n log n)，实测往往是：快排 < 归并 < 堆排。
 *   这一点在 README 里还会展开讲。
 *
 * 【计数器怎么加？】
 *   用两个全局变量 g_cmp、g_mov，在每个算法的"关键动作"处 ++。
 *   注意：这是"教学用"的统计口径，
 *   不同教材对"移动次数"的定义不完全一样（有的只算元素交换，
 *   有的把临时变量的赋值也算进去），所以**绝对数值不必较真，
 *   看相对大小和量级即可**。考试考的是量级（O(n^2) 还是 O(n log n)）。
 *
 *   g_cmp：每做一次 "a < b" 这种关键字比较就 +1
 *   g_mov：每做一次 "把元素写到数组某处" 就 +1（临时变量赋值不算）
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 12_sort_compare.c -o 12_sort_compare.exe
 *   ./12_sort_compare.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* ============================================================
 * 一、全局计数器
 * ============================================================ */

static long g_cmp = 0;   /* 比较次数 */
static long g_mov = 0;   /* 移动（写数组）次数 */

/*
 * resetCounters —— 每换一个算法前清零
 */
static void resetCounters(void)
{
    g_cmp = 0;
    g_mov = 0;
}

/* ============================================================
 * 二、九种排序算法（都带计数）
 * ============================================================ */

/*
 * insertionSortCount —— 直接插入排序
 * 思路见 01_insert_sort.c，这里只加计数，不再重复解释
 */
static void insertionSortCount(int a[], int n)
{
    for (int i = 1; i < n; i++) {
        int t = a[i];
        int j = i - 1;
        while (j >= 0) {
            g_cmp++;                       /* 一次关键字比较 */
            if (a[j] <= t) {
                break;
            }
            a[j + 1] = a[j];               /* 移动 */
            g_mov++;
            j--;
        }
        a[j + 1] = t;
        g_mov++;
    }
}

/*
 * binaryInsertionSortCount —— 折半插入排序
 * 比较次数降为 O(n log n)，移动次数不变
 */
static void binaryInsertionSortCount(int a[], int n)
{
    for (int i = 1; i < n; i++) {
        int t = a[i];
        int low = 0;
        int high = i - 1;

        while (low <= high) {
            int mid = low + (high - low) / 2;
            g_cmp++;
            if (a[mid] > t) {
                high = mid - 1;
            } else {
                low = mid + 1;
            }
        }

        for (int j = i - 1; j >= low; j--) {
            a[j + 1] = a[j];
            g_mov++;
        }
        a[low] = t;
        g_mov++;
    }
}

/*
 * shellSortCount —— 希尔排序（增量折半）
 */
static void shellSortCount(int a[], int n)
{
    for (int gap = n / 2; gap >= 1; gap /= 2) {
        for (int i = gap; i < n; i++) {
            int t = a[i];
            int j = i - gap;
            while (j >= 0) {
                g_cmp++;
                if (a[j] <= t) {
                    break;
                }
                a[j + gap] = a[j];
                g_mov++;
                j -= gap;
            }
            a[j + gap] = t;
            g_mov++;
        }
    }
}

/*
 * bubbleSortCount —— 冒泡排序（带 flag）
 */
static void bubbleSortCount(int a[], int n)
{
    for (int i = 0; i < n - 1; i++) {
        int flag = 0;
        for (int j = 0; j < n - 1 - i; j++) {
            g_cmp++;
            if (a[j] > a[j + 1]) {
                int tmp = a[j];
                a[j] = a[j + 1];
                a[j + 1] = tmp;
                g_mov += 3;               /* 一次交换 = 3 次写 */
                flag = 1;
            }
        }
        if (flag == 0) {
            break;
        }
    }
}

/*
 * partitionCount —— 快排的划分（挖坑法）+ 计数
 */
static int partitionCount(int a[], int low, int high)
{
    int pivot = a[low];

    while (low < high) {
        while (low < high) {
            g_cmp++;
            if (a[high] < pivot) {
                break;
            }
            high--;
        }
        a[low] = a[high];
        g_mov++;

        while (low < high) {
            g_cmp++;
            if (a[low] > pivot) {
                break;
            }
            low++;
        }
        a[high] = a[low];
        g_mov++;
    }

    a[low] = pivot;
    g_mov++;
    return low;
}

/*
 * quickSortRecCount —— 快排递归
 */
static void quickSortRecCount(int a[], int low, int high)
{
    if (low >= high) {
        return;
    }
    int p = partitionCount(a, low, high);
    quickSortRecCount(a, low, p - 1);
    quickSortRecCount(a, p + 1, high);
}

static void quickSortCount(int a[], int n)
{
    if (n > 1) {
        quickSortRecCount(a, 0, n - 1);
    }
}

/*
 * selectSortCount —— 简单选择排序
 */
static void selectSortCount(int a[], int n)
{
    for (int i = 0; i < n - 1; i++) {
        int minIdx = i;
        for (int j = i + 1; j < n; j++) {
            g_cmp++;
            if (a[j] < a[minIdx]) {
                minIdx = j;
            }
        }
        if (minIdx != i) {
            int tmp = a[i];
            a[i] = a[minIdx];
            a[minIdx] = tmp;
            g_mov += 3;
        }
    }
}

/*
 * siftDownCount —— 堆的向下调整 + 计数
 */
static void siftDownCount(int a[], int k, int n)
{
    int temp = a[k];
    for (int child = 2 * k + 1; child < n; child = 2 * k + 1) {
        if (child + 1 < n) {
            g_cmp++;
            if (a[child + 1] > a[child]) {
                child++;
            }
        }
        g_cmp++;
        if (a[child] <= temp) {
            break;
        }
        a[k] = a[child];
        g_mov++;
        k = child;
    }
    a[k] = temp;
    g_mov++;
}

/*
 * heapSortCount —— 堆排序
 */
static void heapSortCount(int a[], int n)
{
    if (n <= 1) {
        return;
    }
    for (int i = n / 2 - 1; i >= 0; i--) {
        siftDownCount(a, i, n);
    }
    for (int i = n - 1; i > 0; i--) {
        int tmp = a[0];
        a[0] = a[i];
        a[i] = tmp;
        g_mov += 3;
        siftDownCount(a, 0, i);
    }
}

/*
 * mergeCount —— 归并的一次合并 + 计数
 */
static void mergeCount(int a[], int tmp[], int low, int mid, int high)
{
    int i = low, j = mid + 1, k = low;

    while (i <= mid && j <= high) {
        g_cmp++;
        if (a[i] <= a[j]) {
            tmp[k++] = a[i++];
        } else {
            tmp[k++] = a[j++];
        }
        g_mov++;
    }
    while (i <= mid) {
        tmp[k++] = a[i++];
        g_mov++;
    }
    while (j <= high) {
        tmp[k++] = a[j++];
        g_mov++;
    }
    for (int p = low; p <= high; p++) {
        a[p] = tmp[p];
        g_mov++;
    }
}

/*
 * mergeSortRecCount —— 归并递归
 */
static void mergeSortRecCount(int a[], int tmp[], int low, int high)
{
    if (low >= high) {
        return;
    }
    int mid = low + (high - low) / 2;
    mergeSortRecCount(a, tmp, low, mid);
    mergeSortRecCount(a, tmp, mid + 1, high);
    mergeCount(a, tmp, low, mid, high);
}

/*
 * mergeSortCount —— 归并对外的包装（负责分配 tmp）
 * 返回：1 成功，0 失败
 */
static int mergeSortCount(int a[], int n)
{
    if (n <= 1) {
        return 1;
    }
    int *tmp = (int *)malloc((size_t)n * sizeof(int));
    if (tmp == NULL) {
        return 0;
    }
    mergeSortRecCount(a, tmp, 0, n - 1);
    free(tmp);
    return 1;
}

/*
 * radixSortCount —— 基数排序（非比较排序，比较次数恒为 0）
 * 这里的"移动次数"统计的是"写桶"和"写回原数组"的次数。
 */
static int radixSortCount(int a[], int n)
{
    if (n <= 1) {
        return 1;
    }

    int mx = a[0];
    for (int i = 1; i < n; i++) {
        if (a[i] > mx) {
            mx = a[i];
        }
    }

    int d = 1;
    int t = mx;
    while (t >= 10) {
        t /= 10;
        d++;
    }

    int *bucket[10];
    for (int r = 0; r < 10; r++) {
        bucket[r] = (int *)malloc((size_t)n * sizeof(int));
        if (bucket[r] == NULL) {
            for (int k = 0; k < r; k++) {
                free(bucket[k]);
            }
            return 0;
        }
    }

    int cnt[10];
    int exp = 1;
    for (int pass = 0; pass < d; pass++) {
        for (int r = 0; r < 10; r++) {
            cnt[r] = 0;
        }
        for (int i = 0; i < n; i++) {
            int digit = (a[i] / exp) % 10;
            bucket[digit][cnt[digit]++] = a[i];
            g_mov++;
        }
        int idx = 0;
        for (int r = 0; r < 10; r++) {
            for (int k = 0; k < cnt[r]; k++) {
                a[idx++] = bucket[r][k];
                g_mov++;
            }
        }
        exp *= 10;
    }

    for (int r = 0; r < 10; r++) {
        free(bucket[r]);
    }
    return 1;
}

/* ============================================================
 * 三、测试脚手架
 * ============================================================ */

/*
 * 统一的排序函数指针类型
 * 所有"void xxx(int a[], int n)"形式的函数都能装进来。
 * 这样我们就能用数组 + 循环批量测试，不必写 9 遍重复代码。
 */
typedef void (*SortFn)(int a[], int n);

/*
 * 基数排序返回 int，签名不同，单独包一层
 */
static void radixWrapper(int a[], int n)
{
    radixSortCount(a, n);
}

/*
 * 归并排序也返回 int，包一层
 */
static void mergeWrapper(int a[], int n)
{
    mergeSortCount(a, n);
}

/*
 * isSorted —— 检查数组是否升序
 * 返回：1 有序，0 无序
 *
 * 【为什么要检查？】
 *   统计"跑得多快"之前，必须先确认"算得对不对"。
 *   一个永远返回的假算法可以跑得飞快，但毫无意义。
 *   这是写测试的基本素养：先正确，再谈性能。
 */
static int isSorted(const int a[], int n)
{
    for (int i = 1; i < n; i++) {
        if (a[i - 1] > a[i]) {
            return 0;
        }
    }
    return 1;
}

/*
 * copyArray —— 把 src 复制到 dst
 */
static void copyArray(int dst[], const int src[], int n)
{
    for (int i = 0; i < n; i++) {
        dst[i] = src[i];
    }
}

/*
 * runAndReport —— 跑一个算法，打印一行统计结果
 *
 * 参数：
 *   name —— 算法名
 *   fn   —— 排序函数
 *   base —— 原始数据（不会被修改）
 *   n    —— 元素个数
 *   work —— 工作数组（调用者提供，长度 >= n）
 */
static void runAndReport(const char *name, SortFn fn, const int base[], int n, int work[])
{
    copyArray(work, base, n);        /* 每次都用同一份原始数据，保证公平 */
    resetCounters();

    clock_t start = clock();
    fn(work, n);
    clock_t end = clock();

    double ms = (double)(end - start) * 1000.0 / (double)CLOCKS_PER_SEC;

    printf("  %-16s 比较 %10ld 次   移动 %10ld 次   %8.2f ms   %s\n",
           name, g_cmp, g_mov, ms, isSorted(work, n) ? "OK" : "!!排序错误!!");
}

/*
 * fillRandom / fillSorted / fillReverse
 * 三种初始状态：随机、已升序、已降序
 */
static void fillRandom(int a[], int n, int maxv)
{
    for (int i = 0; i < n; i++) {
        a[i] = rand() % maxv;
    }
}

static void fillSorted(int a[], int n)
{
    for (int i = 0; i < n; i++) {
        a[i] = i;
    }
}

static void fillReverse(int a[], int n)
{
    for (int i = 0; i < n; i++) {
        a[i] = n - i;
    }
}

/* ============================================================
 * 四、主函数
 * ============================================================ */

int main(void)
{
    const int N = 2000;          /* 数据规模：2000 个元素 */
    const int MAXV = 10000;      /* 随机值的范围：0 ~ 9999 */

    int *base = (int *)malloc((size_t)N * sizeof(int));
    int *work = (int *)malloc((size_t)N * sizeof(int));
    if (base == NULL || work == NULL) {
        printf("内存分配失败\n");
        free(base);
        free(work);
        return 1;
    }

    /*
     * 题目数组 + 函数名数组，配对使用。
     * 这样下面的循环就能一次性跑完 9 个算法。
     */
    SortFn fns[] = {
        insertionSortCount,
        binaryInsertionSortCount,
        shellSortCount,
        bubbleSortCount,
        quickSortCount,
        selectSortCount,
        heapSortCount,
        mergeWrapper,
        radixWrapper
    };
    const char *names[] = {
        "直接插入",
        "折半插入",
        "希尔排序",
        "冒泡排序",
        "快速排序",
        "简单选择",
        "堆排序",
        "归并排序",
        "基数排序"
    };
    const int FN_COUNT = (int)(sizeof(fns) / sizeof(fns[0]));

    srand(20260101);    /* 固定随机种子，保证每次运行结果一致，方便对比 */

    printf("==========================================================\n");
    printf("        9 种排序算法同台竞技  （n = %d）\n", N);
    printf("==========================================================\n");

    /* ---------- 场景一：随机数据 ---------- */
    fillRandom(base, N, MAXV);
    printf("\n【场景一】随机数据（0 ~ %d）\n", MAXV - 1);
    printf("  算法             比较次数         移动次数        耗时        结果\n");
    printf("  ------------------------------------------------------------------\n");
    for (int k = 0; k < FN_COUNT; k++) {
        runAndReport(names[k], fns[k], base, N, work);
    }

    /* ---------- 场景二：已经有序 ---------- */
    fillSorted(base, N);
    printf("\n【场景二】已经有序（1, 2, 3, ... , %d）\n", N);
    printf("  算法             比较次数         移动次数        耗时        结果\n");
    printf("  ------------------------------------------------------------------\n");
    for (int k = 0; k < FN_COUNT; k++) {
        runAndReport(names[k], fns[k], base, N, work);
    }

    /* ---------- 场景三：完全逆序 ---------- */
    fillReverse(base, N);
    printf("\n【场景三】完全逆序（%d, %d, ... , 1）\n", N, N - 1);
    printf("  算法             比较次数         移动次数        耗时        结果\n");
    printf("  ------------------------------------------------------------------\n");
    for (int k = 0; k < FN_COUNT; k++) {
        runAndReport(names[k], fns[k], base, N, work);
    }

    /*
     * ---------- 结论解读 ----------
     * 下面的文字是根据上面跑出来的数据总结的规律，
     * 你可以对照输出验证：
     *   ① 有序输入：插入/冒泡 只做 n-1 次比较，O(n)；选择/堆 仍是 O(n^2)/O(n log n)
     *   ② 有序输入：快排退化到 O(n^2)，比较次数接近 n^2/2 —— 这是它最怕的输入
     *   ③ 逆序输入：冒泡和插入的比较/移动次数都达到最大，O(n^2)
     *   ④ 归并/堆：三种输入下量级都稳定在 O(n log n)
     *   ⑤ 基数排序：比较次数恒为 0，但移动次数随位数 d 线性增长
     */
    printf("\n==========================================================\n");
    printf("  观察要点：\n");
    printf("   1) 已有序时，插入/冒泡 最省（O(n)），快排最惨（O(n^2)）\n");
    printf("   2) 逆序时，插入/冒泡 达到最坏 O(n^2)\n");
    printf("   3) 归并/堆 在三种输入下量级不变（O(n log n)）\n");
    printf("   4) 基数排序 比较次数为 0 —— 它是非比较排序\n");
    printf("   5) 实际耗时：快排 < 归并 < 堆排 < 希尔 < 插入/选择 < 冒泡\n");
    printf("==========================================================\n");

    free(base);
    free(work);
    return 0;
}
