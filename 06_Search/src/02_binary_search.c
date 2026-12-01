/*
 * ============================================================
 * 02_binary_search.c —— 折半查找（二分查找）：循环版 + 递归版
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 折半查找（Binary Search），408 里也叫"二分查找"。
 * 它比顺序查找快得多，但有两个硬性前提，少一个都不行：
 *
 *   前提 ①：表必须【有序】（通常是从小到大）。
 *   前提 ②：必须是【顺序存储】（也就是数组），不能用链表。
 *
 * 【生活比喻】
 * 猜数字游戏：我心里想一个 1~100 的数，你每猜一次我都说
 * "大了"或"小了"。聪明人都先猜 50，再猜 25 或 75，
 * 每次把范围砍掉一半，最多 7 次就能猜中。
 * 折半查找就是把这个游戏搬到数组上：
 * 每次看区间正中间的元素，比它小就往左半边找，比它大就往右半边找。
 *
 * 【为什么链表不能折半？】
 * 折半的关键动作是"取中间元素" a[mid]。
 * 数组有下标，a[mid] 是一条加法指令，O(1)。
 * 链表没有下标，想拿到第 mid 个结点，只能从头指针一步一步走，
 * 走 mid 步就是 O(n)。这样每次"折半"之前先花 O(n) 找中点，
 * 总时间反而比顺序查找还差。所以：链表不能用折半查找。
 *
 * 【复杂度】
 *   时间 O(log2 n)，空间 O(1)（循环版）。
 *   递归版空间 O(log2 n)，因为递归调用栈的深度是树高。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 02_binary_search.c -o 02_binary_search.exe
 *   ./02_binary_search.exe
 * ============================================================
 */

#include <stdio.h>

#define N 11   /* 408 经典例子：11 个元素，判定树正好是一棵满二叉树 */

/* ============================================================
 * 一、循环版折半查找
 * ============================================================
 *
 * 函数：BinarySearch
 * 参数：
 *   a   —— 有序数组（升序）
 *   n   —— 元素个数
 *   key —— 目标值
 *   cmp —— 输出参数，带回比较次数
 * 返回：找到返回下标；找不到返回 -1
 *
 * 【三个下标变量的含义】
 *   low  —— 当前查找区间的左端点（包含）
 *   high —— 当前查找区间的右端点（包含）
 *   mid  —— 区间中点，(low + high) / 2 向下取整
 *
 * 【循环条件为什么是 low <= high？】
 * 区间是闭区间 [low, high]。当 low == high 时，区间里还剩
 * 一个元素没检查，必须再进一次循环。当 low > high 时，
 * 区间空了（比如 low=5, high=4），说明找遍了也没有，退出。
 *
 * 【mid 为什么写成 low + (high - low) / 2？】
 * 写成 (low + high) / 2 在数学上没错，但当 low 和 high 都很大时，
 * low + high 可能超过 int 的最大值，变成负数，导致下标越界。
 * 先减后加就不会溢出，这是工程上的标准写法，考试写哪种都算对。
 */
int BinarySearch(const int a[], int n, int key, int *cmp)
{
    int low = 0;
    int high = n - 1;
    int mid;

    *cmp = 0;

    while (low <= high) {
        mid = low + (high - low) / 2;
        (*cmp)++;

        printf("    第 %d 次比较：low=%2d, high=%2d, mid=%2d, a[mid]=%2d",
               *cmp, low, high, mid, a[mid]);

        if (a[mid] == key) {
            printf("  -> 命中\n");
            return mid;
        } else if (a[mid] < key) {
            printf("  -> 小了，去右半边\n");
            low = mid + 1;          /* 中点已经排除，从 mid+1 开始 */
        } else {
            printf("  -> 大了，去左半边\n");
            high = mid - 1;         /* 中点已经排除，到 mid-1 结束 */
        }
    }

    printf("    区间已空（low=%d > high=%d），查找失败\n", low, high);
    return -1;
}

/* ============================================================
 * 二、递归版折半查找
 * ============================================================
 *
 * 函数：BinarySearchRec
 * 参数：
 *   a、low、high、key、cmp —— 同上
 *   depth —— 当前递归深度，只用来打印缩进，让过程更好看
 * 返回：下标或 -1
 *
 * 【递归三要素】
 *   ① 出口：low > high，区间为空，返回 -1；
 *            或者 a[mid] == key，返回 mid。
 *   ② 缩小规模：要么去 [low, mid-1]，要么去 [mid+1, high]，
 *                区间长度至少减 1。
 *   ③ 本层做什么：算 mid、比较、决定往哪边递归。
 *
 * 【递归版和循环版的关系】
 * 两者完全等价，只是"往哪边找"用函数调用表达。
 * 递归深度 = 判定树的层数 ≈ log2(n+1)，所以不会爆栈。
 */
int BinarySearchRec(const int a[], int low, int high, int key,
                    int *cmp, int depth)
{
    int mid;
    int i;

    /* 打印缩进，depth 越深缩进越多，能看出递归的层次 */
    for (i = 0; i < depth; i++) {
        printf("    ");
    }

    if (low > high) {
        printf("[low=%d > high=%d] 空区间，返回 -1\n", low, high);
        return -1;
    }

    mid = low + (high - low) / 2;
    (*cmp)++;
    printf("[low=%d, high=%d] mid=%d, a[mid]=%d\n", low, high, mid, a[mid]);

    if (a[mid] == key) {
        return mid;
    }
    if (a[mid] < key) {
        return BinarySearchRec(a, mid + 1, high, key, cmp, depth + 1);
    }
    return BinarySearchRec(a, low, mid - 1, key, cmp, depth + 1);
}

/* ============================================================
 * 三、辅助函数
 * ============================================================ */
void PrintArray(const char *name, const int a[], int n)
{
    int i;
    printf("  %s = [", name);
    for (i = 0; i < n; i++) {
        printf("%d", a[i]);
        if (i != n - 1) {
            printf(", ");
        }
    }
    printf("]\n");
}

/* ============================================================
 * 四、测试主函数
 * ============================================================ */
int main(void)
{
    /*
     * 这是 408 教材上最经典的 11 元素例子：
     *   下标:  0   1   2   3   4   5   6   7   8   9  10
     *   值:    5  13  19  21  37  56  64  75  80  88  92
     * 它对应的判定树是一棵【满二叉树】，
     * 成功 ASL = (1*1 + 2*2 + 3*4 + 4*4) / 11 = 33/11 = 3。
     */
    int a[N] = {5, 13, 19, 21, 37, 56, 64, 75, 80, 88, 92};
    int keys[6] = {56, 5, 92, 21, 60, 100};
    int i, idx, cmp;

    printf("========== 折半查找演示 ==========\n\n");
    PrintArray("a", a, N);
    printf("  n = %d，数组已升序排列\n\n", N);

    /* ---------- 1. 循环版 ---------- */
    printf("【1】循环版折半查找\n");
    for (i = 0; i < 6; i++) {
        printf("  查找 key = %d\n", keys[i]);
        idx = BinarySearch(a, N, keys[i], &cmp);
        if (idx >= 0) {
            printf("    结果：a[%d] = %d，共比较 %d 次\n\n", idx, a[idx], cmp);
        } else {
            printf("    结果：未找到，共比较 %d 次\n\n", cmp);
        }
    }

    /* ---------- 2. 递归版 ---------- */
    printf("【2】递归版折半查找（看缩进体会递归层次）\n");
    for (i = 0; i < 3; i++) {
        printf("  查找 key = %d\n", keys[i]);
        cmp = 0;
        idx = BinarySearchRec(a, 0, N - 1, keys[i], &cmp, 1);
        if (idx >= 0) {
            printf("    结果：a[%d] = %d，共比较 %d 次\n\n", idx, a[idx], cmp);
        } else {
            printf("    结果：未找到，共比较 %d 次\n\n", cmp);
        }
    }

    /* ---------- 3. 统计每个元素的比较次数 ---------- */
    printf("【3】每个元素的比较次数（也就是它在判定树上的层数）\n");
    int sum = 0;
    for (i = 0; i < N; i++) {
        idx = BinarySearch(a, N, a[i], &cmp);
        sum += cmp;
        printf("  a[%2d] = %2d：比较 %d 次%s\n",
               idx, a[idx], cmp,
               (cmp == 1 || cmp == 2) ? "  （判定树上层，很快）" : "");
    }
    printf("  成功 ASL = %d / %d = %.2f\n", sum, N, (double)sum / N);
    printf("  最大比较次数 = ceil(log2(n+1)) = ceil(log2(12)) = 4\n\n");

    printf("========== 演示结束 ==========\n");
    return 0;
}
