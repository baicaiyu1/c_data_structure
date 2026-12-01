/*
 * ============================================================
 * 06_avl.c —— 平衡二叉树 AVL：插入、四种旋转、平衡因子维护
 * ============================================================
 *
 * 【这个文件在学什么？】
 * AVL 树是最早发明的自平衡二叉排序树（1962 年，Adelson-Velsky
 * 和 Landis 两个人）。它在 BST 的基础上加了一条"身材管理"规则：
 *
 *     任意结点的【平衡因子 BF】只能是 -1、0、1。
 *
 *   平衡因子 BF = 左子树高度 - 右子树高度
 *
 * 一旦插入导致某个结点的 |BF| = 2，就必须立刻旋转，
 * 把树"掰正"。这样树高永远维持在 O(log n)，
 * 查找、插入、删除都稳稳定在 O(log n)。
 *
 * 【生活比喻】
 * BST 像一根晾衣杆，你总往一头挂衣服，杆子就会歪倒（退化成链表）。
 * AVL 树像一个走钢丝的人，手里拿着一根平衡杆，
 * 一旦发现左边重了就往右倾一点，右边重了就往左倾一点，
 * 始终保持平衡。
 *
 * 【四种失衡与四种旋转（必须背下来）】
 *
 *   失衡类型   插入位置          处理办法
 *   --------   --------------    --------------------------
 *   LL         左孩子的左子树    右旋一次（RotateRight）
 *   RR         右孩子的右子树    左旋一次（RotateLeft）
 *   LR         左孩子的右子树    先对左孩子左旋，再对自己右旋
 *   RL         右孩子的左子树    先对右孩子右旋，再对自己左旋
 *
 * 【记忆口诀】
 * "哪边高，就往反方向转；折线型的先转成直线型，再转。"
 *
 * 【关键公式：AVL 最小结点数】
 *   设高度为 h 的 AVL 树最少需要 N(h) 个结点，则：
 *       N(0) = 0, N(1) = 1, N(2) = 2
 *       N(h) = N(h-1) + N(h-2) + 1
 *   这个数列是 1, 2, 4, 7, 12, 20, 33, ...
 *   它说明：同样结点数下 AVL 树不会太高，h = O(log n)。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 06_avl.c -o 06_avl.exe
 *   ./06_avl.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

/* AVL 结点：比 BST 多存一个 height（以自己为根的子树高度） */
typedef struct AVLNode {
    int key;
    int height;                     /* 叶子高度为 1，空树高度为 0 */
    struct AVLNode *lchild;
    struct AVLNode *rchild;
} AVLNode, *AVLTree;

/* ============================================================
 * 一、基础工具
 * ============================================================ */

/* 求高度：空树返回 0，这样写能省掉大量 NULL 判断 */
int Height(AVLNode *t)
{
    return (t == NULL) ? 0 : t->height;
}

int MaxInt(int a, int b)
{
    return (a > b) ? a : b;
}

/* 更新结点高度：左右孩子高度的较大值 + 1 */
void UpdateHeight(AVLNode *t)
{
    if (t != NULL) {
        t->height = MaxInt(Height(t->lchild), Height(t->rchild)) + 1;
    }
}

/* 平衡因子 = 左高 - 右高 */
int BalanceFactor(AVLNode *t)
{
    return (t == NULL) ? 0 : Height(t->lchild) - Height(t->rchild);
}

AVLNode *NewNode(int key)
{
    AVLNode *p = (AVLNode *)malloc(sizeof(AVLNode));
    if (p == NULL) {
        printf("内存分配失败\n");
        exit(1);
    }
    p->key = key;
    p->height = 1;
    p->lchild = NULL;
    p->rchild = NULL;
    return p;
}

/* ============================================================
 * 二、四种旋转
 * ============================================================
 *
 * 【旋转的本质】
 * 旋转不改变中序遍历的顺序（BST 性质保住了），
 * 只是把父子关系重新排列，让高的那一侧"降下来"。
 *
 * 下面每个函数都画了示意图，箭头表示指针指向。
 */

/* ---------- 2.1 右旋（处理 LL）----------
 *
 *        y                x
 *       / \              / \
 *      x   C    --->    A   y
 *     / \                  / \
 *    A   B                B   C
 *
 * 调用条件：BF(y) = 2，且 key 插在 y 的左孩子的左子树（LL）。
 * 步骤：① x 的右子树 B 过继给 y 当左子树；
 *       ② y 变成 x 的右孩子；
 *       ③ 先更新 y 的高度，再更新 x 的高度（顺序不能反！）。
 */
AVLNode *RotateRight(AVLNode *y)
{
    AVLNode *x = y->lchild;

    y->lchild = x->rchild;      /* ① B 过继给 y */
    x->rchild = y;              /* ② y 挂到 x 右边 */

    UpdateHeight(y);            /* ③ 先更新下面的 y */
    UpdateHeight(x);            /*    再更新上面的 x */
    return x;                   /* x 成为这棵子树的新根 */
}

/* ---------- 2.2 左旋（处理 RR）----------
 *
 *      x                  y
 *     / \                / \
 *    A   y      --->    x   C
 *       / \            / \
 *      B   C          A   B
 *
 * 调用条件：BF(x) = -2，且 key 插在 x 的右孩子的右子树（RR）。
 * 与右旋完全对称。
 */
AVLNode *RotateLeft(AVLNode *x)
{
    AVLNode *y = x->rchild;

    x->rchild = y->lchild;      /* ① B 过继给 x */
    y->lchild = x;              /* ② x 挂到 y 左边 */

    UpdateHeight(x);            /* ③ 先更新下面的 x */
    UpdateHeight(y);            /*    再更新上面的 y */
    return y;
}

/* ---------- 2.3 先左后右（处理 LR）----------
 *
 * 失衡形态（折线）：
 *        z (BF=2)              z                 x
 *       / \                   / \               / \
 *      y   D                 x   D             y   z
 *     / \         左旋 y     / \      右旋 z   / \ / \
 *    A   x        ----->    y   C    ----->   A  B C  D
 *       / \                / \
 *      B   C              A   B
 *
 * 注意：先对【左孩子 y】左旋，把它变成 LL 型；再对 z 右旋。
 * 顺序绝不能反，反了就白转。
 */
AVLNode *RotateLR(AVLNode *z)
{
    z->lchild = RotateLeft(z->lchild);   /* 第一步：折线变直线（LL） */
    return RotateRight(z);               /* 第二步：按 LL 处理 */
}

/* ---------- 2.4 先右后左（处理 RL）----------
 * 与 LR 完全对称：
 *        z                 z                    x
 *       / \               / \                  / \
 *      A   y    右旋 y    A   x      左旋 z    z   y
 *         / \   ----->       / \     ----->   / \ / \
 *        x   D              B   y            A  B C  D
 *       / \                    / \
 *      B   C                  C   D
 */
AVLNode *RotateRL(AVLNode *z)
{
    z->rchild = RotateRight(z->rchild);  /* 第一步：折线变直线（RR） */
    return RotateLeft(z);                /* 第二步：按 RR 处理 */
}

/* ============================================================
 * 三、插入
 * ============================================================
 *
 * 函数：AVL_Insert
 * 参数：t —— 子树根；key —— 待插入值
 * 返回：插入并调整后的新子树根
 *
 * 【四步走】
 *   ① 按 BST 规则递归插入；
 *   ② 回溯时更新当前结点高度；
 *   ③ 算当前结点的平衡因子；
 *   ④ 如果 |BF| > 1，判断是 LL / RR / LR / RL，做对应旋转。
 *
 * 【怎么判断 LL 还是 LR？】
 *   BF(t) > 1 说明左边高，问题出在左子树：
 *       若 key < t->lchild->key，说明插在左孩子的左边 → LL；
 *       否则插在左孩子的右边 → LR。
 *   右边高完全对称。
 *
 * 【为什么只用看 key 和孩子的 key 比大小？】
 * 因为插入发生在递归回溯的路上，key 一定落在
 * "刚刚变高的那棵子树"里，比较一次就能确定形态。
 */
AVLNode *AVL_Insert(AVLNode *t, int key)
{
    if (t == NULL) {
        return NewNode(key);
    }

    if (key < t->key) {
        t->lchild = AVL_Insert(t->lchild, key);
    } else if (key > t->key) {
        t->rchild = AVL_Insert(t->rchild, key);
    } else {
        return t;               /* 重复关键字，不插入 */
    }

    UpdateHeight(t);

    int bf = BalanceFactor(t);

    /* LL：左左，右旋一次 */
    if (bf > 1 && key < t->lchild->key) {
        printf("      [调整] 结点 %d 失衡 BF=%d，LL 型 → 右旋\n", t->key, bf);
        return RotateRight(t);
    }

    /* RR：右右，左旋一次 */
    if (bf < -1 && key > t->rchild->key) {
        printf("      [调整] 结点 %d 失衡 BF=%d，RR 型 → 左旋\n", t->key, bf);
        return RotateLeft(t);
    }

    /* LR：左右，先左旋孩子再右旋自己 */
    if (bf > 1 && key > t->lchild->key) {
        printf("      [调整] 结点 %d 失衡 BF=%d，LR 型 → 先左旋后右旋\n",
               t->key, bf);
        return RotateLR(t);
    }

    /* RL：右左，先右旋孩子再左旋自己 */
    if (bf < -1 && key < t->rchild->key) {
        printf("      [调整] 结点 %d 失衡 BF=%d，RL 型 → 先右旋后左旋\n",
               t->key, bf);
        return RotateRL(t);
    }

    return t;
}

/* ============================================================
 * 四、检查与打印
 * ============================================================ */

/*
 * CheckAVL：递归检查每个结点的 |BF| 是否 <= 1
 * 返回 1 表示整棵树合法，0 表示有结点失衡。
 * 这是验证我们旋转写对没写的"自动裁判"。
 */
int CheckAVL(AVLNode *t)
{
    if (t == NULL) {
        return 1;
    }
    if (BalanceFactor(t) > 1 || BalanceFactor(t) < -1) {
        printf("  [错误] 结点 %d 的 BF = %d，失衡！\n",
               t->key, BalanceFactor(t));
        return 0;
    }
    return CheckAVL(t->lchild) && CheckAVL(t->rchild);
}

/* 逆时针旋转 90 度打印，每个结点显示 key、height、BF */
void PrintTree(AVLNode *t, int depth)
{
    int i;

    if (t == NULL) {
        return;
    }

    PrintTree(t->rchild, depth + 1);

    for (i = 0; i < depth; i++) {
        printf("        ");
    }
    printf("%d(h=%d,bf=%+d)\n", t->key, t->height, BalanceFactor(t));

    PrintTree(t->lchild, depth + 1);
}

void InOrder(AVLNode *t)
{
    if (t == NULL) {
        return;
    }
    InOrder(t->lchild);
    printf("%d ", t->key);
    InOrder(t->rchild);
}

void FreeTree(AVLNode *t)
{
    if (t == NULL) {
        return;
    }
    FreeTree(t->lchild);
    FreeTree(t->rchild);
    free(t);
}

/* 统计 ASL(成功)：所有结点层数之和 / 结点数 */
void CalcASL(AVLNode *t, int depth, int *sum, int *n)
{
    if (t == NULL) {
        return;
    }
    *sum += depth;
    (*n)++;
    CalcASL(t->lchild, depth + 1, sum, n);
    CalcASL(t->rchild, depth + 1, sum, n);
}

/* ============================================================
 * 五、四种旋转的独立小实验
 * ============================================================
 * 每种情况单独建一棵小树，插入三个关键字，观察旋转前后的形状。
 */
void DemoRotation(const char *name, int x, int y, int z)
{
    AVLTree t = NULL;
    int seq[3];
    int i;

    if (name[0] == 'L' && name[1] == 'L') {
        seq[0] = z; seq[1] = y; seq[2] = x;      /* 30 20 10 */
    } else if (name[0] == 'R' && name[1] == 'R') {
        seq[0] = x; seq[1] = y; seq[2] = z;      /* 10 20 30 */
    } else if (name[0] == 'L' && name[1] == 'R') {
        seq[0] = z; seq[1] = x; seq[2] = y;      /* 30 10 20 */
    } else {
        seq[0] = x; seq[1] = z; seq[2] = y;      /* 10 30 20 */
    }

    printf("  %s 型：依次插入 %d、%d、%d\n", name, seq[0], seq[1], seq[2]);
    for (i = 0; i < 3; i++) {
        printf("    插入 %d：\n", seq[i]);
        t = AVL_Insert(t, seq[i]);
    }
    printf("    最终形状：\n");
    PrintTree(t, 2);
    printf("    检查：%s\n\n", CheckAVL(t) ? "所有结点平衡" : "存在失衡");
    FreeTree(t);
}

/* ============================================================
 * 六、主函数
 * ============================================================ */
int main(void)
{
    AVLTree T = NULL;
    int a[] = {50, 30, 70, 20, 40, 60, 80, 10, 25, 35, 45, 5};
    int n = (int)(sizeof(a) / sizeof(a[0]));
    int i, sum, cnt;

    printf("========== 平衡二叉树 AVL 演示 ==========\n\n");

    printf("【1】四种旋转的独立实验\n\n");
    DemoRotation("LL", 10, 20, 30);
    DemoRotation("RR", 10, 20, 30);
    DemoRotation("LR", 10, 20, 30);
    DemoRotation("RL", 10, 20, 30);

    /* ---------- 2. 连续插入并自动调整 ---------- */
    printf("【2】连续插入 12 个关键字，观察每次插入后的形状\n");
    printf("    插入序列：");
    for (i = 0; i < n; i++) {
        printf("%d ", a[i]);
    }
    printf("\n\n");

    for (i = 0; i < n; i++) {
        printf("  ---- 插入 %d ----\n", a[i]);
        T = AVL_Insert(T, a[i]);
        PrintTree(T, 2);
        printf("\n");
    }

    /* ---------- 3. 验证 ---------- */
    printf("【3】验证与统计\n");
    printf("  中序遍历：");
    InOrder(T);
    printf("\n");
    printf("  平衡性检查：%s\n", CheckAVL(T) ? "通过，所有 |BF| <= 1" : "失败");

    sum = 0;
    cnt = 0;
    CalcASL(T, 1, &sum, &cnt);
    printf("  结点数 = %d，树高 = %d\n", cnt, Height(T));
    printf("  ASL(成功) = %d / %d = %.2f\n", sum, cnt, (double)sum / cnt);
    printf("  对比：同样 12 个结点的满二叉树高度只有 4，\n");
    printf("        AVL 树高 %d，仍然满足 O(log n)。\n\n", Height(T));

    printf("【4】AVL 最小结点数递推\n");
    printf("  N(0)=0, N(1)=1, N(2)=2\n");
    {
        int N[7];
        N[0] = 0; N[1] = 1; N[2] = 2;
        printf("  N(3) = N(2)+N(1)+1 = %d\n", N[2] + N[1] + 1);
        N[3] = N[2] + N[1] + 1;
        for (i = 4; i <= 6; i++) {
            N[i] = N[i - 1] + N[i - 2] + 1;
            printf("  N(%d) = N(%d)+N(%d)+1 = %d\n", i, i - 1, i - 2, N[i]);
        }
        printf("  也就是说：想造一棵高度 6 的 AVL 树，至少要 33 个结点；\n");
        printf("  反过来，n 个结点的 AVL 树高度不超过约 1.44*log2(n)。\n\n");
    }

    FreeTree(T);
    T = NULL;
    printf("所有结点已释放。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
