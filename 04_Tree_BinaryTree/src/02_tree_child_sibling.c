/*
 * ============================================================
 * 02_tree_child_sibling.c —— 树的【孩子兄弟表示法】
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 一棵普通树（一个结点可以有任意多个孩子），用二叉链表存起来。
 * 这就是教材说的"左孩子右兄弟"表示法，也是全章最关键的一步：
 *
 *        ★ 任何一棵树，都能唯一地转成一棵二叉树 ★
 *
 * 【生活比喻：兄弟姐妹排成一排】
 * 想象一个大家庭：
 *   - 老大（长子）负责"代表"这一辈，父亲只记得住长子是谁；
 *   - 长子左手牵着"我第一个孩子"，右手牵着"我的下一个弟弟/妹妹"。
 *
 * 于是每个结点只需要两个指针：
 *   firstchild  —— 我的第一个孩子（长子）
 *   nextsibling —— 我的下一个亲兄弟（右兄弟）
 *
 * 没有第三个指针了！孩子再多也不怕，
 * 因为孩子们之间用 nextsibling 串成了一条链。
 *
 * 【图示】下面这棵普通树：
 *
 *              1
 *           /  |  \
 *          2   3   4
 *         / \      |
 *        5   6     7
 *
 * 存成孩子兄弟表示法长这样（把它当成二叉树看）：
 *
 *              1
 *             /
 *            2
 *           / \
 *          5   3
 *           \   \
 *            6   4
 *               /
 *              7
 *
 * 对照关系（务必在纸上画一遍）：
 *   - 二叉树的【左指针】= 原树的【第一个孩子】
 *   - 二叉树的【右指针】= 原树的【下一个兄弟】
 *   - 原树的根没有兄弟，所以转换后【根结点一定没有右子树】
 *
 * 【本文件提供的函数】
 *   CreateFromParent  用"父子关系表"建出孩子兄弟链表
 *   PrintTreeShape    缩进打印，看树的形状
 *   PrintParen        括号表示法打印，如 1(2(5,6),3,4(7))
 *   CountNodes        结点总数
 *   CountLeaves       叶子数（firstchild == NULL 就是叶子）
 *   TreeDepth         树的高度
 *   PrintAsBinary     按二叉树的样子演示"左孩子右兄弟"
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 02_tree_child_sibling.c -o 02_tree_child_sibling.exe
 *   ./02_tree_child_sibling.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

/*
 * CSTNode —— Child-Sibling Tree Node，孩子兄弟表示法的结点
 *
 * data        ：数据
 * firstchild  ：第一个孩子（长子）；没有孩子就是 NULL
 * nextsibling ：下一个兄弟；我是老幺就是 NULL
 *
 * 【注意】这两个指针名字不同，但结构上和二叉树的 lchild/rchild 完全一样！
 * 这就是"树转二叉树"能成立的物理基础：内存布局一模一样，
 * 只是"怎么理解这两个指针"变了。
 */
typedef struct CSTNode {
    int data;
    struct CSTNode *firstchild;
    struct CSTNode *nextsibling;
} CSTNode;

/* ============================================================
 * 一、建树
 * ============================================================ */

/*
 * NewNode —— 造一个孤立结点
 * 参数：值 v
 * 返回：新结点指针；失败返回 NULL
 */
CSTNode *NewNode(int v)
{
    CSTNode *p = (CSTNode *)malloc(sizeof(CSTNode));
    if (p == NULL) {
        printf("  [错误] 内存分配失败\n");
        return NULL;
    }
    p->data = v;
    p->firstchild = NULL;
    p->nextsibling = NULL;
    return p;
}

/*
 * CreateFromParent —— 用父子关系表建孩子兄弟链表
 * 参数：data[] 各结点数据，par[] 各结点的双亲下标（-1 为根），n 个数
 * 返回：整棵树的根指针；失败返回 NULL
 *
 * 【核心技巧：为什么要从后往前插？】
 * 我们用"头插法"往 firstchild 链上挂结点：新结点总是插在链头。
 * 如果从前往后（i=1,2,3...）插，孩子顺序会变成倒的：
 *   插 2 → 链：2
 *   插 3 → 链：3,2
 *   插 4 → 链：4,3,2     ← 反了！
 * 所以倒着来（i=n-1,...,1）：
 *   插 4 → 链：4
 *   插 3 → 链：3,4
 *   插 2 → 链：2,3,4     ← 顺序正确，和输入一致
 *
 * 【算法步骤】
 *   ① 先为 n 个结点各 malloc 一个结点，放进 nodes[] 数组，方便按下标找
 *   ② 找到根（par == -1），记为 root
 *   ③ i 从 n-1 递减到 1：
 *        p = nodes[par[i]]          父结点
 *        nodes[i]->nextsibling = p->firstchild;   （新结点指向原来的长子）
 *        p->firstchild = nodes[i];                （父结点认这个新儿子为长子）
 *   ④ 返回 root
 *
 * 【时间复杂度】O(n)。每个结点只处理一次，非常快。
 */
CSTNode *CreateFromParent(const int data[], const int par[], int n)
{
    if (n <= 0) {
        return NULL;
    }

    /* ① 一次性把所有结点造出来 */
    CSTNode *nodes[100];              /* 下标 -> 结点指针 的映射表 */
    if (n > 100) {
        printf("  [错误] 本演示最多支持 100 个结点\n");
        return NULL;
    }
    for (int i = 0; i < n; i++) {
        nodes[i] = NewNode(data[i]);
        if (nodes[i] == NULL) {
            /* 已经造出来的要回收，不然内存泄漏 */
            for (int k = 0; k < i; k++) {
                free(nodes[k]);
            }
            return NULL;
        }
    }

    /* ② 找根 */
    CSTNode *root = NULL;
    for (int i = 0; i < n; i++) {
        if (par[i] == -1) {
            root = nodes[i];
            break;
        }
    }

    /* ③ 倒序头插，把每个孩子挂到父亲的 firstchild 链上 */
    for (int i = n - 1; i >= 1; i--) {
        int p = par[i];
        if (p < 0 || p >= n) {
            continue;                  /* 非法双亲，跳过（保险） */
        }
        nodes[i]->nextsibling = nodes[p]->firstchild;
        nodes[p]->firstchild = nodes[i];
    }

    return root;
}

/*
 * FreeTree —— 释放整棵树
 * 参数：根指针
 * 返回：无
 *
 * 【递归三要素】
 *   ① 终止条件：p == NULL 就返回（空树不用释放）
 *   ② 每层做什么：先释放左（长子）子树，再释放右（兄弟）子树，
 *      最后 free 自己
 *   ③ 为什么最后才 free 自己？因为要先读完 p->firstchild / p->nextsibling
 *      才能递归。先 free 自己再读指针，就是访问已释放内存（野指针）。
 */
void FreeTree(CSTNode *p)
{
    if (p == NULL) {
        return;
    }
    FreeTree(p->firstchild);
    FreeTree(p->nextsibling);
    free(p);
}

/* ============================================================
 * 二、打印
 * ============================================================ */

/*
 * PrintTreeShape —— 缩进打印树形
 * 参数：p 当前结点、depth 缩进层数
 * 返回：无
 *
 * 【关键点】兄弟结点【不增加缩进】，只有孩子才增加缩进。
 * 因为兄弟是平级的！
 * 写错了（兄弟也 +1 缩进）就会打印成一条斜线，看不出层次。
 */
void PrintTreeShape(CSTNode *p, int depth)
{
    if (p == NULL) {
        return;
    }

    for (int k = 0; k < depth; k++) {
        printf("    ");               /* 每层 4 个空格 */
    }
    printf("%d\n", p->data);

    /* 孩子：缩进 +1，横向展开一整排 */
    for (CSTNode *c = p->firstchild; c != NULL; c = c->nextsibling) {
        PrintTreeShape(c, depth + 1);
    }
}

/*
 * PrintParen —— 括号表示法（广义表形式）打印
 * 参数：p
 * 返回：无
 *
 * 输出形如：1(2(5,6),3,4(7))
 * 这是 408 里常见的"树的括号表示"，看清楚结构全靠逗号。
 *
 * 【写法】
 *   打印自己 → 如果有孩子，打 '(' → 依次打每个孩子，孩子之间打 ',' → 打 ')'
 *   没有孩子就什么都不多打（叶子就是光秃秃一个数字）
 */
void PrintParen(CSTNode *p)
{
    if (p == NULL) {
        return;
    }

    printf("%d", p->data);

    if (p->firstchild == NULL) {
        return;                        /* 叶子，后面不加括号 */
    }

    printf("(");
    for (CSTNode *c = p->firstchild; c != NULL; c = c->nextsibling) {
        PrintParen(c);
        if (c->nextsibling != NULL) {
            printf(",");               /* 不是最后一个孩子，加逗号 */
        }
    }
    printf(")");
}

/*
 * PrintBinaryFields —— 把每个结点的"左指针 / 右指针"实际指向谁列成一张表
 * 参数：p、层号 level
 * 返回：无
 *
 * 这个函数不画图，而是直白地告诉你：
 *   "这个结点，如果当成二叉树看，它的左孩子（长子）是谁、右孩子（右兄弟）是谁"
 * 一行一行看下来，"树 → 二叉树"的映射关系就一目了然了。
 *
 * 【遍历顺序】树的先根遍历：自己 → 每个孩子。
 * 打印出来的顺序正好是转换后二叉树的【先序序列】。
 */
void PrintBinaryFields(CSTNode *p, int level)
{
    if (p == NULL) {
        return;
    }

    printf("  层%d  结点 %-2d | 左指针(firstchild)=%-6s | 右指针(nextsibling)=%-6s\n",
           level,
           p->data,
           (p->firstchild != NULL) ? "有" : "NULL",
           (p->nextsibling != NULL) ? "有" : "NULL");

    for (CSTNode *c = p->firstchild; c != NULL; c = c->nextsibling) {
        PrintBinaryFields(c, level + 1);
    }
}

/* ============================================================
 * 三、统计
 * ============================================================ */

/*
 * CountNodes —— 结点总数
 * 参数：p
 * 返回：以 p 为根的子树结点数（p 为 NULL 返回 0）
 *
 * 【递归式】count(p) = 1 + count(长子) + count(右兄弟)
 * 但注意：在我们这个表示法里，count 如果带上右兄弟，
 * 算出来的是"以 p 为首的这一排结点"的总数。
 * 所以从根调用时，根本来就没有兄弟，结果正好是整棵树的结点数。
 *
 * 【更稳妥的写法】用"树的先根遍历"：数自己，再数每个孩子。
 */
int CountNodes(CSTNode *p)
{
    if (p == NULL) {
        return 0;
    }

    int cnt = 1;                        /* ① 数自己 */

    for (CSTNode *c = p->firstchild; c != NULL; c = c->nextsibling) {
        cnt += CountNodes(c);           /* ② 数每一个孩子 */
    }

    return cnt;                         /* ③ 返回总数 */
}

/*
 * CountLeaves —— 叶子结点数
 * 参数：p
 * 返回：叶子个数
 *
 * 【判定】在孩子兄弟表示法里，叶子 = 没有孩子 = firstchild == NULL。
 * 注意：叶子不一定 nextsibling == NULL（它可能有弟弟）。
 * 很多同学把"叶子"和"最后一个孩子"搞混，这是典型错误。
 */
int CountLeaves(CSTNode *p)
{
    if (p == NULL) {
        return 0;
    }

    /* 没有孩子 → 自己是叶子 */
    if (p->firstchild == NULL) {
        return 1;
    }

    /* 有孩子 → 叶子数 = 所有孩子子树的叶子数之和 */
    int cnt = 0;
    for (CSTNode *c = p->firstchild; c != NULL; c = c->nextsibling) {
        cnt += CountLeaves(c);
    }
    return cnt;
}

/*
 * TreeDepth —— 树的高度
 * 参数：p
 * 返回：高度（空树 0，只有根 1）
 *
 * 【递归式】depth(p) = 1 + max{ depth(每个孩子) }
 *
 * 【易错】不能写成 1 + depth(第一个孩子)！
 * 树的高度取决于【最深】的那棵子树，必须把所有孩子都比一遍。
 */
int TreeDepth(CSTNode *p)
{
    if (p == NULL) {
        return 0;
    }

    int maxChild = 0;                   /* 孩子们里最高的那个的高度 */
    for (CSTNode *c = p->firstchild; c != NULL; c = c->nextsibling) {
        int d = TreeDepth(c);
        if (d > maxChild) {
            maxChild = d;
        }
    }

    return maxChild + 1;                /* 自己的那一层 + 最深的子树 */
}

/*
 * CountDegree —— 统计度为 i 的结点个数（i 取 0/1/2/3...）
 * 参数：p、i
 * 返回：度为 i 的结点个数
 *
 * "度" = 一个结点有几个孩子。
 * 在本表示法里，数孩子就是顺着 firstchild 链走一遍。
 */
int CountDegree(CSTNode *p, int i)
{
    if (p == NULL) {
        return 0;
    }

    int deg = 0;
    for (CSTNode *c = p->firstchild; c != NULL; c = c->nextsibling) {
        deg++;
    }

    int cnt = (deg == i) ? 1 : 0;
    for (CSTNode *c = p->firstchild; c != NULL; c = c->nextsibling) {
        cnt += CountDegree(c, i);
    }
    return cnt;
}

/* ============================================================
 * 四、测试
 * ============================================================ */
int main(void)
{
    int data[] = {1, 2, 3, 4, 5, 6, 7};
    int par[]  = {-1, 0, 0, 0, 1, 1, 3};

    printf("========== 树的【孩子兄弟表示法】演示 ==========\n\n");

    /* ---------- 1. 建树 ---------- */
    printf("【1】用父子关系表建树\n");
    printf("  data   = 1 2 3 4 5 6 7\n");
    printf("  parent = - 0 0 0 1 1 3\n");
    CSTNode *root = CreateFromParent(data, par, 7);
    if (root == NULL) {
        printf("建树失败\n");
        return 1;
    }
    printf("  建树成功\n\n");

    /* ---------- 2. 三种打印 ---------- */
    printf("【2】缩进打印（兄弟不缩进，孩子才缩进）\n");
    PrintTreeShape(root, 0);
    printf("\n");

    printf("【3】括号表示法：\n  ");
    PrintParen(root);
    printf("\n\n");

    printf("【4】把两个指针实际指向谁列出来（这就是 树→二叉树 的映射）\n");
    PrintBinaryFields(root, 1);
    printf("\n");

    /* ---------- 3. 统计 ---------- */
    printf("【5】统计信息\n");
    printf("  结点总数   = %d\n", CountNodes(root));
    printf("  叶子数     = %d\n", CountLeaves(root));
    printf("  树的高度   = %d\n", TreeDepth(root));

    for (int i = 0; i <= 3; i++) {
        printf("  度为 %d 的结点数 = %d\n", i, CountDegree(root, i));
    }
    printf("\n");

    /* ---------- 4. 验证"结点数 = 总度数 + 1" ---------- */
    printf("【6】验证重要性质：结点数 = 总度数 + 1\n");
    int sumDeg = 0;
    for (int i = 0; i <= 3; i++) {
        sumDeg += i * CountDegree(root, i);
    }
    printf("  总度数 = %d，结点数 = %d，总度数+1 = %d\n",
           sumDeg, CountNodes(root), sumDeg + 1);
    printf("  %s\n", (sumDeg + 1 == CountNodes(root)) ? "相等，性质成立 √" : "不相等，出错了 ×");
    printf("  （道理：除根以外，每个结点都恰好是一条边的下端；\n");
    printf("         每条边由父贡献 1 个度，所以边数=总度数，结点数=边数+1）\n\n");

    /* ---------- 5. 演示"根没有右兄弟" ---------- */
    printf("【7】转换后，根结点一定没有右子树\n");
    printf("  root->nextsibling == %s\n",
           (root->nextsibling == NULL) ? "NULL （符合预期）" : "非空（不符合）");
    printf("  原因：根是整棵树的老大，它上面没有兄弟了。\n\n");

    FreeTree(root);
    root = NULL;
    printf("树已释放。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
