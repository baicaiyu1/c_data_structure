/*
 * ============================================================
 * 08_b_tree.c —— m 阶 B 树：查找 + 插入（分裂）
 * ============================================================
 *
 * 【这个文件在学什么？】
 * B 树是多路平衡查找树。二叉树每个结点最多两个孩子，
 * B 树的一个结点可以存很多关键字、带很多孩子，
 * 所以树高非常低。数据库和文件系统特别喜欢它：
 * 一次磁盘 I/O 读一个结点（通常 4KB），结点里塞几百个关键字，
 * 三层 B 树就能存上亿条记录。
 *
 * 【m 阶 B 树的定义（408 必背，五条）】
 *   ① 每个结点最多有 m 棵子树（即最多 m-1 个关键字）；
 *   ② 根结点如果不是叶子，至少有 2 棵子树（至少 1 个关键字）；
 *   ③ 除根以外的所有非叶子结点至少有 ceil(m/2) 棵子树
 *      （即至少 ceil(m/2)-1 个关键字）；
 *   ④ 所有叶子结点都在同一层（绝对平衡）；
 *   ⑤ 结点内关键字从小到大排列，且
 *      child[i] 里的关键字都小于 key[i]，
 *      child[i+1] 里的关键字都大于 key[i]。
 *
 * 【本文件取 m = 5】
 *   最多 4 个关键字、5 棵子树；
 *   非根结点最少 ceil(5/2)-1 = 2 个关键字、3 棵子树；
 *   根最少 1 个关键字、2 棵子树。
 *
 * 【插入的核心：分裂】
 *   关键字永远插到叶子结点。
 *   如果插入后结点关键字数达到 m 个（溢出），就把它从中间劈开：
 *       - 中间那个关键字"上移"到父结点；
 *       - 左半边留在原结点；
 *       - 右半边放进一个新结点。
 *   父结点如果也因此溢出，就继续向上分裂；
 *   如果根分裂了，就新建一个根，树高 +1。
 *
 *   这就是 B 树"长高"的唯一方式：从根往上长，
 *   所以所有叶子永远在同一层。
 *
 * 【本文件的实现策略：递归 + 回溯分裂】
 *   函数 B_InsertRec 返回 1 表示"我这个子树裂开了"，
 *   同时通过 promote 带出上移的关键字，通过 newRight 带出新结点。
 *   父结点收到后把关键字和新孩子插进自己，再判断自己是否溢出。
 *
 * 【删除（本文件不实现，思路如下）】
 *   删除可能让结点关键字数低于下限 ceil(m/2)-1，分两种补救：
 *   ① 借位：向左右兄弟借一个关键字（兄弟够富裕，> 下限），
 *      通过父结点"中转"，旋转下来。
 *   ② 合并：兄弟也穷（正好等于下限），就把自己和兄弟合并，
 *      同时从父结点拉下一个关键字；父结点可能因此不够，继续向上。
 *   ③ 根如果只剩 0 个关键字，删掉根，树高 -1。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 08_b_tree.c -o 08_b_tree.exe
 *   ./08_b_tree.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

#define M 5                     /* B 树的阶 */
#define MAX_KEYS (M - 1)        /* 每个结点最多 4 个关键字 */
#define MIN_KEYS ((M + 1) / 2 - 1)  /* 非根结点最少 2 个关键字 */

/*
 * B 树结点
 *   n      —— 当前关键字个数
 *   key[]  —— 关键字数组。长度开到 M+1，因为分裂前可能临时有 M 个
 *   child[]—— 孩子指针数组，长度 M+1（M 个关键字对应 M+1 个孩子）
 *   leaf   —— 1 表示叶子，0 表示内部结点
 */
typedef struct BNode {
    int n;
    int key[M + 1];
    struct BNode *child[M + 1];
    int leaf;
} BNode;

/* ============================================================
 * 一、创建结点
 * ============================================================ */
BNode *NewBNode(int leaf)
{
    BNode *p = (BNode *)malloc(sizeof(BNode));
    int i;

    if (p == NULL) {
        printf("内存分配失败\n");
        exit(1);
    }

    p->n = 0;
    p->leaf = leaf;
    for (i = 0; i <= M; i++) {
        p->key[i] = 0;
        p->child[i] = NULL;
    }
    return p;
}

/* ============================================================
 * 二、查找
 * ============================================================
 *
 * 参数：t、key、cmp（比较次数）
 * 返回：包含 key 的结点指针；找不到返回 NULL
 *
 * 【过程】
 *   在结点内从左往右找第一个 >= key 的位置 i：
 *     - 如果 key == key[i]，命中；
 *     - 如果 key < key[i] 或者是叶子，就进 child[i] 继续找；
 *     - 叶子还没有，失败。
 *
 * 【为什么孩子下标是 i？】
 * 因为 key[0..i-1] 都小于 key，key[i] 大于 key，
 * 所以 key 只可能落在 child[i] 这棵子树里。
 */
BNode *B_Search(BNode *t, int key, int *cmp)
{
    int i = 0;

    if (t == NULL) {
        return NULL;
    }

    /* 在结点内线性扫描（结点内关键字很少，线性足够） */
    while (i < t->n) {
        (*cmp)++;
        if (key <= t->key[i]) {
            break;
        }
        i++;
    }

    if (i < t->n && key == t->key[i]) {
        return t;                       /* 命中 */
    }

    if (t->leaf) {
        return NULL;                    /* 叶子都没有，失败 */
    }

    return B_Search(t->child[i], key, cmp);
}

/* ============================================================
 * 三、插入（递归 + 分裂）
 * ============================================================
 *
 * 函数：B_InsertRec
 * 参数：
 *   t        —— 当前子树根
 *   key      —— 待插入关键字
 *   promote  —— 输出：分裂时上移的关键字
 *   newRight —— 输出：分裂出来的右半结点
 * 返回：1 表示本子树发生分裂，0 表示没有分裂
 *
 * 【叶子结点】
 *   找到插入位置，把后面的关键字整体右移一格，腾出位置放 key。
 *   n 变成 M（5）就溢出，需要分裂：
 *       mid = n / 2 = 2
 *       上移 key[2]
 *       左边保留 key[0..1]（2 个）
 *       右边拿走 key[3..4]（2 个）
 *   正好满足"非根至少 2 个关键字"的下限。
 *
 * 【内部结点】
 *   先递归插到合适的子树里。
 *   如果孩子分裂了，就把上移关键字插到本结点的第 i 个位置，
 *   并把新结点挂到 child[i+1]。
 *   本结点如果也涨到 M 个，同样按 mid = M/2 分裂。
 *
 * 【下标推导（分裂内部结点）】
 *   分裂前：n = 5 个关键字，6 个孩子 child[0..5]
 *   mid = 2，上移 key[2]
 *   左：key[0..1]，孩子 child[0..2]（3 个孩子 = 2+1）
 *   右：key[3..4]，孩子 child[3..5]（3 个孩子 = 2+1）
 *   所以孩子的分界线是 mid+1 = 3。
 */
int B_InsertRec(BNode *t, int key, int *promote, BNode **newRight)
{
    int i, mid, j;

    if (t->leaf) {
        /* ---------- 叶子：找到位置，插入 ---------- */
        i = 0;
        while (i < t->n && key > t->key[i]) {
            i++;
        }
        if (i < t->n && key == t->key[i]) {
            return 0;                   /* 重复，不插 */
        }

        for (j = t->n; j > i; j--) {
            t->key[j] = t->key[j - 1];  /* 整体右移，腾位置 */
        }
        t->key[i] = key;
        t->n++;

        if (t->n < M) {
            return 0;                   /* 没满，不用分裂 */
        }

        /* ---------- 溢出：分裂 ---------- */
        mid = t->n / 2;                 /* 5/2 = 2 */
        *promote = t->key[mid];

        *newRight = NewBNode(1);
        (*newRight)->n = t->n - mid - 1;    /* 5-2-1 = 2 */
        for (j = 0; j < (*newRight)->n; j++) {
            (*newRight)->key[j] = t->key[mid + 1 + j];
        }

        t->n = mid;                     /* 左边留 2 个 */
        return 1;
    }

    /* ---------- 内部结点：先找该去哪个孩子 ---------- */
    i = 0;
    while (i < t->n && key > t->key[i]) {
        i++;
    }
    if (i < t->n && key == t->key[i]) {
        return 0;                       /* 重复 */
    }

    /* 递归插入 child[i] */
    {
        int upKey;
        BNode *right = NULL;

        if (!B_InsertRec(t->child[i], key, &upKey, &right)) {
            return 0;                   /* 孩子没裂，本层什么都不用做 */
        }

        /* 孩子裂了：把 upKey 插到本结点的第 i 个位置 */
        for (j = t->n; j > i; j--) {
            t->key[j] = t->key[j - 1];
        }
        t->key[i] = upKey;

        /* 孩子指针也要右移，新结点挂到 child[i+1] */
        for (j = t->n + 1; j > i + 1; j--) {
            t->child[j] = t->child[j - 1];
        }
        t->child[i + 1] = right;

        t->n++;

        if (t->n < M) {
            return 0;                   /* 本结点没溢出 */
        }

        /* 本结点也溢出了，继续向上分裂 */
        mid = t->n / 2;
        *promote = t->key[mid];

        *newRight = NewBNode(0);
        (*newRight)->n = t->n - mid - 1;
        for (j = 0; j < (*newRight)->n; j++) {
            (*newRight)->key[j] = t->key[mid + 1 + j];
        }
        /* 孩子分家：右结点拿 child[mid+1 .. n] */
        for (j = 0; j <= (*newRight)->n; j++) {
            (*newRight)->child[j] = t->child[mid + 1 + j];
        }

        t->n = mid;
        return 1;
    }
}

/*
 * B_Insert —— 对外接口
 * 根分裂时新建根，树高 +1。这是 B 树唯一的长高方式。
 */
BNode *B_Insert(BNode *root, int key)
{
    int promote = 0;
    BNode *right = NULL;

    if (root == NULL) {
        root = NewBNode(1);
        root->key[0] = key;
        root->n = 1;
        return root;
    }

    if (B_InsertRec(root, key, &promote, &right)) {
        BNode *newRoot = NewBNode(0);
        newRoot->n = 1;
        newRoot->key[0] = promote;
        newRoot->child[0] = root;
        newRoot->child[1] = right;
        return newRoot;
    }

    return root;
}

/* ============================================================
 * 四、打印与验证
 * ============================================================ */

/* 按层打印：每个结点一行 [k1 k2 ...]，缩进体现层次 */
void PrintBTree(BNode *t, int depth)
{
    int i;

    if (t == NULL) {
        return;
    }

    for (i = 0; i < depth; i++) {
        printf("        ");
    }
    printf("[");
    for (i = 0; i < t->n; i++) {
        printf("%d", t->key[i]);
        if (i != t->n - 1) {
            printf(" ");
        }
    }
    printf("]\n");

    if (!t->leaf) {
        for (i = 0; i <= t->n; i++) {
            PrintBTree(t->child[i], depth + 1);
        }
    }
}

/* 求树高：叶子算 1 层 */
int BTreeHeight(BNode *t)
{
    int maxH = 0;
    int i, h;

    if (t == NULL) {
        return 0;
    }
    if (t->leaf) {
        return 1;
    }

    for (i = 0; i <= t->n; i++) {
        h = BTreeHeight(t->child[i]);
        if (h > maxH) {
            maxH = h;
        }
    }
    return maxH + 1;
}

/*
 * Validate —— 检查 B 树五条性质里最容易写错的三条：
 *   ① 非根结点关键字个数是否在 [MIN_KEYS, MAX_KEYS]；
 *   ② 所有叶子是否在同一层；
 *   ③ 孩子个数是否为 n+1。
 * 返回 1 合法，0 非法。
 */
int Validate(BNode *t, int depth, int *leafDepth, int isRoot)
{
    int i;

    if (t == NULL) {
        return 1;
    }

    if (t->n > MAX_KEYS) {
        printf("  [违规] 结点关键字 %d 超过上限 %d\n", t->n, MAX_KEYS);
        return 0;
    }
    if (!isRoot && t->n < MIN_KEYS) {
        printf("  [违规] 非根结点关键字 %d 少于下限 %d\n", t->n, MIN_KEYS);
        return 0;
    }
    if (isRoot && t->n < 1) {
        printf("  [违规] 根结点没有关键字\n");
        return 0;
    }

    if (t->leaf) {
        if (*leafDepth == -1) {
            *leafDepth = depth;
        } else if (*leafDepth != depth) {
            printf("  [违规] 叶子不在同一层：%d vs %d\n", *leafDepth, depth);
            return 0;
        }
        return 1;
    }

    for (i = 0; i <= t->n; i++) {
        if (t->child[i] == NULL) {
            printf("  [违规] 内部结点缺少第 %d 个孩子\n", i);
            return 0;
        }
        if (!Validate(t->child[i], depth + 1, leafDepth, 0)) {
            return 0;
        }
    }
    return 1;
}

/* 释放整棵树 */
void FreeBTree(BNode *t)
{
    int i;

    if (t == NULL) {
        return;
    }
    if (!t->leaf) {
        for (i = 0; i <= t->n; i++) {
            FreeBTree(t->child[i]);
        }
    }
    free(t);
}

/* ============================================================
 * 五、主函数
 * ============================================================ */
int main(void)
{
    BNode *root = NULL;
    int keys[] = {1, 2, 6, 7, 11, 4, 8, 13, 10, 5, 9, 16, 3, 12, 15};
    int n = (int)(sizeof(keys) / sizeof(keys[0]));
    int i, cmp, leafDepth;

    printf("========== %d 阶 B 树演示 ==========\n\n", M);
    printf("规则：最多 %d 个关键字，非根结点最少 %d 个关键字\n",
           MAX_KEYS, MIN_KEYS);
    printf("插入序列：");
    for (i = 0; i < n; i++) {
        printf("%d ", keys[i]);
    }
    printf("\n\n");

    for (i = 0; i < n; i++) {
        printf("---------- 插入 %d ----------\n", keys[i]);
        root = B_Insert(root, keys[i]);
        PrintBTree(root, 1);
        printf("  当前树高：%d\n\n", BTreeHeight(root));
    }

    /* ---------- 查找 ---------- */
    printf("========== 查找测试 ==========\n");
    {
        int q[] = {8, 16, 20, 1, 7};
        int j;
        for (j = 0; j < 5; j++) {
            cmp = 0;
            if (B_Search(root, q[j], &cmp) != NULL) {
                printf("  查 %2d：找到，比较 %d 次\n", q[j], cmp);
            } else {
                printf("  查 %2d：未找到，比较 %d 次\n", q[j], cmp);
            }
        }
    }
    printf("\n");

    /* ---------- 验证 ---------- */
    leafDepth = -1;
    printf("========== 性质检查 ==========\n");
    printf("  关键字数量范围检查：%s\n",
           Validate(root, 1, &leafDepth, 1) ? "通过" : "失败");
    printf("  所有叶子所在层：%d（必须全部相同）\n", leafDepth);
    printf("  树高 = %d\n", BTreeHeight(root));
    printf("  说明：15 个关键字，%d 阶 B 树高度只有 %d，\n",
           M, BTreeHeight(root));
    printf("        同样数据建成二叉树高度至少 4，B 树把\"高度\"压得很低。\n\n");

    /* ---------- 高度范围公式 ---------- */
    printf("【理论】含 n 个关键字的 m 阶 B 树高度 h 满足：\n");
    printf("  log_m(n+1) <= h <= log_ceil(m/2)((n+1)/2) + 1\n");
    printf("  本题 n=15, m=%d：\n", M);
    printf("  下界 log_%d(16) ≈ 1.72\n", M);
    printf("  上界 log_%d(8)+1 = 3+1 = 4（这里用整数估算）\n",
           (M + 1) / 2);
    printf("  实际 h = %d，落在合理范围内。\n\n", BTreeHeight(root));

    printf("【说明】删除操作未实现，思路见文件头：\n");
    printf("  关键字不足下限时，先向兄弟借位，借不到就合并，\n");
    printf("  合并可能让父结点也不足，继续向上，根空了就降高度。\n\n");

    FreeBTree(root);
    root = NULL;
    printf("B 树已释放。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
