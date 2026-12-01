/*
 * ============================================================
 * 13_search_compare.c —— 同一组数据，三种查找方法正面对比
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 把顺序查找、折半查找、散列查找放在同一组数据上，
 * 用【实际比较次数】说话，直观感受三种方法的差距。
 *
 * 【三种方法的前提，先复习一遍】
 *   顺序查找：无前提，数组、链表都能用；O(n)。
 *   折半查找：必须【有序】+【顺序存储】；O(log n)。
 *   散列查找：需要额外空间建散列表；平均 O(1)，
 *             但最坏可能退化到 O(n)（全部冲突）。
 *
 * 【本文件的数据与配置】
 *   - 18 个关键字，已升序排列；
 *   - 散列表长 19（质数），H(key) = key % 19，线性探测；
 *   - 查询既包含存在的关键字，也包含不存在的，考察成功/失败。
 *
 * 【为什么散列表长要取 19？】
 *   18 个关键字如果表长也是 18，装填因子 α=1，线性探测会退化成
 *   几乎全程扫描；取 19 留一个空位，查找失败才能正常终止。
 *   工程上一般让 α <= 0.75。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 13_search_compare.c -o 13_search_compare.exe
 *   ./13_search_compare.exe
 * ============================================================
 */

#include <stdio.h>

#define N 18            /* 数据个数 */
#define HSIZE 19        /* 散列表长，取质数 */
#define EMPTY (-1)

static int data[N] = {
    12, 25, 37, 40, 52, 63, 71, 84, 96,
    105, 118, 129, 141, 152, 163, 175, 186, 197
};

static int hashTable[HSIZE];

/* ============================================================
 * 一、顺序查找
 * ============================================================
 * 从头到尾扫，返回下标；cmp 记录元素比较次数。
 * 找不到时比较了 n 次。
 */
int SeqSearch(int key, int *cmp)
{
    int i;

    *cmp = 0;
    for (i = 0; i < N; i++) {
        (*cmp)++;
        if (data[i] == key) {
            return i;
        }
    }
    return -1;
}

/* ============================================================
 * 二、折半查找
 * ============================================================
 * 前提：data 已经升序。
 * 每次取中点，比目标大就往左，小就往右。
 */
int BinSearch(int key, int *cmp)
{
    int low = 0;
    int high = N - 1;
    int mid;

    *cmp = 0;

    while (low <= high) {
        mid = low + (high - low) / 2;
        (*cmp)++;
        if (data[mid] == key) {
            return mid;
        } else if (data[mid] < key) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    return -1;
}

/* ============================================================
 * 三、散列表（除留余数 + 线性探测）
 * ============================================================ */
int Hash(int key)
{
    return key % HSIZE;
}

/* 插入，返回探测次数；重复或表满返回 -1 */
int HashInsert(int key)
{
    int h = Hash(key);
    int p;

    for (p = 0; p < HSIZE; p++) {
        int idx = (h + p) % HSIZE;
        if (hashTable[idx] == EMPTY) {
            hashTable[idx] = key;
            return p + 1;
        }
        if (hashTable[idx] == key) {
            return -1;
        }
    }
    return -1;
}

/*
 * 散列查找，返回探测次数；*found 标记是否找到。
 * 注意失败时也要把探测次数带回去，才能算 ASL(失败)。
 */
int HashSearch(int key, int *found)
{
    int h = Hash(key);
    int p;

    *found = 0;
    for (p = 0; p < HSIZE; p++) {
        int idx = (h + p) % HSIZE;
        if (hashTable[idx] == EMPTY) {
            return p + 1;           /* 遇到空位，失败，含这次判断 */
        }
        if (hashTable[idx] == key) {
            *found = 1;
            return p + 1;
        }
    }
    return HSIZE;
}

/* ============================================================
 * 四、主函数
 * ============================================================ */
int main(void)
{
    int i, idx, cs, cb, ch, found;
    int sumS = 0, sumB = 0, sumH = 0;
    int q[] = {63, 12, 197, 50, 200, 30};
    int qn = (int)(sizeof(q) / sizeof(q[0]));

    for (i = 0; i < HSIZE; i++) {
        hashTable[i] = EMPTY;
    }

    printf("========== 三种查找方法对比 ==========\n\n");
    printf("数据（%d 个，升序）：\n  ", N);
    for (i = 0; i < N; i++) {
        printf("%d ", data[i]);
    }
    printf("\n\n");

    /* ---------- 1. 建散列表 ---------- */
    printf("【1】建散列表：m = %d，H(key) = key %% %d\n", HSIZE, HSIZE);
    for (i = 0; i < N; i++) {
        int probes = HashInsert(data[i]);
        printf("  插入 %3d：H=%2d，探测 %d 次\n",
               data[i], Hash(data[i]), probes);
    }
    printf("\n  散列表：\n  下标：");
    for (i = 0; i < HSIZE; i++) {
        printf("%4d", i);
    }
    printf("\n  值  ：");
    for (i = 0; i < HSIZE; i++) {
        if (hashTable[i] == EMPTY) {
            printf("%4s", "_");
        } else {
            printf("%4d", hashTable[i]);
        }
    }
    printf("\n\n");

    /* ---------- 2. 对每个查询比较三种方法 ---------- */
    printf("【2】逐个查询，对比比较次数\n");
    printf("  关键字 | 顺序查找 | 折半查找 | 散列查找 | 结果\n");
    printf("  -------+----------+----------+----------+--------\n");

    for (i = 0; i < qn; i++) {
        idx = SeqSearch(q[i], &cs);
        (void)idx;
        BinSearch(q[i], &cb);
        ch = HashSearch(q[i], &found);

        printf("   %4d  |   %2d 次  |   %2d 次  |   %2d 次  | %s\n",
               q[i], cs, cb, ch, found ? "找到" : "未找到");
    }
    printf("\n");

    /* ---------- 3. ASL(成功) 对比 ---------- */
    printf("【3】ASL(成功)：18 个关键字各查一次\n");
    for (i = 0; i < N; i++) {
        SeqSearch(data[i], &cs);
        BinSearch(data[i], &cb);
        ch = HashSearch(data[i], &found);

        sumS += cs;
        sumB += cb;
        sumH += ch;
    }
    printf("  顺序查找：总比较 %d 次，ASL = %.2f（理论 (n+1)/2 = %.1f）\n",
           sumS, (double)sumS / N, (N + 1) / 2.0);
    printf("  折半查找：总比较 %d 次，ASL = %.2f（理论约 log2(n+1)-1 ≈ %.2f）\n",
           sumB, (double)sumB / N, 3.25);
    printf("  散列查找：总探测 %d 次，ASL = %.2f（受冲突影响）\n\n",
           sumH, (double)sumH / N);

    /* ---------- 4. 结论 ---------- */
    printf("【4】结论\n");
    printf("  1. 顺序查找最慢，但零前提，链表也能用；\n");
    printf("  2. 折半查找稳定在 O(log n)，但必须有序 + 顺序存储；\n");
    printf("  3. 散列查找平均最快，但依赖散列函数和装填因子，\n");
    printf("     最坏情况（全部冲突）会退化成 O(n)，\n");
    printf("     而且不支持范围查询（B+ 树才擅长）。\n");
    printf("  4. 408 选填题常问：给数据规模选方法、算 ASL、\n");
    printf("     判断\"哪种方法在什么条件下最优\"。\n\n");

    printf("========== 演示结束 ==========\n");
    return 0;
}
