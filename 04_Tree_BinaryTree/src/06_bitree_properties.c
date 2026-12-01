/*
 * ============================================================
 * 06_bitree_properties.c —— 二叉树的性质统计全家桶
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 408 特别喜欢考这种小题：
 *   "求二叉树的结点个数"、"求叶子个数"、"求度为 1 的结点个数"、
 *   "求树的高度"、"求第 k 层的结点个数"、"求树的宽度"。
 *
 * 这些题看着五花八门，其实全是【遍历改一行】。
 * 本文件把它们全部写出来，并且最后用数据【验证】那条最重要的性质：
 *
 *        n0 = n2 + 1      （叶子数 = 度为 2 的结点数 + 1）
 *
 * 【核心思想：遍历是万能工具】
 * 遍历 = 把每个结点"过一遍"。你只要在"过"的时候顺手做点统计，
 * 什么都能算出来。所以写这类题的正确姿势是：
 *   ① 先写一个模板遍历（先序最常用）
 *   ② 在"访问"那一行，加上你要的动作
 *
 * 【本文件用的树】
 *              A
 *            /   \
 *           B     C
 *          / \   / \
 *         D   E F   G
 *            /
 *           H
 *
 * 手工数一下：
 *   结点总数 n = 8
 *   叶子：D、H、F、G        → n0 = 4
 *   度 1：E                 → n1 = 1
 *   度 2：A、B、C           → n2 = 3
 *   验证：n0 = n2 + 1 → 4 = 3 + 1 √
 *   高度 = 4（H 在第 4 层）
 *
 * 编译运行：
 *   gcc -std=c99 -Wall -Wextra 06_bitree_properties.c -o 06_bitree_properties.exe
 *   ./06_bitree_properties.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

typedef struct BTNode {
    char data;
    struct BTNode *lchild;
    struct BTNode *rchild;
} BTNode;

/* ---------- 建树 / 释放 ---------- */
BTNode *NewNode(char c)
{
    BTNode *p = (BTNode *)malloc(sizeof(BTNode));
    if (p == NULL) {
        printf("  [错误] 内存分配失败\n");
        return NULL;
    }
    p->data = c;
    p->lchild = NULL;
    p->rchild = NULL;
    return p;
}

BTNode *BuildDemoTree(void)
{
    BTNode *A = NewNode('A');
    BTNode *B = NewNode('B');
    BTNode *C = NewNode('C');
    BTNode *D = NewNode('D');
    BTNode *E = NewNode('E');
    BTNode *F = NewNode('F');
    BTNode *G = NewNode('G');
    BTNode *H = NewNode('H');

    if (!A || !B || !C || !D || !E || !F || !G || !H) {
        return NULL;
    }
    A->lchild = B;  A->rchild = C;
    B->lchild = D;  B->rchild = E;
    C->lchild = F;  C->rchild = G;
    E->lchild = H;
    return A;
}

void FreeBT(BTNode *T)
{
    if (T == NULL) {
        return;
    }
    FreeBT(T->lchild);
    FreeBT(T->rchild);
    free(T);
}

/* ============================================================
 * 一、基础统计
 * ============================================================ */

/*
 * CountNodes —— 结点总数
 * 参数：T
 * 返回：结点个数
 *
 * 【递归式】n(T) = 1 + n(左) + n(右)，空树 n = 0。
 * 【终止条件】T == NULL → 返回 0
 * 【每层做什么】数自己 1 个，加上左右子树的结点数
 * 【返回值含义】"以 T 为根的这棵子树一共有几个结点"
 */
int CountNodes(BTNode *T)
{
    if (T == NULL) {
        return 0;
    }
    return 1 + CountNodes(T->lchild) + CountNodes(T->rchild);
}

/*
 * CountLeaves —— 叶子结点数（度为 0）
 * 参数：T
 * 返回：叶子个数
 *
 * 【判定条件】lchild == NULL && rchild == NULL
 * 【易错点 1】只判断 lchild == NULL 就返回 1 —— 错！
 *             一个只有右孩子的结点会被误判成叶子。
 * 【易错点 2】把"最后一个孩子"当叶子 —— 那是树的术语，不是二叉树的。
 */
int CountLeaves(BTNode *T)
{
    if (T == NULL) {
        return 0;
    }
    if (T->lchild == NULL && T->rchild == NULL) {
        return 1;
    }
    return CountLeaves(T->lchild) + CountLeaves(T->rchild);
}

/*
 * CountDegree1 —— 度为 1 的结点数（只有一个孩子）
 * 参数：T
 * 返回：度 1 结点个数
 *
 * 【判定】左右指针【恰好一个】为空。
 * 用"异或"思想写： (l == NULL) != (r == NULL)
 * 也可以写成 (l != NULL && r == NULL) || (l == NULL && r != NULL)
 * 两种写法等价，异或写法更短。
 */
int CountDegree1(BTNode *T)
{
    if (T == NULL) {
        return 0;
    }

    int self = 0;
    int lNull = (T->lchild == NULL);
    int rNull = (T->rchild == NULL);

    if (lNull != rNull) {           /* 恰好一个空 → 度为 1 */
        self = 1;
    }

    return self + CountDegree1(T->lchild) + CountDegree1(T->rchild);
}

/*
 * CountDegree2 —— 度为 2 的结点数（两个孩子都有）
 * 参数：T
 * 返回：度 2 结点个数
 *
 * 判定：lchild != NULL && rchild != NULL
 */
int CountDegree2(BTNode *T)
{
    if (T == NULL) {
        return 0;
    }

    int self = (T->lchild != NULL && T->rchild != NULL) ? 1 : 0;
    return self + CountDegree2(T->lchild) + CountDegree2(T->rchild);
}

/*
 * TreeHeight —— 二叉树的高度（深度）
 * 参数：T
 * 返回：高度；空树 0，只有根 1
 *
 * 【递归式】h(T) = 1 + max(h(左), h(右))
 *
 * 【必须用 max，不能用加法！】
 * 高度是"最长的路径"，不是"左右加起来"。
 * 写 1 + h(左) + h(右) 算出来的是结点数，不是高度 —— 这是超高频错误。
 */
int TreeHeight(BTNode *T)
{
    if (T == NULL) {
        return 0;
    }

    int hl = TreeHeight(T->lchild);
    int hr = TreeHeight(T->rchild);

    return 1 + (hl > hr ? hl : hr);
}

/*
 * CountLevelK —— 第 k 层的结点个数
 * 参数：T、k（根所在层为 1）
 * 返回：第 k 层的结点数
 *
 * 【思路一：带着层号往下走（本函数用的）】
 *   走到一个结点时，如果当前层号 == k，就返回 1（这个结点算一个）；
 *   如果当前层号 > k 或者结点为空，返回 0（不用再往下找了）。
 *   否则把左右子树的结果加起来，层号 +1。
 *
 * 【思路二：用层次遍历，数一数第 k 层出了几个队】见函数 CountLevelKByQueue
 */
int CountLevelK(BTNode *T, int k, int curLevel)
{
    if (T == NULL || curLevel > k) {
        return 0;
    }
    if (curLevel == k) {
        return 1;                    /* 这个结点正好在第 k 层 */
    }
    return CountLevelK(T->lchild, k, curLevel + 1)
         + CountLevelK(T->rchild, k, curLevel + 1);
}

/*
 * CountLevelKByQueue —— 用层次遍历数第 k 层（思路二）
 * 参数：T、k
 * 返回：第 k 层结点数
 *
 * 【优点】天然适合"求第 k 层"这种按层的问题，不看递归深度。
 * 每处理完一层，层号 +1，到第 k 层就把出队个数返回。
 */
int CountLevelKByQueue(BTNode *T, int k)
{
    if (T == NULL || k < 1) {
        return 0;
    }

    BTNode *q[100];
    int front = 0, rear = 0;
    int level = 1;

    q[rear++] = T;

    while (front < rear) {
        int cnt = rear - front;      /* 当前层结点数 */

        if (level == k) {
            return cnt;              /* 正好是第 k 层，直接返回个数 */
        }

        for (int i = 0; i < cnt; i++) {
            BTNode *p = q[front++];
            if (p->lchild && rear < 100) q[rear++] = p->lchild;
            if (p->rchild && rear < 100) q[rear++] = p->rchild;
        }
        level++;
    }

    return 0;                        /* 树没有 k 层这么深 */
}

/*
 * TreeWidth —— 树的宽度（结点最多的那一层的结点数）
 * 参数：T
 * 返回：宽度
 *
 * 【做法】逐层统计，取最大值。层次遍历最顺手。
 */
int TreeWidth(BTNode *T)
{
    if (T == NULL) {
        return 0;
    }

    BTNode *q[100];
    int front = 0, rear = 0;
    int maxWidth = 0;

    q[rear++] = T;

    while (front < rear) {
        int cnt = rear - front;
        if (cnt > maxWidth) {
            maxWidth = cnt;
        }
        for (int i = 0; i < cnt; i++) {
            BTNode *p = q[front++];
            if (p->lchild && rear < 100) q[rear++] = p->lchild;
            if (p->rchild && rear < 100) q[rear++] = p->rchild;
        }
    }
    return maxWidth;
}

/*
 * CountEdges —— 边数
 * 参数：T
 * 返回：边的条数
 *
 * 【结论】二叉树有 n 个结点，就一定有 n-1 条边。
 * 因为除根以外，每个结点都有一个"从父亲指向自己的指针"。
 * 这也是"树"这种结构的本质：n 个结点、n-1 条边的连通图。
 */
int CountEdges(BTNode *T)
{
    int n = CountNodes(T);
    return (n == 0) ? 0 : n - 1;
}

/*
 * SumDegree —— 所有结点的度数之和
 * 参数：T
 * 返回：总度数
 *
 * 【性质】总度数 = 边数 = n - 1
 * 这个性质和"n0 = n2 + 1"是同一个硬币的两面，推导见 README。
 */
int SumDegree(BTNode *T)
{
    if (T == NULL) {
        return 0;
    }

    int deg = 0;
    if (T->lchild != NULL) deg++;
    if (T->rchild != NULL) deg++;

    return deg + SumDegree(T->lchild) + SumDegree(T->rchild);
}

/* ============================================================
 * 二、测试
 * ============================================================ */
int main(void)
{
    printf("========== 二叉树性质统计 ==========\n\n");

    BTNode *root = BuildDemoTree();
    if (root == NULL) {
        return 1;
    }

    printf("【0】树形：\n");
    printf("              A\n");
    printf("            /   \\\n");
    printf("           B     C\n");
    printf("          / \\   / \\\n");
    printf("         D   E F   G\n");
    printf("            /\n");
    printf("           H\n\n");

    /* ---------- 1. 各项统计 ---------- */
    int n  = CountNodes(root);
    int n0 = CountLeaves(root);
    int n1 = CountDegree1(root);
    int n2 = CountDegree2(root);

    printf("【1】结点数统计\n");
    printf("  结点总数 n  = %d\n", n);
    printf("  叶子 n0     = %d   （D、H、F、G）\n", n0);
    printf("  度为1 n1    = %d   （E）\n", n1);
    printf("  度为2 n2    = %d   （A、B、C）\n", n2);
    printf("  三者相加    = %d   （应等于 n）\n\n", n0 + n1 + n2);

    /* ---------- 2. 验证核心性质 ---------- */
    printf("【2】验证核心性质  n0 = n2 + 1\n");
    printf("  n0 = %d,  n2 + 1 = %d\n", n0, n2 + 1);
    printf("  %s\n\n", (n0 == n2 + 1) ? "相等，性质成立 √" : "不等，算错了 ×");

    /* ---------- 3. 边与度数 ---------- */
    printf("【3】验证  边数 = 总度数 = n - 1\n");
    printf("  n - 1        = %d\n", n - 1);
    printf("  边数         = %d\n", CountEdges(root));
    printf("  总度数       = %d\n", SumDegree(root));
    printf("  用 n1 + 2*n2 = %d（度 1 贡献 1，度 2 贡献 2）\n", n1 + 2 * n2);
    printf("  四个数应该全相等\n\n");

    /* ---------- 4. 高度 ---------- */
    printf("【4】高度\n");
    printf("  树高 h = %d  （H 在第 4 层）\n", TreeHeight(root));
    printf("  层数 = %d 层\n\n", TreeHeight(root));

    /* ---------- 5. 每层结点数 ---------- */
    printf("【5】每层结点数（两种算法对照）\n");
    int h = TreeHeight(root);
    for (int k = 1; k <= h + 1; k++) {
        int a = CountLevelK(root, k, 1);
        int b = CountLevelKByQueue(root, k);
        printf("  第 %d 层：递归法 = %d，队列法 = %d  %s\n",
               k, a, b, (a == b) ? "√" : "×");
    }
    printf("  （第 %d 层是 0，因为树只有 %d 层）\n\n", h + 1, h);

    /* ---------- 6. 宽度 ---------- */
    printf("【6】宽度（最宽的那一层）\n");
    printf("  宽度 = %d  （第 3 层有 D、E、F、G 四个）\n\n", TreeWidth(root));

    /* ---------- 7. 用 "n0 = n2 + 1" 反推 ---------- */
    printf("【7】考法演示：已知 n2，求 n0 和 n\n");
    printf("  若一棵二叉树有 %d 个度为 2 的结点，问叶子有多少个？\n", n2);
    printf("  答：n0 = n2 + 1 = %d 个。\n", n2 + 1);
    printf("  若还知道 n1 = %d，则 n = n0 + n1 + n2 = %d。\n\n",
           n1, (n2 + 1) + n1 + n2);

    FreeBT(root);
    root = NULL;
    printf("树已释放。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
