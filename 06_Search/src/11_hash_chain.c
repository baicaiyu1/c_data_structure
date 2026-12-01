/*
 * ============================================================
 * 11_hash_chain.c —— 散列表：拉链法（链地址法）
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 处理冲突的另一种主流办法：拉链法（separate chaining）。
 *
 *   表本身是一个指针数组。所有散列到同一个地址的关键字，
 *   挂成一条单链表。冲突了不用另找空位，直接往链上挂。
 *
 * 【生活比喻】
 * 学校收发室。每个班有一个格子（散列地址）。
 * 一个班有 30 个人的信，不可能一人一个格子，于是用一根绳子
 * 把信串起来挂在格子上。找某个人的信，先看班级（算地址），
 * 再顺着绳子一封一封看（遍历链表）。
 *
 * 【和开放定址法的区别】
 *   - 开放定址：冲突了就找表里别的空位，所有元素都住在表内；
 *     表满了就装不下，删除还得打标记。
 *   - 拉链法：冲突了就挂链，链表结点在堆上，表永远不会"满"，
 *     删除直接摘链，非常干净。
 *
 * 【ASL 计算】
 *   设表长 m，记录数 n，装填因子 α = n/m。
 *   查找成功：每个关键字在链上的位置（第几个结点）就是比较次数，
 *             把所有关键字的比较次数加起来 / n。
 *   查找失败：走到链表末尾（NULL）才算失败，
 *             比较次数 = 该链的长度；
 *             对所有 m 条链的长度求和 / m = n/m = α。
 *   所以拉链法 ASL(失败) = α，非常漂亮。
 *
 * 【本文件数据】
 *   和上一个文件完全相同：表长 13，12 个关键字。
 *   插入用【尾插法】，保证链上的顺序与插入顺序一致，
 *   这样"第几个结点"就是该关键字的比较次数，便于观察。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 11_hash_chain.c -o 11_hash_chain.exe
 *   ./11_hash_chain.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

#define SIZE 13

/* 链表结点 */
typedef struct HashNode {
    int key;
    struct HashNode *next;
} HashNode;

static HashNode *table[SIZE];   /* 指针数组，每个元素是一条链的头 */

/* 散列函数：除留余数法 */
int Hash(int key)
{
    return key % SIZE;
}

/* ============================================================
 * 一、插入（尾插法）
 * ============================================================
 *
 * 返回：插入后该关键字在链上的位置（第几个结点，从 1 开始）
 *
 * 【为什么用尾插？】
 * 头插更简单，但链上的顺序会变成"后进先出"，
 * 计算 ASL 时位置不好对应。尾插让链按插入顺序排列，
 * 更符合教材画图习惯。代价是要多走一遍链找尾巴，O(链长)。
 */
int Insert(int key)
{
    int h = Hash(key);
    HashNode *p = table[h];
    HashNode *node;
    int pos = 1;

    /* 走到链尾，同时统计位置；如果已存在则不重复插入 */
    while (p != NULL) {
        if (p->key == key) {
            return pos;                 /* 重复，返回当前位置 */
        }
        p = p->next;
        pos++;
    }

    node = (HashNode *)malloc(sizeof(HashNode));
    if (node == NULL) {
        printf("内存分配失败\n");
        exit(1);
    }
    node->key = key;
    node->next = NULL;

    if (table[h] == NULL) {
        table[h] = node;                /* 第一条链 */
    } else {
        p = table[h];
        while (p->next != NULL) {       /* 再找一次尾巴 */
            p = p->next;
        }
        p->next = node;                 /* 挂到末尾 */
    }

    return pos;
}

/* ============================================================
 * 二、查找
 * ============================================================
 *
 * 返回：找到返回比较次数（>=1）；找不到返回 -比较次数（负数）
 *
 * 沿链逐个比较，直到相等或走到 NULL。
 * 失败时的比较次数就是整条链的长度。
 */
int Search(int key)
{
    int h = Hash(key);
    HashNode *p = table[h];
    int cnt = 0;

    while (p != NULL) {
        cnt++;
        if (p->key == key) {
            return cnt;
        }
        p = p->next;
    }

    return -cnt;                        /* 0 表示空链，失败 0 次比较 */
}

/* ============================================================
 * 三、打印
 * ============================================================ */
void PrintTable(void)
{
    int i;

    printf("  地址 | 链\n");
    printf("  -----+--------------------------------------\n");
    for (i = 0; i < SIZE; i++) {
        HashNode *p = table[i];
        printf("   %2d  | ", i);
        if (p == NULL) {
            printf("(空)\n");
        } else {
            while (p != NULL) {
                printf("%d", p->key);
                if (p->next != NULL) {
                    printf(" -> ");
                }
                p = p->next;
            }
            printf("\n");
        }
    }
}

/* 释放所有链结点 */
void FreeTable(void)
{
    int i;

    for (i = 0; i < SIZE; i++) {
        HashNode *p = table[i];
        while (p != NULL) {
            HashNode *next = p->next;
            free(p);
            p = next;
        }
        table[i] = NULL;
    }
}

/* ============================================================
 * 四、主函数
 * ============================================================ */
int main(void)
{
    int keys[] = {19, 14, 23, 1, 68, 20, 84, 27, 55, 11, 10, 79};
    int n = (int)(sizeof(keys) / sizeof(keys[0]));
    int i, pos, total, failTotal, chainLenSum;

    for (i = 0; i < SIZE; i++) {
        table[i] = NULL;
    }

    printf("========== 散列表：拉链法 ==========\n\n");
    printf("表长 m = %d，H(key) = key %% %d，α = %d/%d ≈ %.2f\n\n",
           SIZE, SIZE, n, SIZE, (double)n / SIZE);

    printf("【1】逐个插入（尾插法）\n");
    printf("  关键字 | H(key) | 链上位置\n");
    printf("  -------+--------+---------\n");

    total = 0;
    for (i = 0; i < n; i++) {
        pos = Insert(keys[i]);
        total += pos;
        printf("   %4d  |  %4d  |   第 %d 个\n", keys[i], Hash(keys[i]), pos);
    }
    printf("\n");

    printf("【2】散列表最终形态\n");
    PrintTable();
    printf("\n");

    printf("【3】ASL(成功)\n");
    printf("  每个关键字的比较次数 = 它在链上的位置\n");
    printf("  总比较次数 = %d\n", total);
    printf("  ASL(成功) = %d / %d = %.4f\n\n", total, n, (double)total / n);

    printf("【4】ASL(失败)\n");
    chainLenSum = 0;
    for (i = 0; i < SIZE; i++) {
        HashNode *p = table[i];
        int len = 0;
        while (p != NULL) {
            len++;
            p = p->next;
        }
        chainLenSum += len;
        printf("  地址 %2d：链长 %d\n", i, len);
    }
    failTotal = chainLenSum;
    printf("  链长总和 = %d = n = %d\n", chainLenSum, n);
    printf("  ASL(失败) = %d / %d = %.4f = α\n\n",
           failTotal, SIZE, (double)failTotal / SIZE);

    printf("【5】查找演示\n");
    {
        int q[] = {84, 20, 55, 100, 7};
        int j;
        for (j = 0; j < 5; j++) {
            pos = Search(q[j]);
            if (pos > 0) {
                printf("  查 %3d：找到，比较 %d 次\n", q[j], pos);
            } else {
                printf("  查 %3d：未找到，比较 %d 次\n", q[j], -pos);
            }
        }
    }
    printf("\n");

    printf("【6】两种冲突处理对比\n");
    printf("  线性探测：ASL(失败) 受堆积影响，α 接近 1 时会爆炸；\n");
    printf("  拉链法  ：ASL(失败) = α，ASL(成功) ≈ 1 + α/2，\n");
    printf("            删除只需摘链，不用墓碑，工程上更常用。\n");
    printf("  Java 的 HashMap 用的就是拉链法（JDK8 后长链会转红黑树）。\n\n");

    FreeTable();
    printf("所有链结点已释放。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
