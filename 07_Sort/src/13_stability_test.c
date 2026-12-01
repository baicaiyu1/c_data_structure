/*
 * ============================================================
 * 13_stability_test.c —— 排序算法稳定性验证实验
 * ============================================================
 *
 * 【这个文件在学什么？】
 * "稳定性"是排序里最容易背、也最容易记混的概念。
 * 光背"快选希堆不稳定"没用，你得**亲眼看见**它不稳定。
 * 这个文件就是干这个的。
 *
 * 【稳定性的定义（背原话）】
 *   若待排序表中有两个元素 Ri 和 Rj，它们的**关键字相同**（Ri.key == Rj.key），
 *   且在排序**前** Ri 排在 Rj **前面**，
 *   若排序**后** Ri 仍然排在 Rj **前面**，则称这个排序算法是**稳定的**；
 *   否则称为**不稳定的**。
 *
 *   注意：稳定性讨论的前提是"关键字相同、但记录本身不同"。
 *   如果两条记录一模一样（连其他字段都相同），那讨论稳定性毫无意义 ——
 *   因为根本分不出谁是谁。
 *
 * 【为什么稳定性重要？（考试爱考"为什么"）】
 *   因为实际数据里，关键字常常只是"排序依据"，记录里还有别的内容。
 *   比如：
 *     一张成绩单，按"总分"排序，但总分相同的同学，
 *     原本是按"学号"排好的（等于第二关键字）。
 *     如果排序算法稳定，总分相同的同学仍然按学号排列 —— 结果很自然。
 *     如果不稳定，总分相同的同学次序就乱了，还得再排一次。
 *   所以：**稳定排序可以"保留上一次排序的结果"，实现多关键字排序。**
 *   这就是基数排序能工作的根本原因。
 *
 * 【本文件的做法】
 *   构造一组记录：key 就是"要排序的关键字"，id 是"原始序号"。
 *   用一对 key 相同的记录（比如 (5, 1) 和 (5, 2)）来检验：
 *   排完后如果 id 变成 2 在前、1 在后，说明不稳定。
 *
 *   具体判定方法：
 *     排完后扫描整个数组，对每一组 key 相同的记录，
 *     检查它们的 id 是否**严格递增**。一旦发现递减，就是不稳定。
 *
 * 【本文件测 8 种算法】
 *   插入、折半插入、冒泡、快速、简单选择、希尔、堆、归并
 *   （基数排序、计数排序的稳定性由"分配/收集"保证，
 *     在第 10、11 个文件里已经从原理上讲清楚了，这里不再重复实现。）
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 13_stability_test.c -o 13_stability_test.exe
 *   ./13_stability_test.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

/* ============================================================
 * 一、记录的定义
 * ============================================================ */

/*
 * Rec —— 一条记录
 *
 * key ：排序关键字（我们只按它排序）
 * id  ：原始序号，用来判断"排序后相对次序有没有变"
 *
 * 【为什么要 id？】
 *   因为两条记录的 key 相同，光看 key 根本分不出谁是谁。
 *   必须给每条记录一个"身份证号"，才能追踪它的移动轨迹。
 */
typedef struct {
    int key;
    int id;
} Rec;

/* ============================================================
 * 二、工具函数
 * ============================================================ */

/*
 * printRecs —— 打印记录数组，格式 "key(id)"
 */
void printRecs(const char *tag, const Rec a[], int n)
{
    printf("%-26s", tag);
    for (int i = 0; i < n; i++) {
        printf("%d(%d) ", a[i].key, a[i].id);
    }
    printf("\n");
}

/*
 * swapRec —— 交换两条记录
 */
void swapRec(Rec *x, Rec *y)
{
    Rec t = *x;
    *x = *y;
    *y = t;
}

/*
 * checkStable —— 检查排序结果里"相同 key 的记录，id 是否保持递增"
 *
 * 参数：a 已排序的数组；n 元素个数
 * 返回：1 稳定（没有乱序），0 不稳定
 *
 * 【判断依据】
 *   排序前 id 是 1,2,3,... 递增的（我们按这个顺序造数据）。
 *   排序后，如果同一组 key 的记录 id 依然是递增的，
 *   说明它们的相对次序没变 → 稳定。
 *   一旦出现 id 变小的情况 → 不稳定。
 */
int checkStable(const Rec a[], int n)
{
    for (int i = 1; i < n; i++) {
        if (a[i].key == a[i - 1].key && a[i].id < a[i - 1].id) {
            return 0;    /* 相同 key 的两条记录，次序反了 */
        }
    }
    return 1;
}

/* ============================================================
 * 三、八种排序（针对 Rec 数组）
 * ============================================================ */

/*
 * insertionSortRec —— 直接插入排序（稳定）
 * 判断条件写 a[j].key > t.key，相等就停 → 稳定
 */
void insertionSortRec(Rec a[], int n)
{
    for (int i = 1; i < n; i++) {
        Rec t = a[i];
        int j = i - 1;
        while (j >= 0 && a[j].key > t.key) {   /* 严格大于才挪 */
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = t;
    }
}

/*
 * binaryInsertionSortRec —— 折半插入排序（稳定）
 * 关键在 a[mid].key > t.key 时 high = mid - 1，
 * 相等时走 else 分支 low = mid + 1（往右插）→ 稳定
 */
void binaryInsertionSortRec(Rec a[], int n)
{
    for (int i = 1; i < n; i++) {
        Rec t = a[i];
        int low = 0;
        int high = i - 1;
        while (low <= high) {
            int mid = low + (high - low) / 2;
            if (a[mid].key > t.key) {
                high = mid - 1;
            } else {
                low = mid + 1;
            }
        }
        for (int j = i - 1; j >= low; j--) {
            a[j + 1] = a[j];
        }
        a[low] = t;
    }
}

/*
 * bubbleSortRec —— 冒泡排序（稳定）
 * 只在 a[j].key > a[j+1].key 时交换，相等不换 → 稳定
 */
void bubbleSortRec(Rec a[], int n)
{
    for (int i = 0; i < n - 1; i++) {
        int flag = 0;
        for (int j = 0; j < n - 1 - i; j++) {
            if (a[j].key > a[j + 1].key) {
                swapRec(&a[j], &a[j + 1]);
                flag = 1;
            }
        }
        if (!flag) {
            break;
        }
    }
}

/*
 * partitionRec —— 快排划分（对 Rec 版）
 */
int partitionRec(Rec a[], int low, int high)
{
    Rec pivot = a[low];
    while (low < high) {
        while (low < high && a[high].key >= pivot.key) {
            high--;
        }
        a[low] = a[high];
        while (low < high && a[low].key <= pivot.key) {
            low++;
        }
        a[high] = a[low];
    }
    a[low] = pivot;
    return low;
}

/*
 * quickSortRecRec —— 快速排序（不稳定）
 *
 * 【为什么会不稳定？】
 *   partition 里把基准从最左边挖出来，然后从右边拉一个元素填过去，
 *   这是**跨越大段距离的搬动**。相同 key 的记录本来一左一右，
 *   被这一搬就换了前后次序。
 *   具体到下面测试 1 的数据，你会看到 (5,1) 和 (5,2) 被拆开。
 */
void quickSortRecRec(Rec a[], int low, int high)
{
    if (low >= high) {
        return;
    }
    int p = partitionRec(a, low, high);
    quickSortRecRec(a, low, p - 1);
    quickSortRecRec(a, p + 1, high);
}

/*
 * selectSortRec —— 简单选择排序（不稳定）
 *
 * 【为什么会不稳定？】
 *   每趟找出最小元素后，把它和 a[i] 直接交换。
 *   注意被换走的 a[i] 被"甩"到了数组很后面的位置，
 *   如果 a[i] 和后面某个元素 key 相同，它们的次序就乱了。
 *   经典反例：[2a, 2b, 1] → 第一趟 1 和 2a 交换 → [1, 2b, 2a]。
 */
void selectSortRec(Rec a[], int n)
{
    for (int i = 0; i < n - 1; i++) {
        int minIdx = i;
        for (int j = i + 1; j < n; j++) {
            if (a[j].key < a[minIdx].key) {
                minIdx = j;
            }
        }
        if (minIdx != i) {
            swapRec(&a[i], &a[minIdx]);
        }
    }
}

/*
 * shellSortRec —— 希尔排序（不稳定）
 *
 * 【为什么会不稳定？】
 *   分组插入时，元素一次跨越 gap 格，
 *   相同 key 的元素可能属于不同组，被排到不同位置，次序就乱了。
 */
void shellSortRec(Rec a[], int n)
{
    for (int gap = n / 2; gap >= 1; gap /= 2) {
        for (int i = gap; i < n; i++) {
            Rec t = a[i];
            int j = i - gap;
            while (j >= 0 && a[j].key > t.key) {
                a[j + gap] = a[j];
                j -= gap;
            }
            a[j + gap] = t;
        }
    }
}

/*
 * siftDownRec —— 堆的向下调整（Rec 版）
 */
void siftDownRec(Rec a[], int k, int n)
{
    Rec temp = a[k];
    for (int child = 2 * k + 1; child < n; child = 2 * k + 1) {
        if (child + 1 < n && a[child + 1].key > a[child].key) {
            child++;
        }
        if (a[child].key <= temp.key) {
            break;
        }
        a[k] = a[child];
        k = child;
    }
    a[k] = temp;
}

/*
 * heapSortRec —— 堆排序（不稳定）
 *
 * 【为什么会不稳定？】
 *   建堆和调整时的"跨层搬动"，以及最后"堆顶和末尾交换"，
 *   都是远距离操作，相同 key 的记录很容易被换到对方后面。
 */
void heapSortRec(Rec a[], int n)
{
    for (int i = n / 2 - 1; i >= 0; i--) {
        siftDownRec(a, i, n);
    }
    for (int i = n - 1; i > 0; i--) {
        swapRec(&a[0], &a[i]);
        siftDownRec(a, 0, i);
    }
}

/*
 * mergeRec —— 归并的一次合并（Rec 版）
 * 关键：a[i].key <= a[j].key 时才取左边 → 稳定
 */
void mergeRec(Rec a[], Rec tmp[], int low, int mid, int high)
{
    int i = low, j = mid + 1, k = low;
    while (i <= mid && j <= high) {
        if (a[i].key <= a[j].key) {
            tmp[k++] = a[i++];
        } else {
            tmp[k++] = a[j++];
        }
    }
    while (i <= mid) {
        tmp[k++] = a[i++];
    }
    while (j <= high) {
        tmp[k++] = a[j++];
    }
    for (int p = low; p <= high; p++) {
        a[p] = tmp[p];
    }
}

/*
 * mergeSortRecRec —— 归并排序的递归部分
 */
void mergeSortRecRec(Rec a[], Rec tmp[], int low, int high)
{
    if (low >= high) {
        return;
    }
    int mid = low + (high - low) / 2;
    mergeSortRecRec(a, tmp, low, mid);
    mergeSortRecRec(a, tmp, mid + 1, high);
    mergeRec(a, tmp, low, mid, high);
}

/*
 * mergeSortRec —— 归并排序（稳定）
 * 返回：1 成功，0 内存分配失败
 */
int mergeSortRec(Rec a[], int n)
{
    if (n <= 1) {
        return 1;
    }
    Rec *tmp = (Rec *)malloc((size_t)n * sizeof(Rec));
    if (tmp == NULL) {
        return 0;
    }
    mergeSortRecRec(a, tmp, 0, n - 1);
    free(tmp);
    return 1;
}

/* ============================================================
 * 四、测试框架
 * ============================================================ */

/*
 * 排序函数指针类型（针对 Rec 数组）
 */
typedef void (*RecSortFn)(Rec a[], int n);

/*
 * 归并排序返回 int，签名不同，包一层
 */
void mergeWrapperRec(Rec a[], int n)
{
    mergeSortRec(a, n);
}

/*
 * 快排需要 low/high，包一层
 */
void quickWrapperRec(Rec a[], int n)
{
    quickSortRecRec(a, 0, n - 1);
}

/*
 * runStabilityTest —— 用同一组数据测一个算法的稳定性
 *
 * 参数：
 *   name —— 算法名
 *   fn   —— 排序函数
 *   base —— 原始数据（会被复制，不会修改）
 *   n    —— 元素个数
 */
void runStabilityTest(const char *name, RecSortFn fn, const Rec base[], int n)
{
    Rec *work = (Rec *)malloc((size_t)n * sizeof(Rec));
    if (work == NULL) {
        printf("  [错误] 内存分配失败\n");
        return;
    }

    /* 复制原始数据 */
    for (int i = 0; i < n; i++) {
        work[i] = base[i];
    }

    fn(work, n);

    int stable = checkStable(work, n);

    printf("  %-12s → ", name);
    for (int i = 0; i < n; i++) {
        printf("%d(%d) ", work[i].key, work[i].id);
    }
    printf("   %s\n", stable ? "【稳定】" : "【不稳定】← 次序被打乱");

    free(work);
}

/* ============================================================
 * 五、主函数
 * ============================================================ */

int main(void)
{
    printf("==========================================================\n");
    printf("            排序算法稳定性验证实验\n");
    printf("==========================================================\n\n");

    /*
     * ---------- 测试 1：三组相同 key ----------
     *
     * 数据设计：
     *   key = 5 的三条记录，id 分别是 1、2、3
     *   key = 3 的两条记录，id 分别是 4、5
     *   key = 8 的一条，key = 1 的一条
     *
     * 排序前 id 是严格递增的（1 到 7），
     * 排完后看相同 key 的 id 还是不是递增。
     */
    Rec base1[7] = {
        {5, 1}, {3, 4}, {5, 2}, {8, 6}, {3, 5}, {1, 7}, {5, 3}
    };
    int n1 = 7;

    printf("【测试 1】多组重复关键字\n");
    printRecs("排序前：", base1, n1);
    printf("  （观察 key 相同的记录：5 有 id 1,2,3；3 有 id 4,5）\n\n");

    RecSortFn fns[] = {
        insertionSortRec,
        binaryInsertionSortRec,
        bubbleSortRec,
        mergeWrapperRec,
        quickWrapperRec,
        selectSortRec,
        shellSortRec,
        heapSortRec
    };
    const char *names[] = {
        "直接插入",
        "折半插入",
        "冒泡排序",
        "归并排序",
        "快速排序",
        "简单选择",
        "希尔排序",
        "堆排序"
    };
    const int FN_COUNT = (int)(sizeof(fns) / sizeof(fns[0]));

    for (int k = 0; k < FN_COUNT; k++) {
        runStabilityTest(names[k], fns[k], base1, n1);
    }
    printf("\n");

    /*
     * ---------- 测试 2：最简单的不稳定反例 ----------
     *
     * 数据：[2a, 2b, 1]
     * 简单选择排序第一趟会把最小的 1 和第一个 2a 交换，
     * 变成 [1, 2b, 2a] —— 两个 2 的次序反了。
     * 这个反例请背下来，考场上可以直接举。
     */
    Rec base2[3] = {{2, 1}, {2, 2}, {1, 3}};
    printf("【测试 2】最经典的不稳定反例：[2a, 2b, 1]\n");
    printRecs("排序前：", base2, 3);

    Rec tmp2[3];
    for (int i = 0; i < 3; i++) {
        tmp2[i] = base2[i];
    }
    selectSortRec(tmp2, 3);
    printRecs("简单选择排序后：", tmp2, 3);
    printf("  → 2b 跑到了 2a 前面，稳定性被破坏\n\n");

    for (int i = 0; i < 3; i++) {
        tmp2[i] = base2[i];
    }
    insertionSortRec(tmp2, 3);
    printRecs("直接插入排序后：", tmp2, 3);
    printf("  → 2a 仍在 2b 前面，稳定\n\n");

    /*
     * ---------- 测试 3：冒泡 vs 选择，同一组数据 ----------
     * 说明"同样是 O(n^2) 的初级排序，稳定性却不同"
     */
    Rec base3[3] = {{3, 1}, {3, 2}, {1, 3}};
    printf("【测试 3】同一组数据 [3a, 3b, 1]，冒泡（稳定） vs 选择（不稳定）\n");
    printRecs("排序前：", base3, 3);

    Rec work3[3];
    for (int i = 0; i < 3; i++) {
        work3[i] = base3[i];
    }
    bubbleSortRec(work3, 3);
    printRecs("冒泡排序后：", work3, 3);

    for (int i = 0; i < 3; i++) {
        work3[i] = base3[i];
    }
    selectSortRec(work3, 3);
    printRecs("选择排序后：", work3, 3);
    printf("  → 冒泡只在相邻之间换，3a 始终在 3b 前面；\n");
    printf("    选择把 1 和 3a 远距离交换，3a 被甩到 3b 后面，次序反了\n\n");

    printf("==========================================================\n");
    printf("  结论：\n");
    printf("    稳定  ：直接插入、折半插入、冒泡、归并、基数、计数\n");
    printf("    不稳定：快速、简单选择、希尔、堆     ← 口诀「快选希堆」\n");
    printf("    记忆方法：\n");
    printf("      · 归并、冒泡、插入都是「相邻/顺序」地搬，不跨越，所以稳\n");
    printf("      · 快排挖坑、选择交换、希尔跨 gap、堆跨层，都是「远距离搬动」，所以不稳\n");
    printf("==========================================================\n");

    return 0;
}
