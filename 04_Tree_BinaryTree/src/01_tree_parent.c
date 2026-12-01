/*
 * ============================================================
 * 01_tree_parent.c —— 树的【双亲表示法】建树与各种基本操作
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 一棵普通的树（不是二叉树！一个结点可以有 3 个、5 个孩子），
 * 怎么存到计算机里？教材给了三种办法，这是第一种：双亲表示法。
 *
 * 【生活比喻：户口本】
 * 每个村都有一本户口册，一页记一个人。每页上写两样东西：
 *   ① 这个人叫什么（data）
 *   ② 他爸爸是第几页上的那个人（parent，一个下标）
 *
 * 于是整棵树 = 一张"顺序表"，表里每一项 = 一个结点。
 * 这样存的好处：找爸爸特别快（O(1)，直接查 parent 下标）。
 * 坏处：找儿子特别慢（得把整张表扫一遍，看谁的 parent 是我）。
 *
 * 【本文件建的是这棵树】
 *
 *              1
 *           /  |  \
 *          2   3   4
 *         / \      |
 *        5   6     7
 *
 * 对应的顺序表（下标从 0 开始）：
 *
 *   下标:    0    1    2    3    4    5    6
 *   data:    1    2    3    4    5    6    7
 *   parent: -1    0    0    0    1    1    3
 *            ↑
 *          -1 表示"没有爸爸"，也就是根结点
 *
 * 【本文件提供的函数】
 *   InitTree         初始化空树
 *   CreateTree       用一份"父子关系表"批量建树
 *   PrintTable       把顺序表原样打印出来（看存储的样子）
 *   PrintTreeShape   缩进打印，把树"竖着画"出来
 *   Parent           查某个结点的双亲下标
 *   PrintChildren    查某个结点的所有孩子
 *   TreeDepth        求树的高度（顺着 parent 链往上数）
 *   PrintPathToRoot  打印某结点到根的路径
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 01_tree_parent.c -o 01_tree_parent.exe
 *   ./01_tree_parent.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

#define MAXSIZE 100   /* 这棵树最多装 100 个结点，超过就装不下了 */

/*
 * PTNode —— Parent Tree Node，双亲表示法的一个结点
 *
 * data   ：这个结点装的数据（本例用 1~7 的整数）
 * parent ：它爸爸在数组里的下标；根结点没有爸爸，填 -1
 *
 * 【新手坑】parent 存的是"下标"不是"数据值"！
 * 比如 data=5 的结点，parent=1，意思是"我爸爸在下标 1 的位置"，
 * 而下标 1 那个结点的 data 是 2。千万别把 parent 当成数据值读。
 */
typedef struct {
    int data;
    int parent;
} PTNode;

/*
 * PTree —— 整棵树
 *
 * nodes ：静态数组，一次性开好 MAXSIZE 个格子（顺序存储）
 * n     ：现在实际用了几个格子，也就是结点总数
 *
 * 【为什么用静态数组？】408 教材就是这么写的，简单直观。
 * 真实工程里会 malloc 一块动态数组，思路一样。
 */
typedef struct {
    PTNode nodes[MAXSIZE];
    int n;
} PTree;

/* ============================================================
 * 一、初始化与建树
 * ============================================================ */

/*
 * InitTree —— 把树清空
 * 参数：T 指向一棵树的指针
 * 返回：无
 *
 * 只做一件事：n = 0，表示"一个结点都没有"。
 * 数组里的旧数据不用清，因为 n=0 时我们根本不会去读它们。
 */
void InitTree(PTree *T)
{
    T->n = 0;
}

/*
 * CreateTree —— 按"父子关系表"建树
 * 参数：T      目标树
 *       data[] 每个结点的数据，按数组下标顺序给
 *       par[]  每个结点的双亲下标，-1 表示根
 *       n      结点个数
 * 返回：1 成功，0 失败（结点太多 / 参数非法）
 *
 * 【思路】这一步其实就是"抄作业"：人家已经把表算好了，我们照抄。
 * 真实场景里，父子关系可能来自文件、来自用户输入，
 * 那时才需要"边读边插"，本质也是往这张表里填格子。
 *
 * 【三个检查】
 *   ① n 不能是负数，也不能超过 MAXSIZE
 *   ② 每个 parent 必须 < n（不能指向一个不存在的格子）
 *   ③ parent 只能是 -1 或者 [0, n-1]
 */
int CreateTree(PTree *T, const int data[], const int par[], int n)
{
    /* ① 数量合法性检查 */
    if (n < 0 || n > MAXSIZE) {
        printf("  [建树失败] 结点数 %d 超出范围 [0, %d]\n", n, MAXSIZE);
        return 0;
    }

    T->n = n;

    /* ② 逐个格子填数据 */
    for (int i = 0; i < n; i++) {
        T->nodes[i].data = data[i];
        T->nodes[i].parent = par[i];
    }

    /* ③ 检查每个 parent 是否合法 */
    for (int i = 0; i < n; i++) {
        int p = T->nodes[i].parent;
        if (p != -1 && (p < 0 || p >= n)) {
            printf("  [建树失败] 下标 %d 的 parent=%d 非法\n", i, p);
            T->n = 0;          /* 回滚成空树，避免留下半成品 */
            return 0;
        }
        if (p == i) {
            printf("  [建树失败] 下标 %d 的 parent 指向自己，成环了\n", i);
            T->n = 0;
            return 0;
        }
    }

    return 1;
}

/* ============================================================
 * 二、打印：看清"存储的样子"和"树的样子"
 * ============================================================ */

/*
 * PrintTable —— 把顺序表原样打印出来
 * 参数：T
 * 返回：无
 *
 * 这就是双亲表示法的"真面目"：一张两列的表。
 * 考试里让你"画出双亲表示法的存储结构"，画的就是这张表。
 */
void PrintTable(const PTree *T)
{
    printf("  下标 | data | parent\n");
    printf("  -----+------+-------\n");
    for (int i = 0; i < T->n; i++) {
        printf("  %4d | %4d | %5d", i, T->nodes[i].data, T->nodes[i].parent);
        if (T->nodes[i].parent == -1) {
            printf("   <- 根（没有爸爸）");
        }
        printf("\n");
    }
}

/*
 * PrintTreeShape —— 把树"竖着画"出来（用缩进表示层级）
 * 参数：T、当前结点下标 root、缩进层数 depth
 * 返回：无
 *
 * 【递归三要素】
 *   ① 终止条件：root 非法（<0 或 >= n）就返回
 *   ② 每层做什么：先打印自己的缩进和数据，然后……找自己的孩子
 *   ③ 但是！双亲表示法找孩子要找遍全表，所以这里只能"扫一遍数组"，
 *      凡是 parent == root 的，就是我的孩子，对它递归。
 *
 * 【为什么这个函数是 O(n^2) 的？】
 * 每到一个结点，都要把整张表扫一遍找孩子（O(n)）；
 * 一共有 n 个结点，所以总共 O(n^2)。
 * 这正好说明了双亲表示法的致命缺点：找孩子慢。
 * （孩子表示法就是为了解决这个问题，见 02 号文件）
 */
void PrintTreeShape(const PTree *T, int root, int depth)
{
    /* ① 终止条件：下标越界说明这个"孩子"不存在，直接返回 */
    if (root < 0 || root >= T->n) {
        return;
    }

    /* ② 打印自己：先打 depth*2 个空格做缩进，再打数据 */
    for (int k = 0; k < depth; k++) {
        printf("  ");
    }
    printf("%d\n", T->nodes[root].data);

    /* ③ 找孩子：扫全表，谁的 parent 是我，谁就是我孩子 */
    for (int i = 0; i < T->n; i++) {
        if (T->nodes[i].parent == root) {
            PrintTreeShape(T, i, depth + 1);
        }
    }
}

/* ============================================================
 * 三、查询类操作
 * ============================================================ */

/*
 * Parent —— 查下标 i 的结点的双亲下标
 * 参数：T、下标 i
 * 返回：双亲下标；i 非法或没有双亲（根）返回 -1
 *
 * 【复杂度 O(1)】这是双亲表示法唯一的强项：
 * 数组下标直接定位，一步到位，不需要任何循环。
 */
int Parent(const PTree *T, int i)
{
    if (i < 0 || i >= T->n) {
        return -1;
    }
    return T->nodes[i].parent;
}

/*
 * PrintChildren —— 打印下标 i 的所有孩子
 * 参数：T、下标 i
 * 返回：孩子个数
 *
 * 【复杂度 O(n)】没有捷径，只能从头扫到尾，
 * 检查每一个结点的 parent 是不是 i。
 *
 * 【生活比喻】想知道老王有几个孩子，
 * 双亲表示法这本"户口本"上没有"子女"这一栏，
 * 只能把整个村的花名册翻一遍，看谁的父亲栏填的是老王。
 */
int PrintChildren(const PTree *T, int i)
{
    int cnt = 0;

    /* 先检查下标，再访问数据。顺序反了就是"越界读"，是常见 bug */
    if (i < 0 || i >= T->n) {
        printf("  下标 %d 非法，无法查询孩子\n", i);
        return 0;
    }

    printf("  结点 %d 的孩子：", T->nodes[i].data);
    for (int k = 0; k < T->n; k++) {
        if (T->nodes[k].parent == i) {
            printf("%d ", T->nodes[k].data);
            cnt++;
        }
    }
    if (cnt == 0) {
        printf("（无，是叶子结点）");
    }
    printf("\n");

    return cnt;
}

/*
 * TreeDepth —— 求树的高度（= 结点的最大层次）
 * 参数：T
 * 返回：高度；空树返回 0
 *
 * 【思路】对每个结点，顺着 parent 链一路往上数到根，
 * 数出它自己的层数，所有结点层数的最大值就是树高。
 *
 * 【走查】以下标 4（data=5）为例：
 *   4 -> parent=1 -> parent=0 -> parent=-1 停
 *   经过的结点数 3，所以它第 3 层。
 *
 * 【复杂度 O(n·h)】最坏是一条链，h=n，退化成 O(n^2)。
 */
int TreeDepth(const PTree *T)
{
    int maxDepth = 0;

    for (int i = 0; i < T->n; i++) {
        int level = 0;         /* 从 0 开始数，每往上走一步 +1 */
        int p = i;

        /* 只要还不是根（parent != -1），就往上爬 */
        while (p != -1) {
            level++;
            p = T->nodes[p].parent;

            /* 【防死循环保险】如果数据有环，这里会无限转，
             * 加一个层数上限：层数不可能超过结点总数 */
            if (level > T->n) {
                printf("  [警告] parent 链成环了，数据有误\n");
                return -1;
            }
        }

        if (level > maxDepth) {
            maxDepth = level;
        }
    }

    return maxDepth;
}

/*
 * PrintPathToRoot —— 打印下标 i 的结点到根的路径
 * 参数：T、下标 i
 * 返回：无
 *
 * 双亲表示法最擅长的操作之一：往上走永远有路。
 *
 * 【输出示例】下标 4（data=5）：
 *   5 -> 2 -> 1
 */
void PrintPathToRoot(const PTree *T, int i)
{
    if (i < 0 || i >= T->n) {
        printf("  下标 %d 非法\n", i);
        return;
    }

    printf("  结点 %d 到根的路径：", T->nodes[i].data);

    int p = i;
    int guard = 0;                 /* 防止成环死循环 */
    while (p != -1 && guard <= T->n) {
        printf("%d", T->nodes[p].data);
        p = T->nodes[p].parent;
        if (p != -1) {
            printf(" -> ");
        }
        guard++;
    }
    printf("\n");
}

/* ============================================================
 * 四、测试主函数
 * ============================================================ */
int main(void)
{
    PTree T;

    /* 准备数据：这 7 个结点构成本文开头画的那棵树 */
    int data[] = {1, 2, 3, 4, 5, 6, 7};
    int par[]  = {-1, 0, 0, 0, 1, 1, 3};

    printf("========== 树的【双亲表示法】演示 ==========\n\n");

    /* ---------- 1. 建树 ---------- */
    printf("【1】初始化 + 建树\n");
    InitTree(&T);
    if (!CreateTree(&T, data, par, 7)) {
        printf("建树失败，程序退出\n");
        return 1;
    }
    printf("  建树成功，共 %d 个结点\n\n", T.n);

    /* ---------- 2. 看存储结构 ---------- */
    printf("【2】双亲表示法的存储结构（一张两列的表）\n");
    PrintTable(&T);
    printf("\n");

    /* ---------- 3. 看树的形状 ---------- */
    printf("【3】把树竖着画出来（缩进 = 层级）\n");
    /* 找根：parent == -1 的那个下标 */
    int rootIdx = -1;
    for (int i = 0; i < T.n; i++) {
        if (T.nodes[i].parent == -1) {
            rootIdx = i;
            break;
        }
    }
    if (rootIdx == -1) {
        printf("  错误：找不到根结点\n");
        return 1;
    }
    PrintTreeShape(&T, rootIdx, 0);
    printf("\n");

    /* ---------- 4. 查双亲：O(1) 的强项 ---------- */
    printf("【4】查双亲（O(1)，数组直接定位）\n");
    for (int i = 0; i < T.n; i++) {
        int p = Parent(&T, i);
        if (p == -1) {
            printf("  data=%d（下标 %d）是根，没有双亲\n", T.nodes[i].data, i);
        } else {
            printf("  data=%d（下标 %d）的双亲是 data=%d（下标 %d）\n",
                   T.nodes[i].data, i, T.nodes[p].data, p);
        }
    }
    printf("\n");

    /* ---------- 5. 查孩子：O(n) 的弱项 ---------- */
    printf("【5】查孩子（O(n)，必须扫全表）\n");
    for (int i = 0; i < T.n; i++) {
        PrintChildren(&T, i);
    }
    printf("\n");

    /* ---------- 6. 求高度 ---------- */
    printf("【6】求树的高度\n");
    printf("  树的高度 = %d\n", TreeDepth(&T));
    printf("  （约定：根的层次为 1，所以高度 = 最大层次号）\n\n");

    /* ---------- 7. 到根的路径 ---------- */
    printf("【7】每个结点到根的路径（双亲表示法的强项：往上走）\n");
    for (int i = 0; i < T.n; i++) {
        PrintPathToRoot(&T, i);
    }
    printf("\n");

    /* ---------- 8. 故意建一棵非法树，看检查是否生效 ---------- */
    printf("【8】错误示范：parent 指向不存在的下标\n");
    int badPar[] = {-1, 0, 99};       /* 99 越界 */
    PTree bad;
    InitTree(&bad);
    if (!CreateTree(&bad, data, badPar, 3)) {
        printf("  建树被正确拒绝，bad.n = %d\n", bad.n);
    }

    printf("\n========== 演示结束 ==========\n");
    return 0;
}
