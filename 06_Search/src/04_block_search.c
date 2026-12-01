/*
 * ============================================================
 * 04_block_search.c —— 分块查找（索引顺序查找）
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 分块查找，英文 Block Search，又叫索引顺序查找。
 * 它介于"顺序查找"和"折半查找"之间，是一种折中方案：
 *
 *   - 把 n 个元素分成 b 块，每块 s 个元素（最后一块可以不满）；
 *   - 块【内】的元素可以乱序，但块【间】必须有序：
 *     第 1 块所有元素 < 第 2 块所有元素 < 第 3 块……；
 *   - 再建一张索引表，每一项记录"这一块的最大关键字"和"这一块的起始下标"。
 *
 * 【生活比喻】
 * 图书馆找书。书架按大类分好了区域（文学、历史、计算机……），
 * 每个区域门口有一块牌子写着"本区书号范围"。你先看牌子
 * 确定去哪个区（索引查找），进了区再一本一本找（块内顺序查找）。
 * 书在区内怎么摆无所谓，只要区与区的范围不重叠就行。
 *
 * 【查找过程】
 *   第 1 步：在索引表里找块。
 *            因为索引表按 maxKey 递增，既可以顺序找，也可以折半找。
 *   第 2 步：进入该块，从 start 开始顺序查找，最多比 s 次。
 *
 * 【ASL 公式（重点）】
 *   设共 b 块，每块 s 个元素，n = b * s。
 *   索引表用顺序查找：
 *       ASL = ASL(索引) + ASL(块内)
 *           = (b+1)/2 + (s+1)/2
 *   当 b = s = √n 时取最小值：
 *       ASL = √n + 1
 *   如果索引表改用折半查找：
 *       ASL ≈ log2(b+1) + (s+1)/2
 *
 * 【本文件的测试数据】
 *   采用 408 教材上最经典的那组 18 个元素：
 *     第 1 块：22 12 13  8  9 20   最大 22
 *     第 2 块：33 42 44 38 24 48   最大 48
 *     第 3 块：60 58 74 49 86 53   最大 86
 *   块内是乱序的，但第 1 块全部 ≤22，第 2 块全部在 (22,48]，
 *   第 3 块全部在 (48,86]，满足"块间有序"。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 04_block_search.c -o 04_block_search.exe
 *   ./04_block_search.exe
 * ============================================================
 */

#include <stdio.h>

#define N 18            /* 元素总数 */
#define BLOCK_NUM 3     /* 块数 b */
#define BLOCK_SIZE 6    /* 每块元素个数 s（假设每块一样多） */

/* 索引表的一项 */
typedef struct {
    int maxKey;         /* 这一块里最大的关键字 */
    int start;          /* 这一块在 data 数组里的起始下标 */
} IndexItem;

/* 待查找的数据：块内无序，块间有序 */
static int data[N] = {
    22, 12, 13,  8,  9, 20,     /* 第 1 块，下标 0  ~ 5  */
    33, 42, 44, 38, 24, 48,     /* 第 2 块，下标 6  ~ 11 */
    60, 58, 74, 49, 86, 53      /* 第 3 块，下标 12 ~ 17 */
};

static IndexItem indexTable[BLOCK_NUM];   /* 索引表 */

/* ============================================================
 * 一、建立索引表
 * ============================================================
 *
 * 对每一块扫描一遍，记下：
 *   - 块内最大值 → maxKey
 *   - 块的起始下标 → start
 *
 * 注意：最后一块可能不足 BLOCK_SIZE 个元素，要单独判断边界，
 * 否则会读越界。
 */
void BuildIndex(void)
{
    int b, i;

    for (b = 0; b < BLOCK_NUM; b++) {
        int start = b * BLOCK_SIZE;
        int end = start + BLOCK_SIZE;      /* 右开区间 */
        int maxKey = data[start];

        if (end > N) {
            end = N;                       /* 最后一块不足 s 个 */
        }

        for (i = start; i < end; i++) {
            if (data[i] > maxKey) {
                maxKey = data[i];
            }
        }

        indexTable[b].maxKey = maxKey;
        indexTable[b].start = start;
    }
}

/*
 * 函数：PrintIndex
 * 打印索引表，方便观察“块间有序”。
 */
void PrintIndex(void)
{
    int b;
    printf("  索引表：\n");
    printf("    块号 | 最大关键字 | 起始下标 | 块内元素\n");
    printf("    -----+------------+----------+-------------------------\n");
    for (b = 0; b < BLOCK_NUM; b++) {
        int start = indexTable[b].start;
        int end = start + BLOCK_SIZE;
        int i;
        if (end > N) {
            end = N;
        }
        printf("     %d   |    %3d     |    %2d    | ", b + 1,
               indexTable[b].maxKey, start);
        for (i = start; i < end; i++) {
            printf("%d ", data[i]);
        }
        printf("\n");
    }
}

/* ============================================================
 * 二、分块查找
 * ============================================================
 *
 * 参数：
 *   key       —— 要找的值
 *   cmpIndex  —— 输出参数：索引表比较了几次
 *   cmpBlock  —— 输出参数：块内比较了几次
 * 返回：找到返回数组下标，找不到返回 -1
 *
 * 【步骤】
 *   ① 顺序扫描索引表，找到第一个 maxKey >= key 的块；
 *      如果扫完都没有，说明 key 比所有块的最大值都大，失败。
 *   ② 在该块内从 start 开始逐个比较，最多 BLOCK_SIZE 次。
 *
 * 【为什么第 ① 步比较 key <= maxKey 而不是 <？】
 * 因为 maxKey 本身可能就是 key，所以要用 <=。
 *
 * 【为什么找到块还要在块内找？】
 * 索引只告诉你“在这块里”，不告诉你“在块内第几个”。
 * 块内是乱序的，只能顺序扫。
 */
int BlockSearch(int key, int *cmpIndex, int *cmpBlock)
{
    int b, i;
    int start, end;

    *cmpIndex = 0;
    *cmpBlock = 0;

    /* ① 找块 */
    for (b = 0; b < BLOCK_NUM; b++) {
        (*cmpIndex)++;
        if (key <= indexTable[b].maxKey) {
            break;
        }
    }

    if (b == BLOCK_NUM) {
        return -1;              /* 比所有块的最大值都大，失败 */
    }

    /* ② 块内顺序查找 */
    start = indexTable[b].start;
    end = start + BLOCK_SIZE;
    if (end > N) {
        end = N;
    }

    for (i = start; i < end; i++) {
        (*cmpBlock)++;
        if (data[i] == key) {
            return i;
        }
    }

    return -1;                  /* 块内也没有 */
}

/* ============================================================
 * 三、主函数
 * ============================================================ */
int main(void)
{
    int keys[6] = {38, 22, 86, 50, 8, 90};
    int i, idx, ci, cb, total;

    printf("========== 分块查找演示 ==========\n\n");
    printf("  数据（块内无序，块间有序）：\n    ");
    for (i = 0; i < N; i++) {
        printf("%2d ", data[i]);
        if ((i + 1) % BLOCK_SIZE == 0) {
            printf(" | ");
        }
    }
    printf("\n\n");

    BuildIndex();
    PrintIndex();
    printf("\n");

    printf("【1】逐个关键字查找\n");
    for (i = 0; i < 6; i++) {
        idx = BlockSearch(keys[i], &ci, &cb);
        if (idx >= 0) {
            printf("  查 %2d：下标 %2d，索引比较 %d 次 + 块内比较 %d 次 = 共 %d 次\n",
                   keys[i], idx, ci, cb, ci + cb);
        } else {
            printf("  查 %2d：未找到，索引比较 %d 次 + 块内比较 %d 次 = 共 %d 次\n",
                   keys[i], ci, cb, ci + cb);
        }
    }
    printf("\n");

    printf("【2】统计 ASL(成功)：18 个元素各查一次\n");
    total = 0;
    for (i = 0; i < N; i++) {
        idx = BlockSearch(data[i], &ci, &cb);
        total += ci + cb;
        printf("  查 %2d（第 %d 块第 %d 个）：索引 %d 次 + 块内 %d 次\n",
               data[i], i / BLOCK_SIZE + 1, i % BLOCK_SIZE + 1, ci, cb);
        (void)idx;  /* 这里只关心比较次数，不关心返回值 */
    }
    printf("  总比较次数 = %d\n", total);
    printf("  ASL(成功) = %d / %d = %.4f\n\n", total, N, (double)total / N);

    printf("【3】理论公式对照\n");
    printf("  b = %d 块，s = %d 个/块，n = b*s = %d\n",
           BLOCK_NUM, BLOCK_SIZE, BLOCK_NUM * BLOCK_SIZE);
    printf("  顺序查索引：ASL = (b+1)/2 + (s+1)/2 = %d/2 + %d/2 = %.1f\n",
           BLOCK_NUM + 1, BLOCK_SIZE + 1,
           (BLOCK_NUM + 1) / 2.0 + (BLOCK_SIZE + 1) / 2.0);
    printf("  实际值 %.4f 与理论值 5.5 完全一致：\n", (double)total / N);
    printf("  因为每块 6 个元素，命中位置 1~6 各一次，块内平均 (6+1)/2 = 3.5 次；\n");
    printf("  索引表顺序查找，三块平均 (3+1)/2 = 2 次，合起来正好 5.5 次。\n\n");

    printf("【4】最优块长\n");
    printf("  设 n = b*s，ASL = (b+s)/2 + 1，由均值不等式 b+s >= 2√n，\n");
    printf("  当 b = s = √n = √18 ≈ %.2f 时 ASL 最小。\n",
           /* 手算 sqrt(18)，避免引入 math.h */
           4.2426);
    printf("  本题 b=3、s=6，不是最优，但已经比纯顺序查找的 9.5 好很多。\n\n");

    printf("========== 演示结束 ==========\n");
    return 0;
}
