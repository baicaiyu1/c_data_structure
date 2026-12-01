/*
 * ============================================================
 * 07_red_black_tree.c —— 红黑树：插入 + 变色 + 旋转修复
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 红黑树（Red-Black Tree）是 2027 年 408 大纲新增的内容，
 * 也是工程界（C++ STL 的 map/set、Java 的 TreeMap、Linux 内核）
 * 最常用的平衡二叉查找树。
 *
 * 它给每个结点染上红色或黑色，用【颜色】间接维护平衡。
 * 它不像 AVL 那样要求"左右子树高度差不超过 1"，
 * 而是要求"从根到每个叶子的黑结点个数一样多"。
 * 这个条件比 AVL 宽松，所以插入删除时旋转次数更少，
 * 工程上更受欢迎。
 *
 * 【红黑树的五条性质（必须一字不差背下来）】
 *   ① 每个结点非红即黑。
 *   ② 根结点是黑色。
 *   ③ 每个叶子结点（NIL，外部空结点）是黑色。
 *   ④ 红色结点的两个孩子必须是黑色（即不能有连续两个红结点）。
 *   ⑤ 从任一结点出发，到其所有后代叶子结点的路径上，
 *      黑结点个数相同（这个个数叫"黑高" black-height）。
 *
 * 【由性质推出的最重要结论】
 *   最长路径长度 <= 2 * 最短路径长度。
 *   因为红结点不能连续，最长路径是"红黑红黑……"，
 *   最短路径是全黑，而黑结点数相同，所以长度最多差一倍。
 *   于是 n 个结点的红黑树高度 h <= 2*log2(n+1)，
 *   查找、插入、删除都是 O(log n)。
 *
 * 【和 AVL 的区别（简答题常考）】
 *   - AVL 是"高度严格平衡"，BF ∈ {-1,0,1}，查找略快；
 *   - 红黑树是"黑高平衡"，允许局部高度差一倍，查找略慢一点点；
 *   - AVL 插入删除可能频繁旋转（O(log n) 次）；
 *   - 红黑树插入最多 2 次旋转，删除最多 3 次旋转，
 *     但可能需要 O(log n) 次变色。
 *   - 所以"读多写少"用 AVL，"读写都多"用红黑树。
 *
 * 【插入修复的三种情况】
 * 新结点一律染成【红色】（这样不会破坏性质 ⑤ 黑高，
 * 只会可能破坏性质 ④ 不能红红相连）。
 * 设新结点为 z，父结点为 p，祖父为 g，叔叔为 u：
 *
 *   情况 1：叔叔 u 是红色
 *           → p 和 u 变黑，g 变红，z 上移到 g，继续检查。
 *           （这是"变色"，不旋转）
 *   情况 2：叔叔 u 是黑色，且 z 是"内侧"孩子（折线型，LR/RL）
 *           → 对 p 旋转一次，把 z 转到外侧，变成情况 3。
 *   情况 3：叔叔 u 是黑色，且 z 是"外侧"孩子（直线型，LL/RR）
 *           → p 变黑，g 变红，对 g 旋转一次，结束。
 *
 * 【删除（本文件不实现，只讲思路）】
 * 删除比插入复杂得多，分四种情况：
 *   ① 被删结点是红色 → 直接删，不影响黑高；
 *   ② 被删结点是黑色且兄弟是红色 → 旋转 + 变色，转成后面情况；
 *   ③ 被删结点是黑色，兄弟是黑色，兄弟的孩子都是黑色
 *      → 兄弟变红，把"缺一个黑"的问题上移给父结点，继续向上修复；
 *   ④ 被删结点是黑色，兄弟是黑色，兄弟至少有一个红孩子
 *      → 通过旋转把红孩子"借"过来，补上缺失的黑高，结束。
 * 408 选择题会考"删除后怎么调整"，画图理解这四类即可。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 07_red_black_tree.c -o 07_red_black_tree.exe
 *   ./07_red_black_tree.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

/* 颜色枚举：RED = 0, BLACK = 1 */
typedef enum { RED, BLACK } Color;

/* 红黑树结点 */
typedef struct RBNode {
    int key;
    Color color;
    struct RBNode *left;
    struct RBNode *right;
    struct RBNode *parent;          /* 需要父指针，旋转和修复都要用 */
} RBNode;

/* 一棵红黑树：root 指向根，nil 是统一的黑色空叶子 */
typedef struct {
    RBNode *root;
    RBNode *nil;                    /* 所有叶子都指向它，避免到处判 NULL */
} RBTree;

/* ============================================================
 * 一、初始化与销毁
 * ============================================================ */

/*
 * RB_Init
 * 创建哨兵 nil，并把根指向 nil，表示空树。
 *
 * 【为什么要用 nil 哨兵，而不是 NULL？】
 * 红黑树修复时要频繁访问"叔叔结点"和"兄弟结点的孩子"，
 * 如果这些位置可能是 NULL，每一步都得判空，代码又长又容易错。
 * 用一个颜色为黑、左右指向自己的 nil 结点统一代替 NULL，
 * 就能把这些判断全省掉。这也是《算法导论》的标准写法。
 */
void RB_Init(RBTree *T)
{
    T->nil = (RBNode *)malloc(sizeof(RBNode));
    if (T->nil == NULL) {
        printf("内存分配失败\n");
        exit(1);
    }
    T->nil->key = 0;
    T->nil->color = BLACK;          /* 性质 ③：叶子是黑色 */
    T->nil->left = NULL;
    T->nil->right = NULL;
    T->nil->parent = NULL;
    T->root = T->nil;               /* 空树 */
}

/* 递归释放真实结点（不释放 nil） */
void RB_FreeNode(RBTree *T, RBNode *x)
{
    if (x == T->nil) {
        return;
    }
    RB_FreeNode(T, x->left);
    RB_FreeNode(T, x->right);
    free(x);
}

void RB_Free(RBTree *T)
{
    RB_FreeNode(T, T->root);
    free(T->nil);
    T->nil = NULL;
    T->root = NULL;
}

/* ============================================================
 * 二、左旋与右旋
 * ============================================================
 * 红黑树的旋转和 AVL 的旋转一模一样，唯一区别是：
 * 必须同时维护 parent 指针，否则修复时找不到父亲。
 */

/*
 * RotateLeft：对 x 左旋
 *
 *      x                y
 *     / \              / \
 *    A   y    --->    x   C
 *       / \          / \
 *      B   C        A   B
 *
 * 步骤：
 *   ① y = x->right；
 *   ② y 的左子树 B 过继给 x 当右子树；
 *   ③ y 顶替 x 的位置（改 y->parent 和 x 父结点的孩子指针）；
 *   ④ x 变成 y 的左孩子。
 */
void RotateLeft(RBTree *T, RBNode *x)
{
    RBNode *y = x->right;

    /* ① 过继 B */
    x->right = y->left;
    if (y->left != T->nil) {
        y->left->parent = x;
    }

    /* ② y 接上 x 的父亲 */
    y->parent = x->parent;

    if (x->parent == T->nil) {
        T->root = y;                    /* x 原来是根 */
    } else if (x == x->parent->left) {
        x->parent->left = y;
    } else {
        x->parent->right = y;
    }

    /* ③ x 挂到 y 左边 */
    y->left = x;
    x->parent = y;
}

/* RotateRight：与左旋完全对称 */
void RotateRight(RBTree *T, RBNode *x)
{
    RBNode *y = x->left;

    x->left = y->right;
    if (y->right != T->nil) {
        y->right->parent = x;
    }

    y->parent = x->parent;

    if (x->parent == T->nil) {
        T->root = y;
    } else if (x == x->parent->right) {
        x->parent->right = y;
    } else {
        x->parent->left = y;
    }

    y->right = x;
    x->parent = y;
}

/* ============================================================
 * 三、插入修复
 * ============================================================
 *
 * 参数：T、z（刚插入的红色结点）
 *
 * 【循环不变式】
 *   z 是红色，且 z 与 z->parent 可能形成"红红相连"。
 *   只要 z 的父结点是红色，就继续修。
 *
 * 【两种对称情况】
 *   z 的父亲是祖父的左孩子 → 叔叔在右边；
 *   z 的父亲是祖父的右孩子 → 叔叔在左边。
 *   代码完全镜像，考试写一边即可，另一边说"对称"。
 *
 * 【情况 1 为什么要 z = z->parent->parent？】
 * 因为 p 和 u 变黑、g 变红之后，g 这一层可能和它的父亲
 * 又形成红红相连，所以把 z 跳到 g，继续往上检查。
 * 这也说明修复是"自底向上"的，最多爬到根。
 */
void RB_InsertFixup(RBTree *T, RBNode *z)
{
    while (z->parent->color == RED) {
        if (z->parent == z->parent->parent->left) {
            /* ---------- 父亲是左孩子，叔叔在右边 ---------- */
            RBNode *y = z->parent->parent->right;

            if (y->color == RED) {
                /* 情况 1：叔叔红 → 变色，z 上移 */
                z->parent->color = BLACK;
                y->color = BLACK;
                z->parent->parent->color = RED;
                z = z->parent->parent;
            } else {
                if (z == z->parent->right) {
                    /* 情况 2：z 是内侧（右孩子）→ 左旋父亲，转成情况 3 */
                    z = z->parent;
                    RotateLeft(T, z);
                }
                /* 情况 3：z 是外侧（左孩子）→ 父亲变黑、祖父变红、右旋祖父 */
                z->parent->color = BLACK;
                z->parent->parent->color = RED;
                RotateRight(T, z->parent->parent);
            }
        } else {
            /* ---------- 父亲是右孩子，叔叔在左边（镜像） ---------- */
            RBNode *y = z->parent->parent->left;

            if (y->color == RED) {
                /* 情况 1：叔叔红 → 变色，z 上移 */
                z->parent->color = BLACK;
                y->color = BLACK;
                z->parent->parent->color = RED;
                z = z->parent->parent;
            } else {
                if (z == z->parent->left) {
                    /* 情况 2：z 是内侧（左孩子）→ 右旋父亲，转成情况 3 */
                    z = z->parent;
                    RotateRight(T, z);
                }
                /* 情况 3：z 是外侧（右孩子）→ 父亲变黑、祖父变红、左旋祖父 */
                z->parent->color = BLACK;
                z->parent->parent->color = RED;
                RotateLeft(T, z->parent->parent);
            }
        }
    }

    /* 性质 ②：根永远是黑色。这一步兜底，防止情况 1 把根染红 */
    T->root->color = BLACK;
}

/* ============================================================
 * 四、插入
 * ============================================================
 *
 * 两步：
 *   ① 按普通 BST 规则找到插入位置，新结点染红，左右指向 nil；
 *   ② 调用 RB_InsertFixup 修复颜色。
 *
 * 注意：新结点一定是红色，原因见文件头。
 */
void RB_Insert(RBTree *T, int key)
{
    RBNode *z = (RBNode *)malloc(sizeof(RBNode));
    RBNode *x;
    RBNode *y;

    if (z == NULL) {
        printf("内存分配失败\n");
        exit(1);
    }

    z->key = key;
    z->color = RED;
    z->left = T->nil;
    z->right = T->nil;
    z->parent = T->nil;

    /* ① BST 查找插入位置：y 记录父结点，x 一路向下 */
    y = T->nil;
    x = T->root;
    while (x != T->nil) {
        y = x;
        if (key < x->key) {
            x = x->left;
        } else if (key > x->key) {
            x = x->right;
        } else {
            free(z);                    /* 重复关键字，放弃插入 */
            return;
        }
    }

    z->parent = y;
    if (y == T->nil) {
        T->root = z;                    /* 空树，z 就是根 */
    } else if (z->key < y->key) {
        y->left = z;
    } else {
        y->right = z;
    }

    /* ② 修复 */
    RB_InsertFixup(T, z);
}

/* ============================================================
 * 五、验证与打印
 * ============================================================ */

/*
 * CheckRB：递归检查性质 ④ 和 ⑤
 * 参数 ok —— 发现违规就置 0
 * 返回：以 x 为根的子树的黑高（包含 x 自己，不包含 nil）
 *
 * 黑高定义：从 x 到叶子的任意路径上黑结点个数。
 * 因为性质 ⑤ 要求所有路径相同，所以只需比较左右子树返回值。
 */
int CheckRB(RBTree *T, RBNode *x, int *ok)
{
    int lh, rh;

    if (x == T->nil) {
        return 0;                       /* nil 不计入黑高，方便数 */
    }

    if (x->color == RED) {
        if (x->left->color == RED || x->right->color == RED) {
            printf("  [违规] 结点 %d 是红色，但有红孩子！\n", x->key);
            *ok = 0;
        }
    }

    lh = CheckRB(T, x->left, ok);
    rh = CheckRB(T, x->right, ok);
    if (lh != rh) {
        printf("  [违规] 结点 %d 左右黑高不等：%d vs %d\n", x->key, lh, rh);
        *ok = 0;
    }

    return lh + (x->color == BLACK ? 1 : 0);
}

/* 计算整棵树的黑高（根到叶，不含 nil） */
int BlackHeight(RBTree *T, RBNode *x)
{
    int h = 0;

    while (x != T->nil) {
        if (x->color == BLACK) {
            h++;
        }
        x = x->left;                    /* 任意一条路径都一样长 */
    }
    return h;
}

/* 逆时针旋转 90 度打印：R 表示红，B 表示黑 */
void PrintRB(RBTree *T, RBNode *x, int depth)
{
    int i;

    if (x == T->nil) {
        return;
    }

    PrintRB(T, x->right, depth + 1);

    for (i = 0; i < depth; i++) {
        printf("        ");
    }
    printf("%d(%c)\n", x->key, x->color == RED ? 'R' : 'B');

    PrintRB(T, x->left, depth + 1);
}

/* 中序遍历，验证 BST 性质 */
void InOrderRB(RBTree *T, RBNode *x)
{
    if (x == T->nil) {
        return;
    }
    InOrderRB(T, x->left);
    printf("%d ", x->key);
    InOrderRB(T, x->right);
}

/* 统计结点数 */
int CountRB(RBTree *T, RBNode *x)
{
    if (x == T->nil) {
        return 0;
    }
    return 1 + CountRB(T, x->left) + CountRB(T, x->right);
}

/* ============================================================
 * 六、主函数：逐步插入演示
 * ============================================================ */
int main(void)
{
    RBTree T;
    /*
     * 这个序列会依次触发：
     *   插入 10、20 → 没问题；
     *   插入 30 → 叔叔是 nil（黑），LL/RR 情况，旋转 + 变色；
     *   插入 15 → 触发情况 3 旋转；
     *   插入 25 → 触发情况 1 变色；
     *   插入 12 → 触发情况 2 + 3（先旋孩子再旋祖父）；
     *   插入 5、1 → 连续变色；
     *   插入 8 → 再次旋转。
     * 每一步都能在输出里看到颜色变化。
     */
    int keys[] = {10, 20, 30, 15, 25, 12, 5, 1, 8};
    int n = (int)(sizeof(keys) / sizeof(keys[0]));
    int i, ok, bh;

    RB_Init(&T);

    printf("========== 红黑树插入演示 ==========\n\n");
    printf("约定：输出格式为 值(颜色)，R=红，B=黑，缩进表示层次。\n");
    printf("每插入一个关键字，就重新打印整棵树。\n\n");

    for (i = 0; i < n; i++) {
        printf("---------- 第 %d 步：插入 %d ----------\n", i + 1, keys[i]);
        RB_Insert(&T, keys[i]);

        PrintRB(&T, T.root, 0);
        printf("\n  中序：");
        InOrderRB(&T, T.root);
        printf("\n  结点数：%d\n", CountRB(&T, T.root));
        printf("  黑高（根到叶，不含 nil）：%d\n", BlackHeight(&T, T.root));
        printf("\n");
    }

    /* ---------- 最终验证 ---------- */
    printf("========== 最终检查 ==========\n");
    ok = 1;

    if (T.root->color != BLACK) {
        printf("  [违规] 根不是黑色！\n");
        ok = 0;
    }

    bh = CheckRB(&T, T.root, &ok);

    printf("  根是黑色：%s\n", T.root->color == BLACK ? "是" : "否");
    printf("  红红相连检查 + 黑高一致性：%s\n", ok ? "通过" : "失败");
    printf("  计算出的黑高：%d\n", bh);
    printf("  结点数 n = %d，树高上限 2*log2(n+1) ≈ 2*log2(%d)\n",
           CountRB(&T, T.root), CountRB(&T, T.root) + 1);
    printf("  实际树高见上面的缩进层数，远小于 n。\n\n");

    printf("【说明】删除操作没有实现，但思路已在文件头写清楚：\n");
    printf("  删除黑结点会破坏黑高，需要看兄弟颜色、兄弟孩子颜色，\n");
    printf("  分四种情况做\"借位\"（旋转）或\"合并\"（变色上移）。\n\n");

    RB_Free(&T);
    printf("红黑树已释放。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
