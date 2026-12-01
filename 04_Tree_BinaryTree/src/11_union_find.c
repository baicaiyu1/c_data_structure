/*
 * ============================================================
 * 11_union_find.c —— 并查集（Union-Find / 不相交集合）
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 并查集是一种"只管两件事"的数据结构：
 *   ① 查（Find）：你属于哪个帮派？
 *   ② 并（Union）：把两个帮派合并成一个。
 *
 * 它不支持"删除"、不支持"修改"、不支持"遍历"，
 * 但就这两件事，它做得快到几乎 O(1)。
 *
 * 【生活比喻：认大哥】
 * 想象一个江湖，每个人只记住"我的大哥是谁"（不一定记住帮主）。
 *   查帮派：一路问上去"你大哥是谁"，问到最后那个"没有大哥"的人，就是帮主。
 *   并帮派：让 A 帮的帮主认 B 帮的帮主当大哥，两个帮就合成一个了。
 *
 * 这就是【双亲表示法】的树！每棵树就是一个帮派，
 * 树根就是帮主（它的 parent 指向自己或者 -1）。
 *
 * 【为什么用树？】
 * 因为"判断两个人是不是一个帮"只需比较"帮主是不是同一个人"。
 * 而"合并两个帮"只需把一棵树的根挂到另一棵树的根下面，一步搞定。
 *
 * 【两个优化，必须都写】
 *   ① 路径压缩（Path Compression）：查帮主的时候，顺手把一路上所有人的
 *      大哥都改成帮主。下次再查，一步到位。
 *   ② 按秩合并（Union by Rank）：合并时让"矮的树"挂到"高的树"下，
 *      避免树越来越高退化成链表。
 *
 * 这两个优化一起用，操作的时间复杂度是 O(α(n))，
 * α 是阿克曼函数的反函数，增长极慢，n 在 10^600 以内 α(n) ≤ 4。
 * 所以实际可以认为就是 O(1)（近似常数）。
 *
 * 【应用】
 *   - 求无向图的连通分量个数
 *   - Kruskal 最小生成树（判断加边会不会成环）
 *   - 判断"朋友圈"、"亲戚关系"、"网络连通性"
 *
 * 编译运行：
 *   gcc -std=c99 -Wall -Wextra 11_union_find.c -o 11_union_find.exe
 *   ./11_union_find.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

#define MAXV 100

/*
 * UFSet —— 并查集
 *
 * parent[i] ：i 的双亲。
 *             【重要约定】如果 i 是树根，parent[i] = i（自己指向自己）。
 *             很多教材写 -1，两种都行，但"指向自己"写起来更统一，
 *             不用特判 -1，本文件采用这种写法。
 * rank[i]   ：以 i 为根的树的"秩"（高度的一个上界），用于按秩合并。
 * n         ：元素个数，编号 0 ~ n-1。
 */
typedef struct {
    int parent[MAXV];
    int rank[MAXV];
    int n;
} UFSet;

/* ============================================================
 * 一、初始化
 * ============================================================ */

/*
 * InitUF —— 初始化 n 个元素，每个元素自成一个集合
 * 参数：u、n
 * 返回：1 成功，0 失败
 *
 * 【关键】parent[i] = i 表示"我是我自己的老大"，也就是一棵单结点树。
 * rank 全部为 0（单结点树高度为 0，或者说秩为 0）。
 */
int InitUF(UFSet *u, int n)
{
    if (n <= 0 || n > MAXV) {
        printf("  [错误] 元素个数必须在 1 ~ %d 之间\n", MAXV);
        return 0;
    }

    u->n = n;
    for (int i = 0; i < n; i++) {
        u->parent[i] = i;            /* 自己指向自己 = 自己是根 */
        u->rank[i] = 0;
    }
    return 1;
}

/* ============================================================
 * 二、Find：查帮主
 * ============================================================ */

/*
 * Find —— 查 x 所在集合的"代表元"（树根、帮主）
 * 参数：u、x
 * 返回：根的下标
 *
 * 【最朴素的版本】
 *   while (parent[x] != x) x = parent[x];
 *   return x;
 * 一路问上去，直到某个人"自己指向自己"，那个人就是根。
 *
 * 【问题】如果树退化成一条链（1->2->3->...->n），
 * 查一次就要走 n 步，太慢。
 *
 * 【改进：路径压缩】
 * 查完之后，把这条链上【所有结点】的 parent 都直接改成根。
 * 下次再查，一步就能到。
 *
 * 【递归写法（最简洁，教材常用）】
 *   if (parent[x] != x)
 *       parent[x] = Find(parent, parent[x]);   ← 注意把结果赋回去！
 *   return parent[x];
 *
 * 这一行赋值就是"路径压缩"的全部秘密：
 * 递归返回根之后，顺手把 x 的 parent 改成根。
 * 由于递归是"从下往上"返回的，所以整条路径上的每个结点都会被改。
 *
 * 【走查】链 0->1->2->3（3 是根）
 *   Find(0)：
 *     parent[0]=1 != 0 → 递归 Find(1)
 *       parent[1]=2 != 1 → 递归 Find(2)
 *         parent[2]=3 != 2 → 递归 Find(3)
 *           parent[3]=3 == 3 → 返回 3
 *         parent[2] = 3（本来就是）；返回 3
 *       parent[1] = 3   ← 压缩！
 *     parent[0] = 3     ← 压缩！
 *   返回 3
 *   从此 0 和 1 的 parent 都直接是 3 了。
 */
int Find(UFSet *u, int x)
{
    if (x < 0 || x >= u->n) {
        return -1;
    }

    if (u->parent[x] != x) {
        u->parent[x] = Find(u, u->parent[x]);    /* 递归 + 压缩 */
    }
    return u->parent[x];
}

/*
 * FindIter —— Find 的【非递归】版本（考试爱考这个写法）
 * 参数：u、x
 * 返回：根
 *
 * 【两趟扫描法】
 *   第一趟：顺着 parent 一路往上，找到根
 *   第二趟：再从 x 出发往上走一遍，把路径上每个结点的 parent 改成根
 *
 * 【为什么需要两趟？】因为第一趟走完你才知道根是谁，
 * 第二趟才能把它填进去。也可以借助一个辅助数组记录路径，
 * 但两趟扫描不需要额外空间（O(1) 空间）。
 */
int FindIter(UFSet *u, int x)
{
    if (x < 0 || x >= u->n) {
        return -1;
    }

    int root = x;
    /* 第一趟：找根 */
    while (u->parent[root] != root) {
        root = u->parent[root];
    }

    /* 第二趟：压缩路径 */
    int cur = x;
    while (u->parent[cur] != root) {
        int next = u->parent[cur];      /* 先记下原来的父亲 */
        u->parent[cur] = root;          /* 直接改成根 */
        cur = next;
    }

    return root;
}

/* ============================================================
 * 三、Union：合并两个集合
 * ============================================================ */

/*
 * Union —— 合并 x 和 y 所在的集合
 * 参数：u、x、y
 * 返回：1 表示真的合并了（原来不在一个集合）；0 表示本来就在一起
 *
 * 【为什么返回值有意义？】
 * 在 Kruskal 算法里，"加入一条边"之前必须判断这条边的两个端点
 * 是否已经连通。返回 0 就说明"已经连通，这条边会成环，必须跳过"。
 *
 * 【按秩合并】
 *   - 如果 rank[rx] < rank[ry]，让 rx 挂到 ry 下面（矮的挂高的）
 *   - 如果 rank[rx] > rank[ry]，让 ry 挂到 rx 下面
 *   - 如果相等，随便挂，但要把新的根的 rank +1（因为树高增加了 1）
 *
 * 【为什么"矮的挂高的"能保持树矮？】
 * 假设 A 高 3，B 高 1。若让 A 挂到 B 下，新树高 = 1+3 = 4；
 * 若让 B 挂到 A 下，新树高 = max(3, 1+1) = 3。
 * 显然后者更矮。树越矮，Find 越快。
 */
int Union(UFSet *u, int x, int y)
{
    int rx = Find(u, x);
    int ry = Find(u, y);

    if (rx == -1 || ry == -1) {
        return 0;
    }
    if (rx == ry) {
        return 0;                    /* 本来就是一家人 */
    }

    /* 按秩合并：让秩小的树挂到秩大的树下 */
    if (u->rank[rx] < u->rank[ry]) {
        u->parent[rx] = ry;
    } else if (u->rank[rx] > u->rank[ry]) {
        u->parent[ry] = rx;
    } else {
        u->parent[ry] = rx;          /* 一样高，随便挂 */
        u->rank[rx]++;               /* 新树高了一层，秩 +1 */
    }

    return 1;
}

/* ============================================================
 * 四、辅助功能
 * ============================================================ */

/*
 * CountSets —— 统计当前有几个集合（几棵树）
 * 参数：u
 * 返回：集合个数
 *
 * 【方法】数一数有几个结点的 parent 指向自己（即几个根）。
 */
int CountSets(UFSet *u)
{
    int cnt = 0;
    for (int i = 0; i < u->n; i++) {
        if (u->parent[i] == i) {
            cnt++;
        }
    }
    return cnt;
}

/*
 * PrintUF —— 打印 parent 数组，看清结构
 * 参数：u、标题
 * 返回：无
 */
void PrintUF(UFSet *u, const char *title)
{
    printf("  %s\n", title);
    printf("    元素 :");
    for (int i = 0; i < u->n; i++) {
        printf("%3d", i);
    }
    printf("\n    parent:");
    for (int i = 0; i < u->n; i++) {
        printf("%3d", u->parent[i]);
    }
    printf("\n    rank  :");
    for (int i = 0; i < u->n; i++) {
        printf("%3d", u->rank[i]);
    }
    printf("\n");
}

/*
 * PrintSets —— 把每个集合的成员列出来
 * 参数：u
 * 返回：无
 *
 * 【做法】对每个元素求根，然后按根分组打印。
 * 这是 O(n^2) 的笨办法（因为要两两比较），但演示够了。
 * 真要高效，可以开一个"根 -> 成员链表"的辅助结构。
 */
void PrintSets(UFSet *u)
{
    int printed[MAXV] = {0};

    for (int i = 0; i < u->n; i++) {
        int r = Find(u, i);
        if (printed[r]) {
            continue;
        }
        printed[r] = 1;

        printf("    集合（根 = %d）：", r);
        for (int j = 0; j < u->n; j++) {
            if (Find(u, j) == r) {
                printf("%d ", j);
            }
        }
        printf("\n");
    }
}

/* ============================================================
 * 五、测试
 * ============================================================ */
int main(void)
{
    UFSet u;

    printf("========== 并查集（Union-Find）==========\n\n");

    /* ---------- 1. 初始化 ---------- */
    printf("【1】初始化 10 个元素（编号 0~9），每个自成一个集合\n");
    if (!InitUF(&u, 10)) {
        return 1;
    }
    PrintUF(&u, "初始状态：");
    printf("  当前集合个数 = %d\n\n", CountSets(&u));

    /* ---------- 2. 逐步合并 ---------- */
    printf("【2】逐步执行 Union 操作\n");

    int edges[][2] = {
        {0, 1}, {2, 3}, {4, 5}, {6, 7}, {8, 9},   /* 先两两配对，形成 5 个二人组 */
        {0, 2}, {4, 6},                            /* 再把小组并成大组 */
        {0, 4}                                     /* 最后并成一个大帮派 */
    };
    int edgeN = (int)(sizeof(edges) / sizeof(edges[0]));

    for (int i = 0; i < edgeN; i++) {
        int a = edges[i][0];
        int b = edges[i][1];
        int merged = Union(&u, a, b);

        printf("  Union(%d, %d) → %s，当前集合数 = %d\n",
               a, b, merged ? "真的合并了" : "本来就在一起", CountSets(&u));
    }
    printf("\n");

    PrintUF(&u, "合并之后：");
    printf("\n");

    printf("【3】现在有哪些集合：\n");
    PrintSets(&u);
    printf("\n");

    /* ---------- 3. 查两个元素是否同集合 ---------- */
    printf("【4】查询操作\n");
    int pairs[][2] = {{0, 9}, {0, 5}, {3, 7}, {2, 8}};
    for (int i = 0; i < 4; i++) {
        int a = pairs[i][0], b = pairs[i][1];
        printf("  %d 和 %d 是否同一个集合？%s（根分别是 %d、%d）\n",
               a, b, (Find(&u, a) == Find(&u, b)) ? "是" : "否",
               Find(&u, a), Find(&u, b));
    }
    printf("\n");

    /* ---------- 4. 路径压缩的效果 ---------- */
    printf("【5】路径压缩的效果（手工构造一条长链来看）\n");

    UFSet c;
    InitUF(&c, 10);
    /* 手工造一条链：9 -> 8 -> 7 -> 6 -> 5 -> 4（4 是根） */
    c.parent[9] = 8;
    c.parent[8] = 7;
    c.parent[7] = 6;
    c.parent[6] = 5;
    c.parent[5] = 4;
    PrintUF(&c, "压缩前：");

    printf("  现在执行 Find(9)，它会一路往上找到根 4\n");
    int r9 = Find(&c, 9);
    printf("  Find(9) 返回 %d\n", r9);
    PrintUF(&c, "压缩后：");
    printf("  （9、8、7、6、5 的 parent 全部变成了 4，一条长链被压成了一层）\n\n");

    /* ---------- 5. 非递归版 Find 的正确性 ---------- */
    printf("【6】递归版与非递归版 Find 结果对比\n");
    for (int i = 0; i < u.n; i++) {
        int a = Find(&u, i);
        int b = FindIter(&u, i);
        printf("  Find(%d)：递归 = %d，迭代 = %d  %s\n",
               i, a, b, (a == b) ? "√" : "×");
    }
    printf("\n");

    /* ---------- 6. 应用：连通分量 ---------- */
    printf("【7】应用：用并查集数无向图的连通分量\n");
    printf("  图有 6 个顶点，边：(0,1) (1,2) (3,4)\n");
    printf("  顶点 5 是孤立的。\n");

    UFSet g;
    InitUF(&g, 6);
    Union(&g, 0, 1);
    Union(&g, 1, 2);
    Union(&g, 3, 4);

    printf("  连通分量个数 = %d\n", CountSets(&g));
    printf("  各分量：\n");
    PrintSets(&g);
    printf("  （{0,1,2}、{3,4}、{5} 共 3 个分量）\n\n");

    /* ---------- 7. 应用：Kruskal 判环 ---------- */
    printf("【8】应用：Kruskal 里判断『加这条边会不会成环』\n");
    printf("  做法：按权值从小到大扫边，若两端【不在同一集合】，就加这条边并合并；\n");
    printf("        若已经在同一集合，说明加了会成环，跳过。\n\n");

    /*
     * 一个 4 顶点的小图，边按权值排好序：
     *   (0,1,1) (2,3,2) (1,2,3) (0,3,4)
     * 前三条会全部被选（形成 3 条边、4 个顶点的生成树），第四条成环被拒。
     */
    UFSet k;
    InitUF(&k, 4);
    int kEdges[][3] = {{0, 1, 1}, {2, 3, 2}, {1, 2, 3}, {0, 3, 4}};
    int totalW = 0, chosen = 0;

    for (int i = 0; i < 4; i++) {
        int a = kEdges[i][0], b = kEdges[i][1], w = kEdges[i][2];
        if (Union(&k, a, b)) {
            printf("  选边 (%d,%d) 权=%d  → 加入生成树\n", a, b, w);
            totalW += w;
            chosen++;
        } else {
            printf("  选边 (%d,%d) 权=%d  → 两端已连通，加了会成环，跳过\n", a, b, w);
        }
        if (chosen == 3) {
            printf("  已经选够 n-1 = 3 条边，生成树完成\n");
            break;
        }
    }
    printf("  最小生成树总权值 = %d\n\n", totalW);

    /* ---------- 8. 复杂度总结 ---------- */
    printf("【9】复杂度\n");
    printf("  只用路径压缩：均摊 O(log n)\n");
    printf("  只用按秩合并：O(log n)\n");
    printf("  两个都用  ：O(α(n))，α 是反阿克曼函数，≤ 4，可视为常数\n");
    printf("  空间：O(n)，就是 parent 和 rank 两个数组\n\n");

    printf("========== 演示结束 ==========\n");
    return 0;
}
