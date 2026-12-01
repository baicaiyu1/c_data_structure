/*
 * ============================================================
 * 05_bst.c —— 二叉排序树（BST）：插入、查找、删除、ASL
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 二叉排序树（Binary Sort Tree），又叫二叉查找树（BST）。
 * 它给二叉树加了一条铁律：
 *
 *     左子树所有结点的值 < 根结点的值 < 右子树所有结点的值
 *
 * 并且这条规则对【每一棵子树】都成立（递归定义）。
 *
 * 【生活比喻】
 * 查字典。字典中间是 m 开头的字：
 *   - 要找 b 开头的，往左半边翻；
 *   - 要找 x 开头的，往右半边翻。
 * 每翻一次就排除一半，这就是 BST 查找。
 * 但前提是字典真的按顺序排好了——如果字典被打乱了，
 * 你翻到 m 也不知道该往哪边走，BST 就退化了。
 *
 * 【三个核心结论（选择题常考）】
 *   ① BST 的【中序遍历】序列一定是一个递增有序序列。
 *   ② 对同一个关键字集合，插入顺序不同，建出的 BST 形状不同，
 *      查找效率也不同（ASL 可能从 O(log n) 退化到 O(n)）。
 *   ③ 按【有序序列】插入会退化成一棵单支树（链表），
 *      此时查找、插入、删除都变成 O(n)。
 *
 * 【删除的三种情况（大题常考）】
 *   情况 1：被删结点是叶子 —— 直接删，把父结点对应指针置空。
 *   情况 2：被删结点只有一个孩子 —— 用这个孩子顶替它的位置。
 *   情况 3：被删结点有两个孩子 —— 用它的【中序前驱】或
 *           【中序后继】的值覆盖它，然后删除那个前驱/后继。
 *           本文件用"右子树的最小结点"（也就是中序后继）。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 05_bst.c -o 05_bst.exe
 *   ./05_bst.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

/* BST 结点 */
typedef struct BSTNode {
    int key;                        /* 关键字 */
    struct BSTNode *lchild;         /* 左孩子：都比 key 小 */
    struct BSTNode *rchild;         /* 右孩子：都比 key 大 */
} BSTNode, *BSTree;

/* ============================================================
 * 一、创建结点
 * ============================================================
 * malloc 之后必须检查 NULL；新结点一定是叶子，左右孩子置空。
 */
BSTNode *NewNode(int key)
{
    BSTNode *p = (BSTNode *)malloc(sizeof(BSTNode));
    if (p == NULL) {
        printf("内存分配失败\n");
        exit(1);
    }
    p->key = key;
    p->lchild = NULL;
    p->rchild = NULL;
    return p;
}

/* ============================================================
 * 二、插入
 * ============================================================
 *
 * 函数：BST_Insert
 * 参数：T   —— 指向"树根指针"的指针（二级指针）
 *       key —— 要插入的值
 * 返回：1 插入成功，0 已存在（本实现不允许重复关键字）
 *
 * 【为什么用二级指针 BSTree *T？】
 * 当树为空时，我们要把 T 本身改成新结点。C 语言里
 * 想修改调用者的指针变量，必须传它的地址，也就是二级指针。
 * 如果只传 BSTree T（一级指针），函数里 T = NewNode(...) 
 * 只改了副本，外面的根指针仍然是 NULL。
 *
 * 【递归思路】
 *   空树 → 新结点就是根；
 *   key 比根小 → 插到左子树；
 *   key 比根大 → 插到右子树；
 *   key 相等 → 不插（或者按题目要求计数）。
 */
int BST_Insert(BSTree *T, int key)
{
    if (*T == NULL) {
        *T = NewNode(key);
        return 1;
    }

    if (key < (*T)->key) {
        return BST_Insert(&(*T)->lchild, key);
    } else if (key > (*T)->key) {
        return BST_Insert(&(*T)->rchild, key);
    }

    return 0;       /* 相等：重复关键字，不插入 */
}

/* ============================================================
 * 三、查找
 * ============================================================
 *
 * 参数：T、key、cmp（带回比较次数）
 * 返回：找到返回结点指针，找不到返回 NULL
 *
 * 【非递归写法】从根开始一路向下：
 *   比当前结点小就往左，大就往右，相等就返回。
 *   走到 NULL 说明没有。
 *
 * 比较次数 = 这个结点在树上的层数；
 * 找不到时 = 从根走到空指针经过的结点数（不超过树高）。
 */
BSTNode *BST_Search(BSTree T, int key, int *cmp)
{
    *cmp = 0;

    while (T != NULL) {
        (*cmp)++;
        if (key == T->key) {
            return T;
        } else if (key < T->key) {
            T = T->lchild;
        } else {
            T = T->rchild;
        }
    }

    return NULL;
}

/* ============================================================
 * 四、删除（重点、难点）
 * ============================================================
 *
 * 函数：BST_Delete
 * 参数：T、key
 * 返回：1 删除成功，0 没找到
 *
 * 【实现方式是递归返回"新子树根"】
 * 这样写不用显式维护父指针，代码最简洁：
 *   t->lchild = BST_Delete(t->lchild, key);
 * 递归返回后，孩子指针自动被修正。
 *
 * 【三种情况逐个看】
 *   ① 左右都空：直接 free，返回 NULL 给父结点。
 *   ② 只有一边：把非空的那个孩子返回给父结点（顶替自己）。
 *   ③ 两边都有：找右子树最小结点 s（中序后继），
 *      把 s->key 抄到当前结点，再去右子树里删掉 s。
 *      注意：s 一定没有左孩子，所以删 s 会落到情况 ① 或 ②，
 *      不会无限递归。
 */
BSTNode *BST_Delete(BSTNode *t, int key)
{
    BSTNode *s;

    if (t == NULL) {
        return NULL;                /* 没找到 */
    }

    if (key < t->key) {
        t->lchild = BST_Delete(t->lchild, key);
    } else if (key > t->key) {
        t->rchild = BST_Delete(t->rchild, key);
    } else {
        /* 找到了，t 就是要删的结点 */
        if (t->lchild == NULL && t->rchild == NULL) {
            /* 情况 1：叶子 */
            free(t);
            return NULL;
        }
        if (t->lchild == NULL) {
            /* 情况 2a：只有右孩子 */
            s = t->rchild;
            free(t);
            return s;
        }
        if (t->rchild == NULL) {
            /* 情况 2b：只有左孩子 */
            s = t->lchild;
            free(t);
            return s;
        }

        /* 情况 3：两个孩子都有，找右子树最小结点（中序后继） */
        s = t->rchild;
        while (s->lchild != NULL) {
            s = s->lchild;
        }
        t->key = s->key;                        /* 值覆盖 */
        t->rchild = BST_Delete(t->rchild, s->key);  /* 删掉后继结点 */
    }

    return t;
}

/* ============================================================
 * 五、遍历与打印
 * ============================================================ */

/* 中序遍历：BST 的中序序列一定递增，这是检验 BST 是否正确的神器 */
void InOrder(BSTree T)
{
    if (T == NULL) {
        return;
    }
    InOrder(T->lchild);
    printf("%d ", T->key);
    InOrder(T->rchild);
}

/* 逆时针旋转 90 度打印二叉树：先右、再自己、再左 */
void PrintTree(BSTree T, int depth)
{
    int i;

    if (T == NULL) {
        return;
    }

    PrintTree(T->rchild, depth + 1);

    for (i = 0; i < depth; i++) {
        printf("    ");
    }
    printf("%d\n", T->key);

    PrintTree(T->lchild, depth + 1);
}

/* 释放整棵树：后序，先释放孩子再释放自己 */
void FreeTree(BSTree T)
{
    if (T == NULL) {
        return;
    }
    FreeTree(T->lchild);
    FreeTree(T->rchild);
    free(T);
}

/*
 * 统计 ASL(成功)
 * 参数：T、depth（当前层数，根为 1）、sum（累加层数）、n（结点数）
 * 原理：查找每个结点所需的比较次数 = 它的层数，
 *       把所有结点的层数加起来除以结点数，就是 ASL。
 */
void CalcASL(BSTree T, int depth, int *sum, int *n)
{
    if (T == NULL) {
        return;
    }
    *sum += depth;
    (*n)++;
    CalcASL(T->lchild, depth + 1, sum, n);
    CalcASL(T->rchild, depth + 1, sum, n);
}

/* 求树高：空树 0，叶子 1 */
int TreeHeight(BSTree T)
{
    int lh, rh;

    if (T == NULL) {
        return 0;
    }
    lh = TreeHeight(T->lchild);
    rh = TreeHeight(T->rchild);
    return (lh > rh ? lh : rh) + 1;
}

/* ============================================================
 * 六、主函数
 * ============================================================ */
int main(void)
{
    BSTree T = NULL;
    int a[] = {45, 24, 53, 12, 37, 93, 48, 30, 41, 60};
    int n = (int)(sizeof(a) / sizeof(a[0]));
    int i, cmp, sum, cnt;
    BSTNode *p;

    printf("========== 二叉排序树 BST 演示 ==========\n\n");

    /* ---------- 1. 建树 ---------- */
    printf("【1】依次插入：");
    for (i = 0; i < n; i++) {
        printf("%d ", a[i]);
        BST_Insert(&T, a[i]);
    }
    printf("\n\n  建出的 BST（逆时针旋转 90 度，根在最左）：\n\n");
    PrintTree(T, 0);
    printf("\n  中序遍历（一定是递增的）：");
    InOrder(T);
    printf("\n\n");

    /* ---------- 2. 查找 ---------- */
    printf("【2】查找\n");
    int keys[] = {37, 45, 93, 100, 1};
    for (i = 0; i < 5; i++) {
        p = BST_Search(T, keys[i], &cmp);
        if (p != NULL) {
            printf("  查 %3d：找到，比较 %d 次\n", keys[i], cmp);
        } else {
            printf("  查 %3d：未找到，比较 %d 次\n", keys[i], cmp);
        }
    }
    printf("\n");

    /* ---------- 3. ASL 与树高 ---------- */
    sum = 0;
    cnt = 0;
    CalcASL(T, 1, &sum, &cnt);
    printf("【3】ASL 与树高\n");
    printf("  结点数 n = %d，所有结点层数之和 = %d\n", cnt, sum);
    printf("  ASL(成功) = %d / %d = %.2f\n", sum, cnt, (double)sum / cnt);
    printf("  树高 = %d，理论最好情况约为 log2(n+1) = log2(11) ≈ 3.46\n",
           TreeHeight(T));
    printf("  实际树高 %d，说明这棵树的形状还不错，但没有 AVL 那么严格。\n\n",
           TreeHeight(T));

    /* ---------- 4. 删除 ---------- */
    printf("【4】删除演示\n");
    printf("  4.1 删除叶子 30（情况 1：直接删）\n");
    BST_Delete(T, 30);
    PrintTree(T, 0);
    printf("  中序：");
    InOrder(T);
    printf("\n\n");

    printf("  4.2 删除只有一个孩子的 93（情况 2：孩子顶替）\n");
    BST_Delete(T, 93);
    PrintTree(T, 0);
    printf("  中序：");
    InOrder(T);
    printf("\n\n");

    printf("  4.3 删除有两个孩子的 24（情况 3：中序后继 37 顶替）\n");
    BST_Delete(T, 24);
    PrintTree(T, 0);
    printf("  中序：");
    InOrder(T);
    printf("\n\n");

    printf("  4.4 删除根 45（情况 3：中序后继 48 顶替）\n");
    BST_Delete(T, 45);
    PrintTree(T, 0);
    printf("  中序：");
    InOrder(T);
    printf("\n\n");

    printf("  4.5 删除不存在的 999\n");
    p = BST_Search(T, 999, &cmp);
    printf("  删除前先查找：%s，比较 %d 次\n",
           p == NULL ? "不存在" : "存在", cmp);
    BST_Delete(T, 999);
    printf("  删除不存在的值不会改变树的结构（递归走到 NULL 就返回）。\n\n");

    FreeTree(T);
    T = NULL;

    /* ---------- 5. 退化演示 ---------- */
    printf("【5】退化演示：按有序序列 10 20 30 40 50 插入\n");
    T = NULL;
    for (i = 10; i <= 50; i += 10) {
        BST_Insert(&T, i);
    }
    PrintTree(T, 0);
    printf("  树高 = %d（n = 5，已经退化成一条链）\n", TreeHeight(T));
    printf("  此时查找 50 要比较 5 次，ASL = (1+2+3+4+5)/5 = 3，\n");
    printf("  和顺序查找一模一样——这就是 BST 最大的隐患，\n");
    printf("  也是下一节 AVL 树要解决的问题。\n\n");

    FreeTree(T);
    T = NULL;
    printf("所有结点已释放。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
