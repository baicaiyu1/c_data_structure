/*
 * ============================================================
 * 09_tree_to_bitree.c —— 树、森林 与 二叉树的相互转换
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 408 每年几乎都有"把树转成二叉树"或"把森林转成二叉树"的题。
 * 这一节的核心结论只有一句：
 *
 *        ★ 任何一棵树（或森林）都能唯一地转成一棵二叉树 ★
 *        ★ 任何一棵二叉树也能唯一地转回树或森林 ★
 *
 * 为什么能？因为"孩子兄弟表示法"：一个结点只需要记住
 * 【第一个孩子】和【下一个兄弟】，两个指针就够了，
 * 这正好和二又树的【左孩子】【右孩子】一一对应。
 *
 * 【三步口诀：加线、抹线、旋转】
 * 转换过程在纸上要画三步，我们一个一个说清楚。
 *
 * 假设有这样一棵树：
 *
 *               A
 *            /  |  \
 *           B   C   D
 *          / \      |
 *         E   F     G
 *
 * ── 第一步：加线 ──────────────────────────────
 * 把所有【相邻的兄弟】用线连起来。
 *   B—C、C—D 是兄弟，连上；
 *   E—F 是兄弟，连上。
 *
 *               A
 *            /  |  \
 *           B - C - D
 *          / \      |
 *         E - F     G
 *
 * ── 第二步：抹线 ──────────────────────────────
 * 把每个结点与它【除第一个孩子以外】的所有孩子的连线抹掉。
 *   对 A：只留 A—B，抹掉 A—C、A—D；
 *   对 B：只留 B—E，抹掉 B—F；
 *   其它结点只有一个孩子或没有孩子，不用抹。
 *
 *               A
 *             /
 *            B - C - D
 *           /
 *          E - F     G
 *
 * ── 第三步：旋转 ──────────────────────────────
 * 把图稍微转一下（让"横线"变成"向右下的斜线"），
 * 得到的就正好是一棵二叉树：
 *   - 每个结点的【第一个孩子】变它的【左孩子】
 *   - 每个结点的【下一个兄弟】变它的【右孩子】
 *
 *               A
 *             /
 *            B
 *           / \
 *          E   C
 *           \   \
 *            F   D
 *               /
 *              G
 *
 * 验证：对这棵二叉树做【先序遍历】，得到 A B E F C D G，
 *       和原树的【先根遍历】一模一样！这是重要考点（见 README）。
 *
 * 【本文件的实现方式】
 * 我们用两种结构：
 *   GNode（General Node）：普通树结点，用"孩子数组"存所有孩子，带 parent 指针
 *   BTNode：二叉树结点，lchild / rchild
 *
 * 转换函数直接按"左孩子右兄弟"的规则写，
 * 因为它和"加线抹线旋转"做完之后的结果是完全一样的。
 *
 * 编译运行：
 *   gcc -std=c99 -Wall -Wextra 09_tree_to_bitree.c -o 09_tree_to_bitree.exe
 *   ./09_tree_to_bitree.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

#define MAX_CHILD 10       /* 一个结点最多 10 个孩子，够用了 */

/* ============================================================
 * 一、两种结点定义
 * ============================================================ */

/*
 * GNode —— 普通树的结点（用"孩子数组"表示，直观但浪费空间）
 *
 * data    ：数据
 * parent  ：双亲指针（为了找"下一个兄弟"方便）
 * nchild  ：有几个孩子
 * child[] ：孩子指针数组，child[0] 是长子，child[1] 是老二……
 *
 * 【为什么这种表示法不好？】
 * 每个结点都固定开 10 个孩子指针，即使只有 1 个孩子，
 * 也浪费了 9 个指针的空间。这就是为什么要用孩子兄弟表示法。
 */
typedef struct GNode {
    char data;
    struct GNode *parent;
    int nchild;
    struct GNode *child[MAX_CHILD];
} GNode;

/*
 * BTNode —— 二叉树结点
 */
typedef struct BTNode {
    char data;
    struct BTNode *lchild;
    struct BTNode *rchild;
} BTNode;

/* ============================================================
 * 二、构造普通树 / 释放
 * ============================================================ */

GNode *NewG(char c, GNode *parent)
{
    GNode *p = (GNode *)malloc(sizeof(GNode));
    if (p == NULL) {
        printf("  [错误] 内存分配失败\n");
        return NULL;
    }
    p->data = c;
    p->parent = parent;
    p->nchild = 0;
    for (int i = 0; i < MAX_CHILD; i++) {
        p->child[i] = NULL;
    }
    return p;
}

/*
 * AddChild —— 给 parent 添加一个孩子 c
 * 返回：1 成功，0 失败（孩子太多）
 *
 * 【顺序很关键】child[0] 必须是"第一个孩子"。
 * 所以这个函数只能【按顺序】调用，不能插队。
 * 如果你先加老二再加老大，那 child[0] 就成了老二，整棵树的结构就变了。
 */
int AddChild(GNode *parent, GNode *c)
{
    if (parent->nchild >= MAX_CHILD) {
        return 0;
    }
    c->parent = parent;
    parent->child[parent->nchild++] = c;
    return 1;
}

/*
 * BuildDemoTree —— 搭出本文件开头那棵树
 *
 *               A
 *            /  |  \
 *           B   C   D
 *          / \      |
 *         E   F     G
 */
GNode *BuildDemoTree(void)
{
    GNode *A = NewG('A', NULL);
    GNode *B = NewG('B', A);
    GNode *C = NewG('C', A);
    GNode *D = NewG('D', A);
    GNode *E = NewG('E', B);
    GNode *F = NewG('F', B);
    GNode *G = NewG('G', D);

    if (!A || !B || !C || !D || !E || !F || !G) {
        return NULL;
    }

    AddChild(A, B);   /* 必须按 B、C、D 的顺序加 */
    AddChild(A, C);
    AddChild(A, D);
    AddChild(B, E);   /* 必须按 E、F 的顺序加 */
    AddChild(B, F);
    AddChild(D, G);

    return A;
}

void FreeGTree(GNode *t)
{
    if (t == NULL) {
        return;
    }
    for (int i = 0; i < t->nchild; i++) {
        FreeGTree(t->child[i]);
    }
    free(t);
}

BTNode *NewBT(char c)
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

void FreeBT(BTNode *t)
{
    if (t == NULL) {
        return;
    }
    FreeBT(t->lchild);
    FreeBT(t->rchild);
    free(t);
}

/* ============================================================
 * 三、打印工具
 * ============================================================ */

/*
 * PrintGTree —— 缩进打印普通树
 */
void PrintGTree(GNode *t, int depth)
{
    if (t == NULL) {
        return;
    }
    for (int k = 0; k < depth; k++) {
        printf("    ");
    }
    printf("%c\n", t->data);

    for (int i = 0; i < t->nchild; i++) {
        PrintGTree(t->child[i], depth + 1);
    }
}

/*
 * PrintBT —— 缩进打印二叉树
 */
void PrintBT(BTNode *t, int depth)
{
    if (t == NULL) {
        return;
    }
    for (int k = 0; k < depth; k++) {
        printf("    ");
    }
    printf("%c", t->data);
    if (t->lchild != NULL) {
        printf("  (左孩子 %c", t->lchild->data);
    } else {
        printf("  (左空");
    }
    if (t->rchild != NULL) {
        printf("，右孩子 %c)", t->rchild->data);
    } else {
        printf("，右空)");
    }
    printf("\n");

    PrintBT(t->lchild, depth + 1);
    PrintBT(t->rchild, depth + 1);
}

/* ============================================================
 * 四、树 → 二叉树
 * ============================================================ */

/*
 * NextSibling —— 找 t 的下一个兄弟
 * 参数：t
 * 返回：下一个兄弟；没有返回 NULL
 *
 * 【实现】先找爸爸，再在爸爸的孩子数组里找自己，
 * 自己是第 i 个，那第 i+1 个就是下一个兄弟。
 *
 * 【复杂度 O(度)】孩子最多 MAX_CHILD 个，其实是 O(1) 常数级。
 */
GNode *NextSibling(GNode *t)
{
    if (t == NULL || t->parent == NULL) {
        return NULL;                 /* 根没有兄弟 */
    }

    GNode *p = t->parent;
    for (int i = 0; i < p->nchild; i++) {
        if (p->child[i] == t) {
            if (i + 1 < p->nchild) {
                return p->child[i + 1];
            }
            return NULL;             /* 我是老幺 */
        }
    }
    return NULL;
}

/*
 * TreeToBT —— 树 → 二叉树（核心）
 * 参数：t 树里的某个结点（第一次调用时传根）
 * 返回：对应的二叉树结点
 *
 * 【核心就两行】
 *   bt->lchild = TreeToBT(t 的第一个孩子)     ← 左孩子 = 长子
 *   bt->rchild = TreeToBT(t 的下一个兄弟)     ← 右孩子 = 右兄弟
 *
 * 这两行就是"加线、抹线、旋转"三步做完之后的最终结果。
 *
 * 【递归三要素】
 *   ① 终止条件：t == NULL → 返回 NULL
 *   ② 每层做什么：造结点；左递归处理第一个孩子；右递归处理下一个兄弟
 *   ③ 返回值：以 t 为首的这棵（子）树转换后的二叉树根
 *
 * 【为什么右递归处理的是"兄弟"而不是"右孩子"？】
 * 这就是最关键的一步理解：
 * 在转换后的二叉树里，一个结点的【右孩子】并不是原树里的儿子，
 * 而是原树里的【兄弟】！
 * 所以整棵二叉树里，只有"沿左指针往下"才是真正在往"下一层"走，
 * "沿右指针走"只是"同一层的兄弟挨个过一遍"。
 *
 * 【走查】原树 A 有孩子 B、C、D；B 有孩子 E、F
 *   TreeToBT(A):
 *     bt = A
 *     bt->lchild = TreeToBT(B)      ← B 是第一个孩子
 *     bt->rchild = TreeToBT(A 的兄弟 = NULL) = NULL
 *   TreeToBT(B):
 *     bt = B
 *     bt->lchild = TreeToBT(E)      ← E 是第一个孩子
 *     bt->rchild = TreeToBT(C)      ← C 是 B 的下一个兄弟！
 *   TreeToBT(C):
 *     bt = C
 *     bt->lchild = TreeToBT(NULL)   ← C 没孩子
 *     bt->rchild = TreeToBT(D)      ← D 是 C 的兄弟
 *   所以二叉树是：
 *        A
 *       /
 *      B
 *     / \
 *    E   C
 *     \   \
 *      F   D
 *         /
 *        G
 *   （E->rchild = F，因为 F 是 E 的兄弟；D->lchild = G，因为 G 是 D 的孩子）
 */
BTNode *TreeToBT(GNode *t)
{
    if (t == NULL) {
        return NULL;
    }

    BTNode *bt = NewBT(t->data);
    if (bt == NULL) {
        return NULL;
    }

    /* 左指针 → 第一个孩子 */
    bt->lchild = TreeToBT((t->nchild > 0) ? t->child[0] : NULL);

    /* 右指针 → 下一个兄弟 */
    bt->rchild = TreeToBT(NextSibling(t));

    return bt;
}

/*
 * ForestToBT —— 森林 → 二叉树
 * 参数：roots[] 各棵树的根（按顺序），n 棵数
 * 返回：转换后的二叉树根
 *
 * 【森林是什么？】m 棵互不相交的树放在一起，就是森林。
 * 生活比喻：一片树林里有好几棵独立的树。
 *
 * 【标准做法】加一个"虚拟根"，让所有树的根都变成它的孩子，
 * 然后对这个虚拟根做 TreeToBT，最后去掉虚拟根。
 *
 * 【结论】森林转二叉树 = 第一棵树的根当根，其余树的根依次挂在右链上。
 *
 * 【本函数不用了】因为 NextSibling 依赖 parent 指针，
 * 而森林里各棵树的根 parent 都是 NULL，直接用 TreeToBT 只会转出第一棵树。
 * 所以真正可用的是下面的 ForestToBTExplicit（显式造虚拟根）。
 */

/*
 * ForestToBTExplicit —— 森林 → 二叉树（显式加虚拟根的写法）
 * 参数：roots[]、n
 * 返回：二叉树根
 *
 * 这个版本把"虚拟根"真的造了出来，最贴近教材的三步操作：
 *   ① 加线：把所有树的根连成一排（让它们互为兄弟）
 *   ② 抹线：虚拟根这一层没有什么可抹的（它本来就只有这些孩子）
 *   ③ 旋转：虚拟根的左孩子 = roots[0]，roots[0] 的右链挂着其它根
 * 最后去掉虚拟根：返回它的左孩子，就得到了真正的二叉树根。
 *
 * 【为什么要在这里造虚拟根，而不直接 TreeToBT(roots[0])？】
 * 因为 NextSibling() 要靠 parent 指针找兄弟。三棵树的根原本 parent 都是 NULL，
 * 互相不认识。造一个虚拟根把它们挂成"一排兄弟"，NextSibling 才能工作。
 */
BTNode *ForestToBTExplicit(GNode *roots[], int n)
{
    if (n <= 0 || roots == NULL) {
        return NULL;
    }

    /* ① 造虚拟根，把各棵树的根挂成它的孩子（也就是互为兄弟） */
    GNode *virtualRoot = NewG('*', NULL);
    if (virtualRoot == NULL) {
        return NULL;
    }
    for (int i = 0; i < n; i++) {
        if (!AddChild(virtualRoot, roots[i])) {
            printf("  [警告] 森林里的树太多了，超过 %d 棵\n", MAX_CHILD);
        }
    }

    /* ② ③ 转换（加线、抹线、旋转在代码里就是"左孩子右兄弟"） */
    BTNode *whole = TreeToBT(virtualRoot);

    if (whole == NULL) {
        free(virtualRoot);
        return NULL;
    }

    /* 去掉虚拟根这一层：返回它的左孩子 */
    BTNode *realRoot = whole->lchild;
    whole->lchild = NULL;
    free(whole);
    free(virtualRoot);               /* 虚拟根只是临时脚手架 */

    /* 【注意】此时 roots[i]->parent 还指着已经释放的 virtualRoot，
     * 是野指针！但我们后面不再用 NextSibling 处理原森林，
     * 所以不影响结果。严谨的工程代码应该在这里把 parent 置回 NULL。 */
    for (int i = 0; i < n; i++) {
        roots[i]->parent = NULL;
    }

    return realRoot;
}

/* ============================================================
 * 五、二叉树 → 树 / 森林
 * ============================================================ */

/*
 * BTToGNode —— 二叉树的一个结点 → 普通树的一个结点（含它的孩子们）
 * 参数：bt     当前的二叉树结点
 *       parent 转换后它的双亲（NULL 表示它是根）
 * 返回：对应的普通树结点
 *
 * 【规则】
 *   bt 的左孩子链（lchild 以及它的一串 rchild）就是 bt 的所有孩子。
 *   为什么？因为转换时"左孩子=长子、右孩子=下一兄弟"，
 *   所以 bt->lchild 是长子，bt->lchild->rchild 是老二，再 ->rchild 是老三……
 *
 * 【注意：本函数只管 bt 自己这一家，不管 bt 的兄弟】
 * 兄弟由调用者的循环负责。
 *
 * 【递归三要素】
 *   ① 终止条件：bt == NULL → 返回 NULL
 *   ② 每层做什么：造结点，然后沿着 lchild 的 rchild 链，把每个都变成孩子
 *   ③ 返回值：新建的普通树结点
 */
GNode *BTToGNode(BTNode *bt, GNode *parent)
{
    if (bt == NULL) {
        return NULL;
    }

    GNode *g = NewG(bt->data, parent);
    if (g == NULL) {
        return NULL;
    }

    /* 沿左孩子的右链，逐个还原成孩子 */
    for (BTNode *c = bt->lchild; c != NULL; c = c->rchild) {
        GNode *child = BTToGNode(c, g);
        if (child != NULL && g->nchild < MAX_CHILD) {
            g->child[g->nchild++] = child;
        }
    }

    return g;
}

/*
 * BTToForest —— 二叉树 → 森林
 * 参数：bt 二叉树根
 *       out 用来装各棵树的根
 *       maxOut out 的容量
 * 返回：树的棵数
 *
 * 【规则】
 *   二叉树的【根以及它的一串右孩子】，每一棵都是森林里的一棵树。
 *   为什么？右指针代表"兄弟"。根没有兄弟，所以根的右孩子
 *   其实是"另一棵树的根"。
 *
 * 【重要结论】
 *   - 若二叉树【根没有右子树】 → 转换结果是【一棵树】
 *   - 若二叉树【根有右子树】   → 转换结果是【森林】（多棵树）
 *
 * 【走查】把上一节转出来的二叉树转回去：
 *   根 A，A 没有右孩子 → 只有一棵树。
 *   A 的左孩子链：B（B 的右孩子是 C，C 的右孩子是 D）→ A 的三个孩子 B、C、D
 *   B 的左孩子链：E（E 的右孩子 F）→ B 的两个孩子 E、F
 *   D 的左孩子链：G → D 的一个孩子 G
 *   完全还原 √
 */
int BTToForest(BTNode *bt, GNode *out[], int maxOut)
{
    int n = 0;

    /* 沿着右链，每一个都是一棵独立的树 */
    for (BTNode *t = bt; t != NULL && n < maxOut; t = t->rchild) {
        /* 【关键】在转换前，必须把 t 的 rchild 暂时断开，
         * 否则 BTToGNode 里的递归可能会把兄弟也当成孩子处理。
         * 其实 BTToGNode 只走 lchild 链，不会碰 rchild，
         * 但为了逻辑清晰，这里仍然逐个处理。 */
        out[n++] = BTToGNode(t, NULL);
    }

    return n;
}

/* ============================================================
 * 六、遍历的对应用（重要考点）
 * ============================================================ */

/*
 * 树的先根遍历 = 二叉树的先序遍历
 * 树的后根遍历 = 二叉树的中序遍历
 *
 * 这个对应关系每年都考。原因很简单：
 *   树的先根：先访问根，再依次进每个孩子 → 对应二叉树"根、左、右"
 *   树的后根：先依次进每个孩子，最后访问根 → 对应二叉树"左、根、右"
 */
void TreePreRoot(GNode *t)          /* 树的先根遍历 */
{
    if (t == NULL) return;
    printf("%c ", t->data);
    for (int i = 0; i < t->nchild; i++) {
        TreePreRoot(t->child[i]);
    }
}

void TreePostRoot(GNode *t)         /* 树的后根遍历 */
{
    if (t == NULL) return;
    for (int i = 0; i < t->nchild; i++) {
        TreePostRoot(t->child[i]);
    }
    printf("%c ", t->data);
}

void BTPre(BTNode *t)
{
    if (t == NULL) return;
    printf("%c ", t->data);
    BTPre(t->lchild);
    BTPre(t->rchild);
}

void BTIn(BTNode *t)
{
    if (t == NULL) return;
    BTIn(t->lchild);
    printf("%c ", t->data);
    BTIn(t->rchild);
}

void BTPost(BTNode *t)
{
    if (t == NULL) return;
    BTPost(t->lchild);
    BTPost(t->rchild);
    printf("%c ", t->data);
}

/*
 * 森林的先序遍历 = 依次对每棵树做先根遍历
 * 森林的中序遍历（也叫后序遍历）= 依次对每棵树做后根遍历
 * 二者都等于对应二叉树的 先序 / 中序。
 */
void ForestPre(GNode *roots[], int n)
{
    for (int i = 0; i < n; i++) {
        TreePreRoot(roots[i]);
    }
}

void ForestPost(GNode *roots[], int n)
{
    for (int i = 0; i < n; i++) {
        TreePostRoot(roots[i]);
    }
}

/* ============================================================
 * 七、测试
 * ============================================================ */
int main(void)
{
    printf("========== 树 / 森林 与 二叉树的转换 ==========\n\n");

    GNode *root = BuildDemoTree();
    if (root == NULL) {
        return 1;
    }

    printf("【1】原树：\n");
    printf("               A\n");
    printf("            /  |  \\\n");
    printf("           B   C   D\n");
    printf("          / \\      |\n");
    printf("         E   F     G\n\n");
    printf("  缩进打印：\n");
    PrintGTree(root, 1);
    printf("\n");

    /* ---------- 2. 树 → 二叉树 ---------- */
    printf("【2】树 → 二叉树（左孩子右兄弟）\n");
    BTNode *bt = TreeToBT(root);
    if (bt == NULL) {
        return 1;
    }
    printf("  转换结果（每个结点标出左右孩子）：\n");
    PrintBT(bt, 1);
    printf("\n");
    printf("  ASCII 图：\n");
    printf("        A\n");
    printf("       /\n");
    printf("      B\n");
    printf("     / \\\n");
    printf("    E   C\n");
    printf("     \\   \\\n");
    printf("      F   D\n");
    printf("         /\n");
    printf("        G\n\n");

    /* ---------- 3. 验证遍历对应关系 ---------- */
    printf("【3】验证遍历对应关系（超高频考点）\n");
    printf("  树的先根：");
    TreePreRoot(root);
    printf("\n");
    printf("  二叉树先序：");
    BTPre(bt);
    printf("\n");
    printf("  → 两者应完全相同 √\n\n");

    printf("  树的后根：");
    TreePostRoot(root);
    printf("\n");
    printf("  二叉树中序：");
    BTIn(bt);
    printf("\n");
    printf("  → 两者应完全相同 √\n\n");

    printf("  二叉树后序：");
    BTPost(bt);
    printf("\n");
    printf("  （后序是二叉树独有的，树和森林没有对应物）\n\n");

    /* ---------- 4. 二叉树 → 树 ---------- */
    printf("【4】二叉树 → 树（转回去，看是否还原）\n");
    GNode *roots[10];
    int cnt = BTToForest(bt, roots, 10);
    printf("  转换出 %d 棵树（根没有右孩子，所以只有 1 棵）\n", cnt);
    printf("  还原结果：\n");
    PrintGTree(roots[0], 1);
    printf("\n");

    printf("  再验证一次先根遍历：");
    TreePreRoot(roots[0]);
    printf("\n\n");

    /* ---------- 5. 森林 → 二叉树 ---------- */
    printf("【5】森林 → 二叉树\n");
    /* 造三棵小树：T1 = P(Q,R)，T2 = S，T3 = T(U) */
    GNode *P = NewG('P', NULL);
    GNode *Q = NewG('Q', P);
    GNode *R = NewG('R', P);
    AddChild(P, Q);
    AddChild(P, R);

    GNode *S = NewG('S', NULL);

    GNode *T = NewG('T', NULL);
    GNode *U = NewG('U', T);
    AddChild(T, U);

    GNode *forest[3];
    forest[0] = P;
    forest[1] = S;
    forest[2] = T;

    printf("  森林里有 3 棵树：\n");
    for (int i = 0; i < 3; i++) {
        printf("    树%d：", i + 1);
        TreePreRoot(forest[i]);
        printf("\n");
    }

    BTNode *fbt = ForestToBTExplicit(forest, 3);
    printf("\n  森林 → 二叉树：\n");
    PrintBT(fbt, 1);
    printf("\n  ASCII 图：\n");
    printf("      P\n");
    printf("     / \\\n");
    printf("    Q   S\n");
    printf("     \\   \\\n");
    printf("      R   T\n");
    printf("         /\n");
    printf("        U\n\n");

    printf("  验证：森林先序 = ");
    ForestPre(forest, 3);
    printf("\n        二叉树先序 = ");
    BTPre(fbt);
    printf("\n  应相同 √\n\n");

    printf("  验证：森林后序 = ");
    ForestPost(forest, 3);
    printf("\n        二叉树中序 = ");
    BTIn(fbt);
    printf("\n  应相同 √\n\n");

    /* ---------- 6. 森林 → 二叉树 → 森林 ---------- */
    printf("【6】二叉树 → 森林（根有右孩子，所以是 3 棵树）\n");
    GNode *back[10];
    int backN = BTToForest(fbt, back, 10);
    printf("  还原出 %d 棵树：\n", backN);
    for (int i = 0; i < backN; i++) {
        printf("    树%d 先根：", i + 1);
        TreePreRoot(back[i]);
        printf("\n");
    }
    printf("\n");

    /* ---------- 7. 三步口诀再强调 ---------- */
    printf("【7】三步口诀（纸面做题必须这么画）\n");
    printf("  第 1 步 加线：把相邻的兄弟全连起来（B-C、C-D、E-F……）\n");
    printf("  第 2 步 抹线：每个结点只保留和【第一个孩子】的连线，其余抹掉\n");
    printf("  第 3 步 旋转：顺时针转 45 度，横线变斜线，得到二叉树\n");
    printf("  口诀：'加线、抹线、旋转'，六个字，考试直接写这个\n\n");

    printf("【8】三条必须记住的结论\n");
    printf("  ① 树转二叉树后，根结点【没有右子树】\n");
    printf("  ② 森林转二叉树后，根结点【有右子树】（右链是其它树）\n");
    printf("  ③ 树的先根 = 二叉树先序；树的后根 = 二叉树中序\n\n");

    /* ---------- 清理 ---------- */
    FreeBT(bt);
    FreeBT(fbt);
    FreeGTree(root);
    FreeGTree(roots[0]);
    for (int i = 0; i < backN; i++) {
        FreeGTree(back[i]);
    }
    /* 森林演示里原始的 P、S、T 三棵树也要释放（它们是另一份内存） */
    FreeGTree(P);
    FreeGTree(S);
    FreeGTree(T);
    /* 注意：bt 转出来的 roots[0] 是独立的内存，和原树没关系；
     * 所以原树 root 和 roots[0] 都要单独释放。 */
    printf("全部释放完毕。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
