/*
 * ============================================================
 * 15_best_merge_tree.c —— 最佳归并树（哈夫曼树思想）
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 外部排序的最后一步是"把 m 个归并段多路归并成一个"。
 * 但归并的**顺序**是可以设计的，不同顺序的 I/O 总量差别巨大。
 * 最佳归并树就是用来求"最省 I/O 的归并顺序"的。
 *
 * 【问题的抽象】
 *   有 m 个归并段，长度分别是 w1, w2, ..., wm（单位：记录条数）。
 *   每次把 k 个段合并成一个新段，代价 = 这 k 个段的长度之和
 *   （因为要把这 k 段的每条记录都读一遍、写一遍）。
 *   问：怎么安排合并顺序，让总代价最小？
 *
 * 【答案：哈夫曼算法】
 *   每次挑**最短的 k 个段**先合并。
 *   这和第 6 章"哈夫曼树"的贪心策略一模一样：
 *   让短的段待在树的低层（参与合并的次数少），长的段待在高层（参与次数少）。
 *   因为每个段的长度会乘上"它参与的合并次数"（也就是它在树中的深度），
 *   短的乘小系数、长的乘大系数，总和自然最小。
 *
 * 生活比喻：
 *   你有 9 摞书要搬上书架顶层，每次只能搬 2 摞（k=2），
 *   搬动的总重量 = 每次搬的那几摞的重量和。
 *   聪明做法：先搬两摞最轻的合成一摞……
 *   跟"合并果子"那道经典题完全一样。
 *
 * 【WPL 是什么？I/O 怎么算？】
 *   把归并过程画成一棵树：
 *     叶子 = 初始归并段，权值 = 段长
 *     内部结点 = 一次合并，权值 = 合并后段的长度 = 孩子权值之和
 *   树的**带权路径长度 WPL** = 所有内部结点权值之和
 *                          = 所有合并操作"写出去"的记录总数
 *   而每次合并既要读又要写，所以：
 *     **总 I/O 次数 = 2 × WPL**
 *   （有的书写"总读写次数 = WPL + WPL"，是一回事。）
 *
 * 【虚段（补零）是怎么回事？（最容易漏的考点）】
 *   k 路归并的哈夫曼树必须是"严格 k 叉树"：
 *   每个内部结点恰好有 k 个孩子。
 *   一棵严格 k 叉树有一个必须满足的关系：
 *     (叶子数 - 1) 能被 (k - 1) 整除，即 (m - 1) % (k - 1) == 0
 *
 *   为什么？设内部结点数为 I，则总结点数 = m + I；
 *   另一方面，严格 k 叉树的边数 = k × I = 结点数 - 1 = m + I - 1，
 *   所以 (k-1) × I = m - 1，即 m - 1 必须是 (k-1) 的倍数。
 *
 *   如果不满足怎么办？
 *   **补若干个长度为 0 的"虚段"**，凑够为止。
 *   虚段权值为 0，不影响 WPL，但让树变成严格 k 叉树，算法才能顺利进行。
 *
 *   补几个？设 r = (m - 1) % (k - 1)，
 *     若 r == 0，补 0 个；
 *     若 r != 0，补 (k - 1) - r 个。
 *
 *   例：k = 3，m = 8 → (8-1) % 2 = 1 → 补 (3-1)-1 = 1 个虚段，变成 9 个。
 *   例：k = 2，m = 9 → (9-1) % 1 = 0 → 不用补（二路归并永远不用补）。
 *
 * 【本文件做两件事】
 *   ① k = 2、9 个归并段：看经典的最佳归并树
 *   ② k = 3、8 个归并段：演示"补虚段"的过程
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 15_best_merge_tree.c -o 15_best_merge_tree.exe
 *   ./15_best_merge_tree.exe
 * ============================================================
 */

#include <stdio.h>

/* ============================================================
 * 一、数据结构
 * ============================================================ */

#define MAXK   6      /* 最大路数 */
#define MAXN   128    /* 结点池最大容量 */

/*
 * Node —— 归并树的一个结点
 *
 * weight —— 权值：叶子是"归并段长度"，内部结点是"合并后的长度"
 * nch    —— 孩子个数（叶子为 0，内部结点为 k）
 * ch     —— 孩子结点在 pool 里的下标
 * isLeaf —— 1 表示叶子（初始归并段），0 表示内部结点（一次合并）
 * segNo  —— 叶子的段编号（1 开始），内部结点为 0
 * dummy  —— 1 表示这是补出来的"虚段"（长度为 0）
 */
typedef struct {
    int weight;
    int nch;
    int ch[MAXK];
    int isLeaf;
    int segNo;
    int dummy;
} Node;

static Node pool[MAXN];    /* 结点池 */
static int poolSize = 0;   /* 已用结点数 */

/* ============================================================
 * 二、结点创建
 * ============================================================ */

/*
 * newNodeLeaf —— 创建一个叶子结点
 * 参数：w 权值；seg 段号；isDummy 是否虚段
 * 返回：结点下标
 */
static int newNodeLeaf(int w, int seg, int isDummy)
{
    int p = poolSize++;
    pool[p].weight = w;
    pool[p].nch = 0;
    pool[p].isLeaf = 1;
    pool[p].segNo = seg;
    pool[p].dummy = isDummy;
    return p;
}

/*
 * newNodeInternal —— 创建一个内部结点（代表一次合并）
 * 参数：kids 孩子下标数组；cnt 孩子个数；w 合并后的权值
 * 返回：结点下标
 */
static int newNodeInternal(const int kids[], int cnt, int w)
{
    int p = poolSize++;
    pool[p].weight = w;
    pool[p].nch = cnt;
    pool[p].isLeaf = 0;
    pool[p].segNo = 0;
    pool[p].dummy = 0;
    for (int i = 0; i < cnt; i++) {
        pool[p].ch[i] = kids[i];
    }
    return p;
}

/* ============================================================
 * 三、最佳归并树构造
 * ============================================================ */

/*
 * pickSmallestRoot —— 从"当前森林的根"里挑出权值最小的那个并删除
 *
 * 参数：
 *   roots —— 根结点下标数组
 *   cnt   —— 根的个数（指针，删除后会减 1）
 * 返回：被挑出的根的下标
 *
 * 【为什么要"删除"？】
 *   被选中的 k 个段合并成一个新段后，它们就不再是"独立的根"了，
 *   而是新段的孩子。所以要从根集合里拿掉。
 *
 * 【为什么不用堆？】
 *   m 一般很小（几十个），每次线性扫一遍完全够用，
 *   代码简单、零基础也看得懂。真要做到 O(m log m)，用最小堆即可。
 */
static int pickSmallestRoot(int roots[], int *cnt)
{
    int best = 0;    /* 目前找到的最小值在 roots 里的位置 */

    for (int i = 1; i < *cnt; i++) {
        if (pool[roots[i]].weight < pool[roots[best]].weight) {
            best = i;
        }
    }

    int node = roots[best];              /* 记下这个结点 */

    for (int i = best; i < *cnt - 1; i++) {   /* 后面的往前挪一格 */
        roots[i] = roots[i + 1];
    }
    (*cnt)--;                            /* 根少了一个 */

    return node;
}

/*
 * buildBestMergeTree —— 构造 k 路最佳归并树
 *
 * 参数：
 *   lens —— 各归并段的长度数组
 *   m    —— 归并段个数
 *   k    —— 归并路数
 * 返回：整棵树的根结点下标；失败返回 -1
 *
 * 【步骤】
 *   ① 算需要补几个虚段：r = (m-1) % (k-1)，不等于 0 就补 (k-1)-r 个
 *   ② 给每个真实段建叶子（权值 = 段长）
 *      给每个虚段建叶子（权值 = 0）
 *   ③ 把这些叶子都放进"根集合"
 *   ④ 反复：从根集合里取 k 个最小的，合成新结点，
 *      新结点的权值 = 这 k 个之和，把它放回根集合
 *   ⑤ 根集合只剩 1 个时结束，那就是整棵树的根
 *
 * 【为什么每轮取"最小的 k 个"就是最优？】
 *   这就是哈夫曼算法的贪心选择性质：
 *   权值小的结点应该离根远（层次深），但层次深意味着"参与合并次数多"，
 *   等等——这里要小心：叶子越深，参与合并的次数越多，它的权值就被乘得越大。
 *   所以要让**权值大的叶子尽量浅**，权值小的叶子可以深。
 *   贪心地"先合并小的"，就自动把小的推到深层去，正好符合要求。
 *   （严格证明用"交换论证"，考试不要求，记住结论即可。）
 */
static int buildBestMergeTree(const int lens[], int m, int k)
{
    /* ① 补虚段 */
    int dummy = 0;
    if ((m - 1) % (k - 1) != 0) {
        dummy = (k - 1) - (m - 1) % (k - 1);
    }

    printf("  归并段数 m = %d，路数 k = %d\n", m, k);
    printf("  (m-1) %% (k-1) = (%d-1) %% (%d-1) = %d\n", m, k, (m - 1) % (k - 1));
    printf("  需要补的虚段个数 = %d\n\n", dummy);

    /* ② 建叶子 */
    poolSize = 0;
    int roots[MAXN];
    int rootCnt = 0;

    for (int i = 0; i < m; i++) {
        roots[rootCnt++] = newNodeLeaf(lens[i], i + 1, 0);
    }
    for (int i = 0; i < dummy; i++) {
        roots[rootCnt++] = newNodeLeaf(0, 0, 1);
    }

    printf("  初始根集合（权值）：");
    for (int i = 0; i < rootCnt; i++) {
        if (pool[roots[i]].dummy) {
            printf("[虚段:0] ");
        } else {
            printf("[段%d:%d] ", pool[roots[i]].segNo, pool[roots[i]].weight);
        }
    }
    printf("\n\n");

    /* ④ 反复合并 */
    int round = 0;
    int wpl = 0;     /* 带权路径长度 = 所有内部结点权值之和 */

    while (rootCnt > 1) {

        round++;
        int kids[MAXK];
        int take = (rootCnt >= k) ? k : rootCnt;
        int sum = 0;

        /* 取 take 个最小的 */
        for (int i = 0; i < take; i++) {
            kids[i] = pickSmallestRoot(roots, &rootCnt);
            sum += pool[kids[i]].weight;
        }

        /* 建新结点 */
        int parent = newNodeInternal(kids, take, sum);
        roots[rootCnt++] = parent;
        wpl += sum;      /* 每次合并要把 sum 条记录写出去 */

        /* 打印这一步 */
        printf("  第 %d 次合并：", round);
        for (int i = 0; i < take; i++) {
            if (pool[kids[i]].dummy) {
                printf("虚段 ");
            } else if (pool[kids[i]].isLeaf) {
                printf("段%d(%d) ", pool[kids[i]].segNo, pool[kids[i]].weight);
            } else {
                printf("合并块(%d) ", pool[kids[i]].weight);
            }
            if (i < take - 1) {
                printf("+ ");
            }
        }
        printf("= %d", sum);
        if (take < k) {
            printf("   ← 不足 k 个！算法有问题");
        }
        printf("\n");

        /* 打印合并后剩下的根 */
        printf("           剩余根：");
        for (int i = 0; i < rootCnt; i++) {
            printf("%d ", pool[roots[i]].weight);
        }
        printf("\n");
    }

    printf("\n  WPL（所有合并代价之和） = %d\n", wpl);
    printf("  总 I/O 次数 = 2 × WPL = %d\n", 2 * wpl);

    return rootCnt == 1 ? roots[0] : -1;
}

/* ============================================================
 * 四、打印树的形状
 * ============================================================ */

/*
 * printTreeShape —— 递归打印树形结构
 *
 * 参数：p 当前结点；depth 当前深度（控制缩进）
 *
 * 打印成这样的形式，一眼能看出谁深谁浅：
 *   [121]
 *     [53]
 *       [24]
 *       [29]
 *         [12]
 *         [17]
 *     ...
 */
static void printTreeShape(int p, int depth)
{
    for (int i = 0; i < depth; i++) {
        printf("    ");
    }

    if (pool[p].isLeaf) {
        if (pool[p].dummy) {
            printf("虚段(0)\n");
        } else {
            printf("段%d(%d)\n", pool[p].segNo, pool[p].weight);
        }
    } else {
        printf("[%d]\n", pool[p].weight);
        for (int i = 0; i < pool[p].nch; i++) {
            printTreeShape(pool[p].ch[i], depth + 1);
        }
    }
}

/*
 * maxDepthOfLeaf —— 求每个叶子在树中的深度（用来验证"短的深、长的浅"）
 * 参数：p 结点；d 当前深度；depths 输出数组（按下标）
 */
static void maxDepthOfLeaf(int p, int d, int depths[])
{
    if (pool[p].isLeaf) {
        if (!pool[p].dummy) {
            depths[pool[p].segNo - 1] = d;
        }
        return;
    }
    for (int i = 0; i < pool[p].nch; i++) {
        maxDepthOfLeaf(pool[p].ch[i], d + 1, depths);
    }
}

/* ============================================================
 * 五、测试
 * ============================================================ */

/*
 * runCase —— 跑一个完整案例（建树 + 打印 + 验证）
 *
 * 参数：title 标题；lens 段长数组；m 段数；k 路数
 */
static void runCase(const char *title, const int lens[], int m, int k)
{
    printf("----------------------------------------------------------\n");
    printf("%s\n", title);
    printf("----------------------------------------------------------\n");

    printf("  各归并段长度：");
    for (int i = 0; i < m; i++) {
        printf("%d ", lens[i]);
    }
    printf("\n\n");

    poolSize = 0;
    int root = buildBestMergeTree(lens, m, k);
    if (root < 0) {
        printf("  建树失败\n\n");
        return;
    }

    printf("\n  树形（缩进表示层级，叶子是归并段）：\n");
    printTreeShape(root, 1);

    /* 验证"短的深、长的浅" */
    int depths[MAXN];
    for (int i = 0; i < MAXN; i++) {
        depths[i] = -1;
    }
    maxDepthOfLeaf(root, 0, depths);

    printf("\n  叶子深度：");
    for (int i = 0; i < m; i++) {
        printf("段%d(长%d,深%d) ", i + 1, lens[i], depths[i]);
    }
    printf("\n");
    printf("  → 长度短的段深度更大（参与更多次合并），长度长的段深度更小\n\n");
}

int main(void)
{
    printf("==========================================================\n");
    printf("        最佳归并树（哈夫曼树思想）演示\n");
    printf("==========================================================\n\n");

    /*
     * 案例一：二路归并，9 个归并段。
     * (9-1) % (2-1) = 0 → 不用补虚段。
     * 这是 408 教材上的经典例子。
     */
    int lens1[9] = {9, 30, 12, 18, 3, 17, 2, 6, 24};
    runCase("【案例一】k = 2，9 个归并段（不补虚段）", lens1, 9, 2);

    /*
     * 案例二：三路归并，8 个归并段。
     * (8-1) % (3-1) = 1 → 补 (3-1)-1 = 1 个虚段。
     */
    int lens2[8] = {9, 30, 12, 18, 3, 17, 2, 6};
    runCase("【案例二】k = 3，8 个归并段（补 1 个虚段）", lens2, 8, 3);

    /*
     * 案例三：四路归并，6 个归并段。
     * (6-1) % (4-1) = 5 % 3 = 2 → 补 3-2 = 1 个虚段。
     */
    int lens3[6] = {10, 20, 30, 40, 50, 60};
    runCase("【案例三】k = 4，6 个归并段（补 1 个虚段）", lens3, 6, 4);

    printf("==========================================================\n");
    printf("  结论：\n");
    printf("    1) 每次合并最短的 k 个段，总 I/O 最小（贪心 / 哈夫曼）\n");
    printf("    2) 严格 k 叉树要求 (m-1) %% (k-1) == 0，否则补虚段（长度 0）\n");
    printf("    3) 补虚段个数 = (k-1) - (m-1)%%(k-1)，整除时为 0\n");
    printf("    4) 总 I/O 次数 = 2 × WPL，WPL = 所有内部结点权值之和\n");
    printf("    5) 本质上就是「合并果子」：短的多合并几次，长的少合并几次\n");
    printf("==========================================================\n");

    return 0;
}
