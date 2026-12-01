/*
 * ============================================================
 * 09_b_plus_tree.c —— B+ 树结构演示：叶子链表 + 范围查询
 * ============================================================
 *
 * 【这个文件在学什么？】
 * B+ 树是 B 树的变体，也是 MySQL InnoDB 索引的真实结构。
 * 它和 B 树最大的区别是：
 *
 *   ① B 树的每个结点（包括内部结点）都存"数据记录"；
 *      B+ 树只有【叶子结点】存数据，内部结点只存"路标"（索引）。
 *   ② B 树的叶子之间没有关系；
 *      B+ 树的叶子用【链表】串起来，支持高效范围查询。
 *   ③ B 树查找可能在内部结点就命中；
 *      B+ 树查找【必须走到叶子】才能拿到数据，所以每次查找
 *      的比较次数一样稳定。
 *
 * 【生活比喻】
 * 查字典。B+ 树就像字典的"部首目录"：
 * 目录页只告诉你"这个部首在第 300 页"，不给你正文；
 * 你顺着目录一路翻到正文（叶子），才看到真正的字。
 * 而且正文是连续装订的，找到"第 300 页"后，
 * 想再看 301、302 页，直接往后翻就行——这就是叶子链表。
 *
 * 【为什么数据库爱用 B+ 树？】
 *   1. 内部结点不存数据，同样大小的磁盘块能放更多路标，
 *      树更矮，磁盘 I/O 更少；
 *   2. 每次查找都走到叶子，查询时间稳定，便于预估；
 *   3. 叶子链表让"范围查询 / 排序 / 分页"非常快，
 *      找到起点后顺着链表扫即可；
 *   4. 全表扫描直接遍历叶子链表，不用回溯整棵树。
 *
 * 【本文件的实现说明】
 * 为了把结构看清楚，本文件【静态构建】一棵 4 阶 B+ 树：
 *   - 每个叶子最多 3 个关键字；
 *   - 每个内部结点最多 4 个孩子（3 个路标）；
 *   - 12 个关键字正好分成 4 个叶子，4 个叶子正好挂到 1 个根下。
 *
 * 关键字序列：10 20 30 | 40 50 60 | 70 80 90 | 100 110 120
 * 根的路标：        30        60        90
 * 含义：<=30 去第 1 个孩子，<=60 去第 2 个，<=90 去第 3 个，
 *       再大就去第 4 个孩子。
 *
 * 本文件实现：点查找、范围查找、叶子链表遍历、整树打印。
 * 插入/删除分裂逻辑与 B 树类似，只是分裂后要维护叶子 next 指针，
 * 这里不展开，重点放在"结构"和"范围查询"上。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 09_b_plus_tree.c -o 09_b_plus_tree.exe
 *   ./09_b_plus_tree.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

#define LEAF_CAP 3      /* 每个叶子最多 3 个关键字 */
#define CHILD_CAP 4     /* 每个内部结点最多 4 个孩子 */

/* B+ 树结点：叶子与内部结点共用一种结构，用 isLeaf 区分 */
typedef struct BPNode {
    int isLeaf;                     /* 1 = 叶子，0 = 内部结点 */
    int n;                          /* 叶子：关键字个数；内部：路标个数 */
    int key[CHILD_CAP];             /* 关键字 / 路标 */
    struct BPNode *child[CHILD_CAP];/* 内部结点的孩子指针 */
    struct BPNode *next;            /* 仅叶子使用：指向下一个叶子 */
} BPNode;

/* ============================================================
 * 一、创建结点
 * ============================================================ */
BPNode *NewBPNode(int isLeaf)
{
    BPNode *p = (BPNode *)malloc(sizeof(BPNode));
    int i;

    if (p == NULL) {
        printf("内存分配失败\n");
        exit(1);
    }

    p->isLeaf = isLeaf;
    p->n = 0;
    p->next = NULL;
    for (i = 0; i < CHILD_CAP; i++) {
        p->key[i] = 0;
        p->child[i] = NULL;
    }
    return p;
}

/* 求一棵子树的最大关键字：一直走最右边的孩子 */
int MaxKey(BPNode *t)
{
    while (!t->isLeaf) {
        t = t->child[t->n];         /* 最后一个孩子 */
    }
    return t->key[t->n - 1];        /* 叶子里最大的关键字 */
}

/* ============================================================
 * 二、构建 B+ 树（自底向上）
 * ============================================================
 *
 * 参数：keys —— 已排序的关键字数组；n —— 个数
 * 返回：根结点
 *
 * 【步骤】
 *   ① 把 keys 按 LEAF_CAP 个一组切成叶子，并用 next 串成链表；
 *   ② 把当前层的结点按 CHILD_CAP 个一组往上收，生成父结点：
 *        父结点的路标 key[i] = 第 i 个孩子的最大关键字；
 *        最后一个孩子的最大值不存（搜索时默认"更大就去最后一个"）；
 *   ③ 重复 ②，直到只剩一个结点，它就是根。
 *
 * 12 个关键字、每组 3 个 → 4 个叶子；
 * 4 个孩子正好一组 → 1 个根，构建结束。
 */
BPNode *BuildBPlusTree(const int keys[], int n)
{
    BPNode *level[32];              /* 当前层的所有结点 */
    int levelCnt = 0;
    int i, j, g, start;

    /* ---------- ① 建叶子层 ---------- */
    for (i = 0; i < n; i += LEAF_CAP) {
        BPNode *leaf = NewBPNode(1);
        int end = i + LEAF_CAP;

        if (end > n) {
            end = n;
        }
        for (j = i; j < end; j++) {
            leaf->key[j - i] = keys[j];
            leaf->n++;
        }

        /* 串链表：上一个叶子指向当前叶子 */
        if (levelCnt > 0) {
            level[levelCnt - 1]->next = leaf;
        }
        level[levelCnt++] = leaf;
    }

    /* ---------- ②③ 逐层向上收 ---------- */
    while (levelCnt > 1) {
        BPNode *up[32];
        int upCnt = 0;

        for (start = 0; start < levelCnt; start += CHILD_CAP) {
            int end = start + CHILD_CAP;
            BPNode *parent;

            if (end > levelCnt) {
                end = levelCnt;
            }

            parent = NewBPNode(0);
            parent->n = end - start - 1;    /* 孩子数 - 1 = 路标数 */

            for (g = start; g < end; g++) {
                parent->child[g - start] = level[g];
            }
            for (g = 0; g < parent->n; g++) {
                /* 路标 = 该孩子子树的最大值 */
                parent->key[g] = MaxKey(parent->child[g]);
            }

            up[upCnt++] = parent;
        }

        /* 用上一层替换当前层 */
        for (i = 0; i < upCnt; i++) {
            level[i] = up[i];
        }
        levelCnt = upCnt;
    }

    return level[0];
}

/* ============================================================
 * 三、查找
 * ============================================================ */

/*
 * FindLeaf —— 从根一路走到应该包含 key 的叶子
 *
 * 内部结点的判断规则：
 *   从左往右找第一个 key <= 路标 的位置；
 *   如果 key 比所有路标都大，就走最后一个孩子。
 *
 * 注意：B+ 树内部结点即使 key 等于路标，也要继续往下走，
 * 因为数据只存在叶子里。
 */
BPNode *FindLeaf(BPNode *root, int key)
{
    BPNode *p = root;
    int i;

    while (!p->isLeaf) {
        i = 0;
        while (i < p->n && key > p->key[i]) {
            i++;
        }
        p = p->child[i];
    }
    return p;
}

/*
 * PointSearch —— 点查找
 * 返回：找到返回 1，并把 *pos 设为在叶子中的下标；否则返回 0
 */
int PointSearch(BPNode *root, int key, int *pos)
{
    BPNode *leaf = FindLeaf(root, key);
    int i;

    for (i = 0; i < leaf->n; i++) {
        if (leaf->key[i] == key) {
            *pos = i;
            return 1;
        }
        if (leaf->key[i] > key) {
            break;                  /* 叶子有序，再往后只会更大 */
        }
    }
    return 0;
}

/*
 * RangeQuery —— 范围查询 [low, high]
 *
 * 【B+ 树的杀手锏】
 *   ① 先用 FindLeaf 找到 low 所在的叶子；
 *   ② 在这个叶子里从 low 开始输出；
 *   ③ 顺着 next 指针走到下一个叶子，继续输出；
 *   ④ 一旦遇到大于 high 的关键字，立刻停。
 *
 * 整个过程只沿叶子链表走一遍，不需要回到根，
 * 这就是"范围查询快"的根本原因。
 */
void RangeQuery(BPNode *root, int low, int high)
{
    BPNode *leaf = FindLeaf(root, low);
    int i;
    int printed = 0;

    printf("  范围 [%d, %d] 的结果：", low, high);

    while (leaf != NULL) {
        for (i = 0; i < leaf->n; i++) {
            if (leaf->key[i] < low) {
                continue;
            }
            if (leaf->key[i] > high) {
                printf("\n");
                return;
            }
            printf("%d ", leaf->key[i]);
            printed = 1;
        }
        leaf = leaf->next;
    }

    if (!printed) {
        printf("（空）");
    }
    printf("\n");
}

/* ============================================================
 * 四、打印
 * ============================================================ */

/* 递归打印整棵树：内部结点用 <...>，叶子用 [...] */
void PrintBPlus(BPNode *t, int depth)
{
    int i;

    if (t == NULL) {
        return;
    }

    for (i = 0; i < depth; i++) {
        printf("        ");
    }

    if (t->isLeaf) {
        printf("[");
        for (i = 0; i < t->n; i++) {
            printf("%d", t->key[i]);
            if (i != t->n - 1) {
                printf(" ");
            }
        }
        printf("]");
        if (t->next != NULL) {
            printf(" -> 下一叶");
        }
        printf("\n");
    } else {
        printf("<");
        for (i = 0; i < t->n; i++) {
            printf("%d", t->key[i]);
            if (i != t->n - 1) {
                printf(" ");
            }
        }
        printf(">\n");
        for (i = 0; i <= t->n; i++) {
            PrintBPlus(t->child[i], depth + 1);
        }
    }
}

/* 打印叶子链表：找到最左叶子，然后一路 next */
void PrintLeafChain(BPNode *root)
{
    BPNode *p = root;

    while (!p->isLeaf) {
        p = p->child[0];
    }

    printf("  叶子链表：");
    while (p != NULL) {
        int i;
        printf("[");
        for (i = 0; i < p->n; i++) {
            printf("%d", p->key[i]);
            if (i != p->n - 1) {
                printf(" ");
            }
        }
        printf("]");
        if (p->next != NULL) {
            printf(" -> ");
        }
        p = p->next;
    }
    printf("\n");
}

/* 释放整棵树：叶子顺着 next 释放，内部递归释放孩子 */
void FreeBPlus(BPNode *t)
{
    int i;

    if (t == NULL) {
        return;
    }

    if (t->isLeaf) {
        free(t);
        return;
    }

    for (i = 0; i <= t->n; i++) {
        FreeBPlus(t->child[i]);
    }
    free(t);
}

/* ============================================================
 * 五、主函数
 * ============================================================ */
int main(void)
{
    int keys[] = {10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120};
    int n = (int)(sizeof(keys) / sizeof(keys[0]));
    BPNode *root;
    BPNode *leaf;
    int i, pos;

    printf("========== B+ 树结构演示 ==========\n\n");
    printf("关键字：");
    for (i = 0; i < n; i++) {
        printf("%d ", keys[i]);
    }
    printf("\n");
    printf("阶数：内部结点最多 %d 个孩子，叶子最多 %d 个关键字\n\n",
           CHILD_CAP, LEAF_CAP);

    root = BuildBPlusTree(keys, n);

    printf("【1】整棵树（尖括号是内部结点/路标，方括号是叶子）\n");
    PrintBPlus(root, 1);
    printf("\n");

    printf("【2】叶子链表（范围查询走的就是这条链）\n");
    PrintLeafChain(root);
    printf("\n");

    printf("【3】点查找\n");
    {
        int q[] = {50, 65, 10, 120};
        int j;
        for (j = 0; j < 4; j++) {
            pos = -1;
            leaf = FindLeaf(root, q[j]);
            if (PointSearch(root, q[j], &pos)) {
                printf("  查 %3d：找到，在叶子 [", q[j]);
                for (i = 0; i < leaf->n; i++) {
                    printf("%d", leaf->key[i]);
                    if (i != leaf->n - 1) {
                        printf(" ");
                    }
                }
                printf("] 的第 %d 个位置\n", pos);
            } else {
                printf("  查 %3d：未找到，最后落到叶子 [", q[j]);
                for (i = 0; i < leaf->n; i++) {
                    printf("%d", leaf->key[i]);
                    if (i != leaf->n - 1) {
                        printf(" ");
                    }
                }
                printf("]\n");
            }
        }
    }
    printf("\n");

    printf("【4】范围查询（顺着叶子链表扫）\n");
    RangeQuery(root, 25, 75);
    RangeQuery(root, 85, 200);
    RangeQuery(root, 45, 55);
    RangeQuery(root, 200, 300);
    printf("\n");

    printf("【5】B 树 vs B+ 树 对照\n");
    printf("  B 树：内部结点也存数据，查找可能在半路命中，叶子之间无链；\n");
    printf("  B+ 树：内部结点只存路标，查找必须到叶子，叶子有链，\n");
    printf("         所以范围查询和全表扫描更快——数据库索引选它。\n\n");

    FreeBPlus(root);
    root = NULL;
    printf("B+ 树已释放。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
