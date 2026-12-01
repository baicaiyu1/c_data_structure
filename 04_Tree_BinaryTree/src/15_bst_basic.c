/*
 * ============================================================
 * 15_bst_basic.c —— 二叉排序树（BST）基础操作（为第 6 章铺垫）
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 二叉排序树（Binary Search Tree，简称 BST），又叫二叉查找树。
 * 它是"查找"那一章的主角，但它的结构是二叉树，所以放在这里先打基础。
 *
 * 【定义（三句话，缺一不可）】
 *   ① 若左子树不空，则左子树上【所有】结点的值都【小于】根的值；
 *   ② 若右子树不空，则右子树上【所有】结点的值都【大于】根的值；
 *   ③ 左右子树也分别是二叉排序树。
 *
 * 【最容易错的理解】只看"直接孩子"是不够的！
 * 必须是"整棵左子树的所有结点"都小于根。
 * 比如下面这棵树【不是】BST：
 *
 *          10
 *         /  \
 *        5    15
 *       / \
 *      3   12      ← 12 是 10 的左子树里的结点，却比 10 大 → 违规！
 *
 * 【最重要的一条性质（考点）】
 *   对 BST 做【中序遍历】，得到的一定是【递增有序】序列。
 * 反过来说：如果一个二叉树的中序遍历是递增的，它就是 BST。
 * 这条性质把"树"和"有序"联系起来了，是 BST 所有算法的根基。
 *
 * 【生活比喻：查字典】
 * 查字典时，你先翻到中间，看要找的字在左边还是右边，
 * 然后只在那一半里继续找。每次排除一半，这就是 BST 的查找思路。
 *
 * 【本文件提供的函数】
 *   Insert       插入（递归 + 非递归两种）
 *   Search       查找
 *   Delete       删除（三种情况）
 *   MinNode/MaxNode  最小值/最大值
 *   InOrder      中序遍历（验证有序）
 *   IsBST        判断一棵二叉树是不是 BST
 *
 * 编译运行：
 *   gcc -std=c99 -Wall -Wextra 15_bst_basic.c -o 15_bst_basic.exe
 *   ./15_bst_basic.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

typedef struct BSTNode {
    int data;
    struct BSTNode *lchild;
    struct BSTNode *rchild;
} BSTNode;

/* ---------- 基础工具 ---------- */

BSTNode *NewNode(int v)
{
    BSTNode *p = (BSTNode *)malloc(sizeof(BSTNode));
    if (p == NULL) {
        printf("  [错误] 内存分配失败\n");
        return NULL;
    }
    p->data = v;
    p->lchild = NULL;
    p->rchild = NULL;
    return p;
}

void FreeBST(BSTNode *T)
{
    if (T == NULL) {
        return;
    }
    FreeBST(T->lchild);
    FreeBST(T->rchild);
    free(T);
}

/* ============================================================
 * 一、插入
 * ============================================================ */

/*
 * Insert —— 向 BST 插入一个值（递归版）
 * 参数：T 当前子树根（传指针的指针，因为可能要修改根）
 *       v 要插入的值
 * 返回：1 成功，0 失败（内存不足）
 *
 * 【为什么参数是 BSTNode **？】
 * 因为如果树是空的（T == NULL），我们要把新结点"变成根"，
 * 这就修改了调用者的根指针。必须用二级指针才能改到外面。
 *
 * 【算法】
 *   ① 若 *T == NULL：说明找到空位了，就在这里造结点
 *   ② 若 v < (*T)->data：往左子树插
 *   ③ 若 v > (*T)->data：往右子树插
 *   ④ 若 v == (*T)->data：已存在，不插入（本实现不允许重复）
 *
 * 【为什么插入的位置是唯一的？】
 * 因为每次比较都只能往一个方向走，走的路径是唯一的，
 * 最后到达的空位也是唯一的。所以 BST 的插入不需要"选择"。
 * 这也说明：给定插入顺序，BST 的形状就唯一确定了。
 *
 * 【注意】插入顺序不同，树的形状会完全不同！
 *   插入 5,3,8,1,4 → 得到一棵比较平衡的树
 *   插入 1,3,4,5,8 → 得到一条向右的斜链（退化成链表，查找变 O(n)）
 * 这就是"为什么需要平衡二叉树（AVL、红黑树）"。
 */
int Insert(BSTNode **T, int v)
{
    /* ① 找到空位，造结点 */
    if (*T == NULL) {
        BSTNode *p = NewNode(v);
        if (p == NULL) {
            return 0;
        }
        *T = p;
        return 1;
    }

    /* ④ 已存在，不插入 */
    if (v == (*T)->data) {
        return 1;
    }

    /* ② ③ 往左或往右 */
    if (v < (*T)->data) {
        return Insert(&((*T)->lchild), v);
    } else {
        return Insert(&((*T)->rchild), v);
    }
}

/*
 * InsertIter —— 插入的非递归版
 * 参数：T（二级指针）、v
 * 返回：1 成功，0 失败
 *
 * 【思路】先用 p 一路走到空位，同时用 parent 记住"从哪来的"，
 * 最后把新结点挂到 parent 的左边或右边。
 *
 * 【为什么要记住 parent？】
 * 因为走到 NULL 的时候，你只知道自己走到了空位，
 * 但不知道这个空位是"谁的左孩子"还是"谁的右孩子"。
 * 必须留着上一步的结点才能挂上去。
 */
int InsertIter(BSTNode **T, int v)
{
    BSTNode *parent = NULL;
    BSTNode *p = *T;

    /* 走到底 */
    while (p != NULL) {
        if (v == p->data) {
            return 1;                /* 已存在 */
        }
        parent = p;
        p = (v < p->data) ? p->lchild : p->rchild;
    }

    /* 造结点 */
    BSTNode *s = NewNode(v);
    if (s == NULL) {
        return 0;
    }

    /* 挂上去 */
    if (parent == NULL) {
        *T = s;                      /* 原来树是空的，新结点就是根 */
    } else if (v < parent->data) {
        parent->lchild = s;
    } else {
        parent->rchild = s;
    }

    return 1;
}

/* ============================================================
 * 二、查找
 * ============================================================ */

/*
 * Search —— 查找值为 v 的结点
 * 参数：T、v、比较次数计数器 cmp（用来演示查找效率）
 * 返回：找到返回结点指针；找不到返回 NULL
 *
 * 【算法】从根开始，比根小就往左，比根大就往右，相等就找到。
 * 每一步排除掉一半（理想情况下），所以平均 O(log n)。
 *
 * 【最坏情况 O(n)】树退化成一条链时，每次只排除一个结点。
 */
BSTNode *Search(BSTNode *T, int v, int *cmp)
{
    BSTNode *p = T;

    while (p != NULL) {
        (*cmp)++;                    /* 记一次比较 */
        if (v == p->data) {
            return p;
        } else if (v < p->data) {
            p = p->lchild;
        } else {
            p = p->rchild;
        }
    }

    return NULL;
}

/*
 * MinNode —— 找最小结点
 * 参数：T
 * 返回：最小结点指针
 *
 * 【结论】BST 的最小值一定在最【左】下角。
 * 因为"左子树都比根小"，一直往左走到底就是最小值。
 *
 * 【用途】删除有两个孩子的结点时，要用"右子树的最小值"来顶替。
 */
BSTNode *MinNode(BSTNode *T)
{
    if (T == NULL) {
        return NULL;
    }
    while (T->lchild != NULL) {
        T = T->lchild;
    }
    return T;
}

/*
 * MaxNode —— 找最大结点（一直往右走）
 */
BSTNode *MaxNode(BSTNode *T)
{
    if (T == NULL) {
        return NULL;
    }
    while (T->rchild != NULL) {
        T = T->rchild;
    }
    return T;
}

/* ============================================================
 * 三、删除（最难的 part）
 * ============================================================ */

/*
 * Delete —— 删除值为 v 的结点
 * 参数：T（二级指针）、v
 * 返回：1 删除成功，0 没找到 / 失败
 *
 * 【三种情况（必须分清楚）】
 *
 * 情况 ①：被删结点是【叶子】（没有孩子）
 *   → 直接删掉，让父亲的指针变成 NULL。
 *
 *        10              10
 *       /  \    删 5    /  \
 *      5    15   --->      15
 *
 * 情况 ②：被删结点只有【一个孩子】
 *   → 用这个孩子【顶替】它的位置（子承父业）。
 *
 *        10              10
 *       /  \    删 5    /  \
 *      5    15   --->  3    15
 *     /
 *    3
 *
 * 情况 ③：被删结点有【两个孩子】（最麻烦）
 *   → 找它【右子树的最小值】（中序后继）来顶替它的值，
 *     然后把这个后继结点删掉（后继结点一定没有左孩子，转成情况 ①②）。
 *
 *        10              12
 *       /  \    删 10   /  \
 *      5    15   --->  5    15
 *          /               /
 *         12              13
 *           \
 *            13
 *
 *   【为什么用"右子树最小值"？】
 *   因为要保证删除后仍然满足 BST 性质：
 *   - 顶替的值必须【大于左子树所有结点】→ 右子树的最小值满足
 *   - 顶替的值必须【小于右子树其余结点】→ 右子树的最小值满足
 *   用"左子树的最大值"也可以，效果一样。
 *
 * 【实现技巧】情况 ③ 不需要真的"搬动结点"，
 * 只要把后继的值【复制】到当前结点，然后递归删除后继即可。
 * 这样代码最简洁，也是教材的标准写法。
 */
int Delete(BSTNode **T, int v)
{
    if (*T == NULL) {
        return 0;                    /* 没找到 */
    }

    if (v < (*T)->data) {
        return Delete(&((*T)->lchild), v);
    } else if (v > (*T)->data) {
        return Delete(&((*T)->rchild), v);
    } else {
        /* 找到了，开始分情况 */

        BSTNode *tmp = *T;

        /* 情况 ① + ②：最多只有一个孩子 */
        if ((*T)->lchild == NULL) {
            *T = (*T)->rchild;       /* 右孩子顶替（右孩子为 NULL 时就是删叶子） */
            free(tmp);
            return 1;
        } else if ((*T)->rchild == NULL) {
            *T = (*T)->lchild;       /* 左孩子顶替 */
            free(tmp);
            return 1;
        }

        /* 情况 ③：两个孩子都有 */
        /* 找右子树的最小结点 */
        BSTNode *successor = MinNode((*T)->rchild);

        /* 把后继的值复制过来 */
        (*T)->data = successor->data;

        /* 在右子树里删掉那个后继结点 */
        return Delete(&((*T)->rchild), successor->data);
    }
}

/* ============================================================
 * 四、验证
 * ============================================================ */

/*
 * InOrder —— 中序遍历，输出应该是【递增】的
 */
void InOrder(BSTNode *T)
{
    if (T == NULL) {
        return;
    }
    InOrder(T->lchild);
    printf("%d ", T->data);
    InOrder(T->rchild);
}

/*
 * IsBSTUtil —— 判断是不是 BST 的辅助函数（用上下界的方法）
 * 参数：T、low 允许的最小值、high 允许的最大值
 * 返回：1 是，0 不是
 *
 * 【为什么不能只比较"父子"？】
 * 因为 BST 要求"整棵左子树都小于根"，而不是"左孩子小于根"。
 * 反例见本文件开头的 10-5-15-3-12 那棵树。
 *
 * 【正确做法：传上下界】
 * 对每个结点，它的值必须落在 (low, high) 这个开区间里。
 *   - 往左走时，上界收紧为当前结点的值（左子树全部 < 当前值）
 *   - 往右走时，下界收紧为当前结点的值（右子树全部 > 当前值）
 *
 * 用 long 是为了避免 INT_MIN/INT_MAX 本身的边界问题。
 */
int IsBSTUtil(BSTNode *T, long long low, long long high)
{
    if (T == NULL) {
        return 1;
    }

    if ((long long)T->data <= low || (long long)T->data >= high) {
        return 0;
    }

    return IsBSTUtil(T->lchild, low, (long long)T->data)
        && IsBSTUtil(T->rchild, (long long)T->data, high);
}

int IsBST(BSTNode *T)
{
    return IsBSTUtil(T, (long long)INT_MIN - 1LL, (long long)INT_MAX + 1LL);
}

void PrintBSTShape(BSTNode *T, int depth)
{
    if (T == NULL) {
        return;
    }
    PrintBSTShape(T->rchild, depth + 1);
    for (int k = 0; k < depth; k++) {
        printf("    ");
    }
    printf("%d\n", T->data);
    PrintBSTShape(T->lchild, depth + 1);
}

/* ============================================================
 * 五、测试
 * ============================================================ */
int main(void)
{
    printf("========== 二叉排序树（BST）==========\n\n");

    BSTNode *root = NULL;

    /* ---------- 1. 插入 ---------- */
    int vals[] = {50, 30, 70, 20, 40, 60, 80, 35, 45, 65};
    int n = (int)(sizeof(vals) / sizeof(vals[0]));

    printf("【1】依次插入：");
    for (int i = 0; i < n; i++) {
        printf("%d ", vals[i]);
    }
    printf("\n\n");

    for (int i = 0; i < n; i++) {
        if (!Insert(&root, vals[i])) {
            printf("插入 %d 失败\n", vals[i]);
        }
    }

    printf("    树形：\n");
    PrintBSTShape(root, 1);
    printf("\n");

    /* ---------- 2. 中序验证 ---------- */
    printf("【2】中序遍历（应该是递增序列）\n");
    printf("    ");
    InOrder(root);
    printf("\n");
    printf("    是 BST 吗？%s\n\n", IsBST(root) ? "是 √" : "不是 ×");

    /* ---------- 3. 查找 ---------- */
    printf("【3】查找（顺便统计比较次数）\n");
    int targets[] = {45, 100, 20, 80, 55};
    for (int i = 0; i < 5; i++) {
        int cmp = 0;
        BSTNode *p = Search(root, targets[i], &cmp);
        if (p != NULL) {
            printf("    找 %-3d → 找到了，比较了 %d 次\n", targets[i], cmp);
        } else {
            printf("    找 %-3d → 没找到，比较了 %d 次\n", targets[i], cmp);
        }
    }
    printf("    （比较次数 ≈ 树高，这棵树高 4，所以最多比 4 次）\n\n");

    /* ---------- 4. 最大最小 ---------- */
    printf("【4】最小值和最大值\n");
    BSTNode *mn = MinNode(root);
    BSTNode *mx = MaxNode(root);
    if (mn && mx) {
        printf("    最小值 = %d（最左下角）\n", mn->data);
        printf("    最大值 = %d（最右下角）\n\n", mx->data);
    }

    /* ---------- 5. 删除的三种情况 ---------- */
    printf("【5】删除（三种情况分别演示）\n");

    printf("    情况① 删叶子 20：\n");
    Delete(&root, 20);
    printf("      中序：");
    InOrder(root);
    printf("\n\n");

    printf("    情况② 删只有一个孩子的 30（它现在只剩右孩子 40 那一支）：\n");
    Delete(&root, 30);
    printf("      中序：");
    InOrder(root);
    printf("\n      树形：\n");
    PrintBSTShape(root, 2);
    printf("\n");

    printf("    情况③ 删有两个孩子的 50（根，用右子树最小值 60 顶替）：\n");
    Delete(&root, 50);
    printf("      中序：");
    InOrder(root);
    printf("\n      树形：\n");
    PrintBSTShape(root, 2);
    printf("\n");

    printf("    删不存在的 999：%s\n\n", Delete(&root, 999) ? "删了？不可能" : "正确返回失败");

    printf("    仍然是 BST 吗？%s\n\n", IsBST(root) ? "是 √" : "不是 ×");

    /* ---------- 6. 退化成链表 ---------- */
    printf("【6】反例：插入顺序不当会让 BST 退化成链表\n");
    BSTNode *bad = NULL;
    int sorted[] = {10, 20, 30, 40, 50};
    for (int i = 0; i < 5; i++) {
        InsertIter(&bad, sorted[i]);
    }
    printf("    按 10 20 30 40 50 的顺序插入：\n");
    PrintBSTShape(bad, 2);
    printf("    这棵『树』其实是一条向右的链，高度 = 5，查找变成 O(n)\n");
    printf("    这就是为什么需要 AVL 树、红黑树这些『平衡』结构\n\n");

    /* ---------- 7. 结论 ---------- */
    printf("【7】BST 必记结论\n");
    printf("  ① 中序遍历 = 递增序列（判断 BST 的最快方法之一）\n");
    printf("  ② 查找/插入/删除的平均时间 O(log n)，最坏 O(n)\n");
    printf("  ③ 删除有两个孩子的结点：用右子树最小值（中序后继）顶替\n");
    printf("  ④ BST 的形状取决于插入顺序，不一定平衡\n");
    printf("  ⑤ BST 不是堆！BST 管『左右大小』，堆管『父子大小』\n\n");

    FreeBST(root);
    FreeBST(bad);
    printf("全部释放。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
