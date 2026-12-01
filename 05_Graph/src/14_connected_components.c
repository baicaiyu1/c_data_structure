/*
 * ============================================================
 * 14_connected_components.c —— 连通性：连通分量、强连通分量
 * ============================================================
 *
 * 【先把几个"连通"的概念分清楚，这是 408 选择题的重灾区】
 *
 *  【无向图】
 *    · 连通：两个顶点之间有路径，就叫"这两个点连通"。
 *    · 连通图：任意两个顶点都连通。
 *    · 连通分量：无向图的【极大连通子图】。"极大"的意思是
 *      "再加一个顶点就不连通了"，也就是一个"独立的岛"。
 *      连通图的连通分量个数 = 1。
 *
 *  【有向图】
 *    · 强连通：u 能到 v，且 v 也能到 u（双向可达）。
 *    · 强连通图：任意两个顶点都强连通。
 *    · 强连通分量（SCC）：有向图的【极大强连通子图】。
 *    · 另外还有两个弱一点的概念（408 偶尔考）：
 *        - 弱连通：把有向边当成无向边之后，图是连通的
 *        - 单向连通：任意两点 u,v，至少有一个能到另一个
 *
 * 【生活比喻：城市之间的高铁 vs 单行道】
 *   · 无向图就像"双向公路"：A 能到 B，B 也能到 A。
 *     连通分量 = 一张互通的公路网，网和网之间没有路。
 *   · 有向图就像"单行道"：A 能开去 B，但 B 回不来。
 *     强连通分量 = 一小片区域，区域里任意两点都能互相绕到（像一个环岛群）。
 *   例：A→B→C→A 构成一个强连通分量；如果 C→D 但 D 没有回到 A 的路，
 *       那么 D 自己单独一个分量。
 *
 * 【怎么求无向图的连通分量？—— 数"起几次 DFS"】
 * 外层 for 循环遍历每个顶点：如果没访问过，就以它为起点做一次 DFS/BFS，
 * 把能走到的全标记上。走完这一趟 = 找到了一个连通分量。
 * 外层循环总共"真正起 DFS"的次数，就是连通分量个数。
 *
 * 【怎么求有向图的强连通分量？】
 * 方法一（本文件用的，好理解但慢）：对每个顶点 u 做一次 DFS，得到它能到达的
 *   集合 reach[u][*]。如果 u 能到 v 且 v 也能到 u，两者就在同一个 SCC。
 *   复杂度 O(n·(n+e))。n 小的时候完全够用，手推也能用这个方法。
 * 方法二（408 常考名字）：Kosaraju 算法 —— 正图 DFS 求完成时间，
 *   按完成时间逆序在反图上 DFS，每次 DFS 得到一个 SCC。O(n+e)。
 * 方法三：Tarjan 算法 —— 一次 DFS 用 dfn/low 求 SCC。O(n+e)。
 *
 * 【本文件包含】
 *   ① 建立一张【不连通】的无向图，求连通分量个数，并列出每个分量的顶点
 *   ② 判断无向图是否连通
 *   ③ 建立一张有向图，用"互相可达"的方法求强连通分量
 *   ④ 打印强连通分量，并统计个数
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 14_connected_components.c -o 14_connected_components.exe
 *   ./14_connected_components.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

#define MAXV 100

/* ============================================================
 * 一、邻接表（通用）
 * ============================================================ */
typedef struct EdgeNode {
    int adjvex;
    struct EdgeNode *next;
} EdgeNode;

typedef struct {
    char data;
    EdgeNode *first;
} VNode;

typedef struct {
    VNode vex[MAXV];
    int vexnum;
    int arcnum;
} ALGraph;

int AddEdge(ALGraph *G, int u, int v)
{
    EdgeNode *e = (EdgeNode *)malloc(sizeof(EdgeNode));
    if (e == NULL) {
        return 0;
    }
    e->adjvex = v;
    e->next = G->vex[u].first;
    G->vex[u].first = e;
    return 1;
}

void InitGraph(ALGraph *G, int n)
{
    G->vexnum = n;
    G->arcnum = 0;
    for (int i = 0; i < n; i++) {
        G->vex[i].data = 'A' + i;
        G->vex[i].first = NULL;
    }
}

void FreeGraph(ALGraph *G)
{
    for (int i = 0; i < G->vexnum; i++) {
        EdgeNode *p = G->vex[i].first;
        while (p != NULL) {
            EdgeNode *n = p->next;
            free(p);
            p = n;
        }
        G->vex[i].first = NULL;
    }
}

void PrintGraph(const ALGraph *G, const char *title)
{
    printf("%s\n", title);
    for (int i = 0; i < G->vexnum; i++) {
        printf("  %c: ", G->vex[i].data);
        for (EdgeNode *p = G->vex[i].first; p != NULL; p = p->next) {
            printf("%c ", G->vex[p->adjvex].data);
        }
        printf("\n");
    }
    printf("\n");
}

/* ============================================================
 * 二、无向图的连通分量
 * ============================================================ */

/*
 * DFS_Mark —— 从 v 出发做 DFS，把能到达的点全部标记为 comp
 * 参数：G、v、comp[]（记录每个点属于哪个分量）、cid（分量编号）、visited[]
 *
 * 这里 comp[] 有两个作用：
 *   · 当 visited 用（0 表示没访问过）
 *   · 顺便记住"这个点属于第几个分量"，方便最后分组打印
 */
void DFS_Mark(const ALGraph *G, int v, int comp[], int cid)
{
    comp[v] = cid;
    for (EdgeNode *p = G->vex[v].first; p != NULL; p = p->next) {
        if (comp[p->adjvex] == 0) {
            DFS_Mark(G, p->adjvex, comp, cid);
        }
    }
}

/*
 * CountComponentsUDG —— 求无向图的连通分量
 * 返回：分量个数
 *
 * 【算法】
 *   cid = 0
 *   for v in 0..n-1:
 *       if comp[v] == 0:        ← 这个点还没被任何分量收编
 *           cid++
 *           DFS_Mark(v, cid)    ← 一趟 DFS 把整个岛都收编
 *   返回 cid
 *
 * 【为什么这样对？】
 * 一趟 DFS 从 v 出发能走到的所有点，恰好就是 v 所在的极大连通子图
 * （再往外一步就没有边了，所以"极大"）。
 * 每个岛只会被第一次遇到的点触发一次 DFS，所以 cid 最终就是岛的数量。
 */
int CountComponentsUDG(const ALGraph *G, int comp[])
{
    int n = G->vexnum;
    int cid = 0;

    for (int i = 0; i < n; i++) {
        comp[i] = 0;
    }

    for (int i = 0; i < n; i++) {
        if (comp[i] == 0) {
            cid++;
            DFS_Mark(G, i, comp, cid);
        }
    }
    return cid;
}

/*
 * PrintComponents —— 按分量分组打印
 */
void PrintComponents(const ALGraph *G, const int comp[], int cid)
{
    printf("连通分量个数 = %d\n", cid);
    for (int c = 1; c <= cid; c++) {
        printf("  第 %d 个分量：{ ", c);
        for (int i = 0; i < G->vexnum; i++) {
            if (comp[i] == c) {
                printf("%c ", G->vex[i].data);
            }
        }
        printf("}\n");
    }
    printf("\n");
}

/* ============================================================
 * 三、有向图的强连通分量
 * ============================================================ */

/*
 * ReachFrom —— 从 s 出发做 DFS，把 s 能到达的所有点标记在 reach[] 里
 *
 * 注意：这里 reach[s] = 1，因为"自己到自己"按 0 条边算可达。
 * 求强连通分量时，"u 能到 v 且 v 能到 u" 用的就是这个可达关系。
 */
void ReachFrom(const ALGraph *G, int s, int reach[])
{
    reach[s] = 1;
    for (EdgeNode *p = G->vex[s].first; p != NULL; p = p->next) {
        if (!reach[p->adjvex]) {
            ReachFrom(G, p->adjvex, reach);
        }
    }
}

/*
 * StrongComponents —— 求有向图的强连通分量
 * 参数：G、scc[]（输出：每个点属于哪个 SCC，从 1 开始编号）
 * 返回：SCC 个数
 *
 * 【算法（暴力但直观）】
 *   ① 对每个点 u，做一次 DFS，得到 reach[u][*]（u 能到谁）
 *      总复杂度 O(n·(n+e))
 *   ② 遍历每个还没分组的点 u：
 *        新开一个分量 cid++
 *        把所有满足 "reach[u][v] && reach[v][u]" 的未分组点 v 都归入 cid
 *
 * 【为什么"互相可达"就等价于"在同一个强连通分量"？】
 * 强连通分量要求"任意两点互相可达"。如果 u 和 v 互相可达，它们一定
 * 在同一个极大强连通子图里（因为可以通过 u、v 中转）。
 * 而"极大性"由"遍历所有点"这个动作保证。
 *
 * 【注意】这个方法求出的分组是【正确】的，只是时间复杂度比 Kosaraju 高。
 * 408 考试如果只给 6~8 个点让你手推，用这个方法最稳。
 */
int StrongComponents(const ALGraph *G, int scc[])
{
    int n = G->vexnum;
    static int reach[MAXV][MAXV];
    int cid = 0;

    /* ① 求可达矩阵 */
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            reach[i][j] = 0;
        }
        ReachFrom(G, i, reach[i]);
    }

    printf("可达矩阵（行 = 从谁出发，列 = 能到谁）：\n      ");
    for (int j = 0; j < n; j++) {
        printf("%3c", G->vex[j].data);
    }
    printf("\n");
    for (int i = 0; i < n; i++) {
        printf("  %c | ", G->vex[i].data);
        for (int j = 0; j < n; j++) {
            printf("%3d", reach[i][j]);
        }
        printf("\n");
    }
    printf("\n");

    /* ② 按"互相可达"分组 */
    for (int i = 0; i < n; i++) {
        scc[i] = 0;
    }

    for (int u = 0; u < n; u++) {
        if (scc[u] != 0) {
            continue;               /* 已经分组了，跳过 */
        }
        cid++;
        for (int v = 0; v < n; v++) {
            if (scc[v] == 0 && reach[u][v] && reach[v][u]) {
                scc[v] = cid;
            }
        }
    }
    return cid;
}

/* ============================================================
 * 四、测试
 * ============================================================ */
int main(void)
{
    ALGraph U, D;
    int comp[MAXV], scc[MAXV];
    int cid, scid;

    printf("##################################################\n");
    printf("#   连通分量 与 强连通分量                        #\n");
    printf("##################################################\n\n");

    /* ================= 1. 无向图：三个岛 ================= */
    /*
     * 图（8 个顶点，故意分成 3 块）：
     *   A—B—C   （A、C 通过 B 相连）
     *   D—E
     *   F—G—H
     * 边：(A,B) (B,C) (D,E) (F,G) (G,H)
     */
    InitGraph(&U, 8);
    AddEdge(&U, 0, 1); AddEdge(&U, 1, 0);
    AddEdge(&U, 1, 2); AddEdge(&U, 2, 1);
    AddEdge(&U, 3, 4); AddEdge(&U, 4, 3);
    AddEdge(&U, 5, 6); AddEdge(&U, 6, 5);
    AddEdge(&U, 6, 7); AddEdge(&U, 7, 6);
    U.arcnum = 5;

    PrintGraph(&U, "无向图 U（8 个顶点，5 条边）：");

    cid = CountComponentsUDG(&U, comp);
    PrintComponents(&U, comp, cid);

    printf("--- 再验证一个结论 ---\n");
    printf("  连通图的连通分量个数 = 1；\n");
    printf("  本题图不连通，所以分量个数 = %d > 1。\n", cid);
    printf("  连通分量个数 = 外层 for 循环里'真正起 DFS'的次数，记住这个技巧。\n\n");

    /* ================= 2. 有向图：强连通分量 ================= */
    /*
     * 图（6 个顶点）：
     *   A→B→C→A   （一个环，三点互相可达 → 一个 SCC）
     *   C→D
     *   D→E→D     （两点互相可达 → 一个 SCC）
     *   E→F
     *   F 没有出边（自己单独一个 SCC）
     *
     * 预期：3 个 SCC = {A,B,C} {D,E} {F}
     */
    InitGraph(&D, 6);
    AddEdge(&D, 0, 1);   /* A→B */
    AddEdge(&D, 1, 2);   /* B→C */
    AddEdge(&D, 2, 0);   /* C→A */
    AddEdge(&D, 2, 3);   /* C→D */
    AddEdge(&D, 3, 4);   /* D→E */
    AddEdge(&D, 4, 3);   /* E→D */
    AddEdge(&D, 4, 5);   /* E→F */
    D.arcnum = 7;

    PrintGraph(&D, "有向图 D（6 个顶点，7 条弧）：");

    scid = StrongComponents(&D, scc);

    printf("强连通分量个数 = %d\n", scid);
    for (int c = 1; c <= scid; c++) {
        printf("  第 %d 个强连通分量：{ ", c);
        for (int i = 0; i < D.vexnum; i++) {
            if (scc[i] == c) {
                printf("%c ", D.vex[i].data);
            }
        }
        printf("}\n");
    }
    printf("\n");

    printf("--- 逐项核对 ---\n");
    printf("  A、B、C：A→B→C→A 能绕回来 → 互相可达 → 同一个 SCC\n");
    printf("  D、E  ：D→E→D 能绕回来     → 互相可达 → 同一个 SCC\n");
    printf("  F     ：走进去出不来       → 单独一个 SCC\n");
    printf("  ★ 注意：A 能到 F，但 F 回不到 A，所以 F 不在 A 的分量里。\n");
    printf("  ★ 强连通只看'能不能互相绕回来'，不看距离远近。\n\n");

    printf("--- 三种求 SCC 的算法 ---\n");
    printf("  ① 暴力互相可达（本文件）：O(n·(n+e))，好理解，适合手推\n");
    printf("  ② Kosaraju：正图 DFS 记完成时间，反图按完成时间逆序 DFS，O(n+e)\n");
    printf("  ③ Tarjan：一次 DFS 维护 dfn/low，O(n+e)，最常用\n");
    printf("  408 选择题常问'SCC 个数'，给个 5~8 个点的小图，用①手推最快。\n\n");

    FreeGraph(&U);
    FreeGraph(&D);
    printf("内存已释放。\n");

    return 0;
}
