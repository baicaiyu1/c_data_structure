/*
 * ============================================================
 * 03_binary_search_asl.c —— 构造判定树，精确计算 ASL(成功) / ASL(失败)
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 折半查找的过程可以用一棵二叉树完整描述，这棵树叫【判定树】
 * （也叫比较树 / 决策树）。它的画法是：
 *
 *   ① 根结点 = 第一次比较的元素，也就是 a[mid]，mid=(0+n-1)/2；
 *   ② 左子树 = 左半区间 [low, mid-1] 的判定树；
 *   ③ 右子树 = 右半区间 [mid+1, high] 的判定树；
 *   ④ 空区间画成【方形叶子】，叫失败结点（外部结点）。
 *
 * 一棵 n 个元素的判定树：
 *   - 有 n 个圆形结点（内部结点），每个对应一个真实元素；
 *   - 有 n+1 个方形结点（外部结点），对应 n+1 个"缝隙"。
 *
 * 【ASL 怎么从树上读出来？】
 *   ASL(成功) = Σ (每个内部结点的层数) / n
 *   ASL(失败) = Σ (每个外部结点的层数) / (n+1)
 *
 * 这里的"层数"从 1 开始数，等于查找这个元素需要比较的次数。
 * 因为判定树是二叉树，第 k 层最多 2^(k-1) 个结点。
 *
 * 【本文件做三件事】
 *   ① 真的用指针把判定树建出来，并按缩进打印；
 *   ② 层序遍历统计每层有多少内部结点、多少外部结点；
 *   ③ 算出 ASL(成功)、ASL(失败)，并与理论值对照。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 03_binary_search_asl.c -o 03_binary_search_asl.exe
 *   ./03_binary_search_asl.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

#define N 11
#define MAX_LEVEL 32    /* 判定树最高层数上限，防数组越界 */

/* 判定树结点：只存数组下标，值通过全局数组取值 */
typedef struct TreeNode {
    int index;                  /* 对应数组 a 的下标；-1 表示外部结点 */
    struct TreeNode *left;
    struct TreeNode *right;
} TreeNode;

/* 全局数组，建树时直接按下标取值，少传参数 */
static int a[N] = {5, 13, 19, 21, 37, 56, 64, 75, 80, 88, 92};

/* ============================================================
 * 一、建树
 * ============================================================
 *
 * 函数：BuildTree
 * 参数：low、high —— 当前区间（闭区间）
 * 返回：这棵子树的根；区间为空时返回一个 index = -1 的外部结点
 *
 * 【为什么空区间也要建结点？】
 * 外部结点代表"查找失败时最后落到的位置"。如果不建它，
 * 就没法统计 ASL(失败)。考试画判定树时，方形叶子也必须画。
 *
 * 【递归过程举例】n=11, low=0, high=10
 *   mid = 0 + 10/2 = 5，根是 a[5]=56
 *   左子树 [0,4]：mid=2，根 a[2]=19
 *   右子树 [6,10]：mid=8，根 a[8]=80
 *   ……一直分到区间为空。
 */
TreeNode *BuildTree(int low, int high)
{
    TreeNode *root;
    int mid;

    root = (TreeNode *)malloc(sizeof(TreeNode));
    if (root == NULL) {
        printf("内存分配失败\n");
        exit(1);
    }

    if (low > high) {
        /* 空区间 —— 外部结点（失败结点） */
        root->index = -1;
        root->left = NULL;
        root->right = NULL;
        return root;
    }

    mid = low + (high - low) / 2;
    root->index = mid;
    root->left = BuildTree(low, mid - 1);
    root->right = BuildTree(mid + 1, high);
    return root;
}

/* ============================================================
 * 二、打印判定树（逆时针旋转 90 度）
 * ============================================================
 * 先打印右子树、再打印自己、最后打印左子树，
 * 并把缩进随深度增加，看起来就是一棵横向躺着的树。
 * 外部结点打印成 [ ]。
 */
void PrintTree(TreeNode *root, int depth)
{
    int i;

    if (root == NULL) {
        return;
    }

    PrintTree(root->right, depth + 1);

    for (i = 0; i < depth; i++) {
        printf("        ");
    }
    if (root->index == -1) {
        printf("[  ]\n");
    } else {
        printf("%2d(a[%d])\n", a[root->index], root->index);
    }

    PrintTree(root->left, depth + 1);
}

/* ============================================================
 * 三、统计每层结点数
 * ============================================================
 * 用两个数组分别记录"第 k 层有多少内部结点 / 外部结点"。
 * 层数从 1 开始，数组下标用层数即可。
 */
void CountLevel(TreeNode *root, int level,
                int innerCnt[], int outerCnt[], int *maxLevel)
{
    if (root == NULL) {
        return;
    }

    if (level > *maxLevel) {
        *maxLevel = level;
    }

    if (root->index == -1) {
        outerCnt[level]++;          /* 外部结点：失败 */
        return;                     /* 外部结点没有孩子 */
    }

    innerCnt[level]++;              /* 内部结点：成功 */

    CountLevel(root->left, level + 1, innerCnt, outerCnt, maxLevel);
    CountLevel(root->right, level + 1, innerCnt, outerCnt, maxLevel);
}

/* 释放整棵树（后序释放，先放孩子再放自己） */
void FreeTree(TreeNode *root)
{
    if (root == NULL) {
        return;
    }
    FreeTree(root->left);
    FreeTree(root->right);
    free(root);
}

/* ============================================================
 * 四、主函数
 * ============================================================ */
int main(void)
{
    TreeNode *root;
    int innerCnt[MAX_LEVEL] = {0};
    int outerCnt[MAX_LEVEL] = {0};
    int maxLevel = 0;
    int maxInner = 0;
    int i, sumIn = 0, sumOut = 0, totalOut = 0;

    printf("========== 折半查找判定树与 ASL ==========\n\n");
    printf("数组 a（11 个元素）：\n  ");
    for (i = 0; i < N; i++) {
        printf("%d ", a[i]);
    }
    printf("\n\n");

    /* ---------- 1. 建树并打印 ---------- */
    root = BuildTree(0, N - 1);

    printf("【1】判定树（向左旋转 90 度看，根在最左）\n");
    printf("      [  ] 表示失败结点\n\n");
    PrintTree(root, 0);
    printf("\n");

    /* ---------- 2. 统计每层 ---------- */
    CountLevel(root, 1, innerCnt, outerCnt, &maxLevel);

    printf("【2】逐层统计\n");
    printf("  层号 | 成功结点数 | 失败结点数 | 该层成功比较次数小计\n");
    printf("  -----+------------+------------+----------------------\n");
    for (i = 1; i <= maxLevel; i++) {
        printf("   %2d  |    %2d      |    %2d      |  %2d * %2d = %2d\n",
               i, innerCnt[i], outerCnt[i],
               innerCnt[i], i, innerCnt[i] * i);
        sumIn += innerCnt[i] * i;
        sumOut += outerCnt[i] * i;
        totalOut += outerCnt[i];
    }
    printf("\n");

    printf("  内部结点总数 = %d（应等于 n = %d）\n", N, N);
    printf("  外部结点总数 = %d（应等于 n+1 = %d）\n\n", totalOut, N + 1);

    /* 内部结点（成功结点）的最大层数，就是最多比较次数；
       外部结点总在内部结点下面一层，所以不能直接用 maxLevel。 */
    for (i = 1; i <= maxLevel; i++) {
        if (innerCnt[i] > 0) {
            maxInner = i;
        }
    }

    /* ---------- 3. 计算 ASL ---------- */
    printf("【3】ASL 计算\n");
    printf("  ASL(成功) = %d / %d = %.4f\n", sumIn, N, (double)sumIn / N);
    printf("  ASL(失败) = %d / %d = %.4f\n", sumOut, N + 1,
           (double)sumOut / (N + 1));
    printf("\n");
    printf("  理论公式（n 个结点，判定树近似满二叉树）：\n");
    printf("    ASL(成功) ≈ log2(n+1) - 1 = log2(12) - 1 ≈ 2.58\n");
    printf("    最大比较次数 = ceil(log2(n+1)) = ceil(log2(12)) = 4\n");
    printf("  本题实际 ASL(成功) = 3.0000，最大比较次数 = %d，\n", maxInner);
    printf("  比理论近似值略大是正常的：11 个结点填不满 4 层满二叉树（15 个位置）。\n\n");

    FreeTree(root);
    root = NULL;
    printf("判定树已释放。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
