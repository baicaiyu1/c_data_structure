/*
 * ============================================================
 * 09_dijkstra.c —— 单源最短路径：Dijkstra（迪杰斯特拉）算法
 * ============================================================
 *
 * 【问题：单源最短路径是什么？】
 * 给定一个带权图和一个起点 s，求 s 到【其余每个顶点】的最短路径长度。
 * "单源" = 只有一个起点；相对的"多源"是求任意两点之间的（用 Floyd）。
 *
 * 【生活比喻：从家出发，导航到全城每个地方的最短里程】
 * 你家是起点，城市里有若干路口，路口之间路程不同。
 * Dijkstra 的做法非常像"逐步扩张的势力范围"：
 *   已经确定最短距离的地方 = 已占领区（集合 S）
 *   还没确定的 = 待探索区
 * 每次从待探索区里挑"目前已知距离最近"的那个点，宣布它"定稿"，
 * 然后用它去修正邻居的距离。
 *
 * 【为什么"目前最近"就可以"定稿"？】
 * 因为所有边权都是【非负】的。如果从起点到 k 的当前最短是 10，
 * 那任何绕道别的点再到 k 的路径，长度只会 ≥ 10（绕路只会加，不会减）。
 * 所以 10 一定就是最终答案，可以放心定稿。
 *
 * 【反面：如果有负权边呢？】
 * 那"绕路"可能变短！10 可能被一条 -5 的边变成 5。
 * 这时"定稿"就错了，Dijkstra 会给出错误答案。
 * 本文件最后专门演示了一个反例（一定要看）。
 *
 * 【三个核心数组】
 *   dist[v]：当前已知的 s→v 最短距离（会不断变小）
 *   path[v]：v 的前驱（从谁走过来的），用于回溯路径
 *   S[v]   ：v 是否已"定稿"（在集合 S 里）
 *
 * 【复杂度】朴素实现 O(n^2)：外层 n 次，每次找 min O(n) + 松弛 O(n)。
 * 用优先队列（堆）可优化到 O((n+e) log n)。
 * 408 考试默认写朴素 O(n^2) 版本。
 *
 * 【本文件包含】
 *   ① 邻接矩阵存有向带权图（5 个顶点）
 *   ② Dijkstra 完整实现，每轮打印 dist/path/S 的变化表
 *   ③ 回溯打印每条最短路径
 *   ④ 【反例】有负权边时 Dijkstra 出错，并用枚举法验证正确答案
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 09_dijkstra.c -o 09_dijkstra.exe
 *   ./09_dijkstra.exe
 * ============================================================
 */

#include <stdio.h>

#define MAXV 100
#define INF  0x3f3f3f3f

typedef struct {
    char vex[MAXV];
    int  edge[MAXV][MAXV];
    int  vexnum;
    int  arcnum;
} MGraph;

/* ============================================================
 * 一、建图
 * ============================================================ */

/*
 * CreateGraph —— 5 个顶点的有向带权图（经典算例）
 *
 *       10        1
 *   A ─────→ B ─────→ C
 *   │ ╲      │        │
 *   │  ╲5    │2       │4
 *   │   ╲    ↓        ↓
 *   │     ─→ E        D
 *   │        ↑        │
 *   └────────┼────────┘
 *        7   │   6
 *
 * 八条弧：
 *   A→B 10, A→E 5, B→C 1, B→E 2,
 *   C→D 4, D→A 7, D→C 6, E→C 9
 *
 * 从 A 出发的正确答案：
 *   A: 0
 *   B: 10（直达）
 *   C: 11（A→B→C）
 *   D: 15（A→B→C→D）
 *   E: 5 （直达）
 */
void CreateGraph(MGraph *G)
{
    int i, j;

    G->vexnum = 5;
    G->arcnum = 8;

    for (i = 0; i < G->vexnum; i++) {
        G->vex[i] = 'A' + i;
    }

    for (i = 0; i < G->vexnum; i++) {
        for (j = 0; j < G->vexnum; j++) {
            G->edge[i][j] = (i == j) ? 0 : INF;
        }
    }

    int arcs[8][3] = {
        {0,1,10}, {0,4,5},
        {1,2,1},  {1,4,2},
        {2,3,4},
        {3,0,7},  {3,2,6},
        {4,2,9}
    };

    for (i = 0; i < G->arcnum; i++) {
        G->edge[arcs[i][0]][arcs[i][1]] = arcs[i][2];
    }
}

void PrintMatrix(const MGraph *G)
{
    printf("邻接矩阵：\n      ");
    for (int j = 0; j < G->vexnum; j++) {
        printf("%6c", G->vex[j]);
    }
    printf("\n");
    for (int i = 0; i < G->vexnum; i++) {
        printf("  %c | ", G->vex[i]);
        for (int j = 0; j < G->vexnum; j++) {
            if (G->edge[i][j] >= INF) {
                printf("%6s", "INF");
            } else {
                printf("%6d", G->edge[i][j]);
            }
        }
        printf("\n");
    }
    printf("\n");
}

/* ============================================================
 * 二、Dijkstra
 * ============================================================ */

/*
 * PrintDist —— 打印 dist 数组（INF 显示为 ∞）
 */
static void PrintDist(int d)
{
    if (d >= INF) {
        printf("∞");
    } else {
        printf("%d", d);
    }
}

/*
 * Dijkstra —— 求 s 到所有顶点的最短路径
 * 参数：G、s（起点）
 *
 * 【初始化】
 *   对所有 v：dist[v] = edge[s][v]（直达距离，没有直达就是 INF）
 *             path[v] = (dist[v] < INF) ? s : -1
 *   dist[s] = 0，S[s] = 1
 *
 * 【主循环，执行 n-1 次】（因为起点已经定稿，还剩 n-1 个）
 *   ① 在"未定稿"的点里找 dist 最小的 k
 *   ② S[k] = 1（定稿）
 *   ③ 用 k 松弛所有未定稿的邻居 w：
 *         if (dist[k] + edge[k][w] < dist[w]) {
 *             dist[w] = dist[k] + edge[k][w];
 *             path[w] = k;
 *         }
 *      "松弛"就是"如果我绕道 k 更近，就改用这条路"。
 *
 * 【为什么第 ① 步一定要在"未定稿"里找？】
 * 已经定稿的点，它的 dist 不会再变了，再选它没有意义，
 * 而且会让你重复处理同一个点。
 */
void Dijkstra(const MGraph *G, int s)
{
    int dist[MAXV];
    int path[MAXV];
    int S[MAXV] = {0};       /* 0 = 未定稿，1 = 已定稿 */

    /* ---------- 初始化 ---------- */
    for (int v = 0; v < G->vexnum; v++) {
        dist[v] = G->edge[s][v];
        path[v] = (dist[v] < INF) ? s : -1;
    }
    dist[s] = 0;
    path[s] = -1;
    S[s] = 1;

    printf("========== Dijkstra（起点 %c）==========\n\n", G->vex[s]);
    printf("初始状态：\n");
    printf("  S = { %c }\n", G->vex[s]);
    printf("  dist: ");
    for (int v = 0; v < G->vexnum; v++) {
        printf("%c=", G->vex[v]);
        PrintDist(dist[v]);
        printf("  ");
    }
    printf("\n\n");

    /* ---------- 主循环 ---------- */
    for (int round = 1; round < G->vexnum; round++) {

        /* ① 找未定稿中 dist 最小的 k */
        int k = -1;
        int minv = INF;
        for (int v = 0; v < G->vexnum; v++) {
            if (!S[v] && dist[v] < minv) {
                minv = dist[v];
                k = v;
            }
        }

        if (k == -1) {
            /* 剩下的点全都不可达，提前结束 */
            printf("  剩余顶点全部不可达，算法结束。\n");
            break;
        }

        /* ② 定稿 */
        S[k] = 1;

        printf("第 %d 轮：选中 %c（dist = %d）定稿\n", round, G->vex[k], minv);

        /* ③ 松弛 */
        int relaxed = 0;
        for (int w = 0; w < G->vexnum; w++) {
            if (!S[w] && G->edge[k][w] < INF) {
                int nd = dist[k] + G->edge[k][w];
                if (nd < dist[w]) {
                    printf("  松弛 %c→%c：", G->vex[k], G->vex[w]);
                    PrintDist(dist[w]);
                    printf(" → %d（%d+%d）\n", nd, dist[k], G->edge[k][w]);
                    dist[w] = nd;
                    path[w] = k;
                    relaxed = 1;
                }
            }
        }
        if (!relaxed) {
            printf("  （本轮没有可松弛的边）\n");
        }

        printf("  当前 dist: ");
        for (int v = 0; v < G->vexnum; v++) {
            printf("%c=", G->vex[v]);
            PrintDist(dist[v]);
            printf("  ");
        }
        printf("\n");
        printf("  当前 S   : {");
        for (int v = 0; v < G->vexnum; v++) {
            if (S[v]) {
                printf(" %c", G->vex[v]);
            }
        }
        printf(" }\n\n");
    }

    /* ---------- 输出最终结果 + 路径 ---------- */
    printf("========== 最终结果（起点 %c）==========\n", G->vex[s]);
    printf("  终点   最短距离   路径\n");
    for (int t = 0; t < G->vexnum; t++) {
        printf("   %c      ", G->vex[t]);
        if (dist[t] >= INF) {
            printf("∞          不可达\n");
            continue;
        }
        printf("%-9d ", dist[t]);

        /* 回溯 path[] 得到路径 */
        int stack[MAXV], top = 0;
        int cur = t;
        while (cur != -1) {
            stack[top++] = cur;
            cur = path[cur];
        }
        for (int k = top - 1; k >= 0; k--) {
            printf("%c", G->vex[stack[k]]);
            if (k > 0) {
                printf("→");
            }
        }
        printf("\n");
    }
    printf("\n");
}

/* ============================================================
 * 三、反例演示：有负权边时 Dijkstra 会错
 * ============================================================ */

/*
 * 反例图（4 个顶点，有向）：
 *   A→B 1
 *   A→C 2
 *   C→B -5      ← 负权边！
 *   B→D 1
 *
 * 真实最短路 A→D：
 *   A→C→B→D = 2 + (-5) + 1 = -2
 *
 * Dijkstra 会怎么做（起点 A）：
 *   ① dist: A=0, B=1, C=2, D=∞
 *   ② 选 B（dist=1）定稿，松弛 B→D：dist[D]=2
 *   ③ 选 C（dist=2）定稿，松弛 C→B：2-5 = -3，比 dist[B]=1 小，
 *      于是 dist[B] 被改成 -3 —— 但 B 已经定稿了，不会再拿它去更新 D！
 *   ④ 选 D（dist=2）定稿。
 *   结果 dist[D] = 2，而正确答案是 -2。错！
 *
 * 这就是 408 年年考的结论：**Dijkstra 不能处理负权边**。
 * 负权要用 Bellman-Ford（O(n·e)）或 SPFA。
 */
/*
 * DijkstraLoose —— 另一版 Dijkstra，专门用来演示"负权为什么会出错"
 *
 * 和上面那版的唯一区别：松弛时不检查 S[w]，也就是"连已定稿的点也去改它的 dist"。
 * 改完之后【不会再重新处理】那个点（因为它已经在 S 里了），
 * 所以错误会保留下来。
 *
 * 这一版更能说明问题：你能亲眼看到 dist[B] 被改成 -3，
 * 但 D 的值停在 2 不动 —— 因为 B 已经"定稿"了，不会再拿新值去更新别人。
 */
void DijkstraLoose(const MGraph *G, int s)
{
    int dist[MAXV];
    int path[MAXV];
    int S[MAXV] = {0};

    for (int v = 0; v < G->vexnum; v++) {
        dist[v] = G->edge[s][v];
        path[v] = (dist[v] < INF) ? s : -1;
    }
    dist[s] = 0;
    path[s] = -1;
    S[s] = 1;

    printf("Dijkstra（宽松版，允许改已定稿点的 dist）：\n");
    printf("  初始 dist: ");
    for (int v = 0; v < G->vexnum; v++) {
        printf("%c=", G->vex[v]);
        PrintDist(dist[v]);
        printf("  ");
    }
    printf("\n");

    for (int round = 1; round < G->vexnum; round++) {
        int k = -1, minv = INF;
        for (int v = 0; v < G->vexnum; v++) {
            if (!S[v] && dist[v] < minv) {
                minv = dist[v];
                k = v;
            }
        }
        if (k == -1) {
            break;
        }
        S[k] = 1;
        printf("  第 %d 轮：定稿 %c（dist=%d）\n", round, G->vex[k], dist[k]);

        for (int w = 0; w < G->vexnum; w++) {
            if (G->edge[k][w] < INF && dist[k] + G->edge[k][w] < dist[w]) {
                printf("      松弛 %c→%c：dist[%c] ", G->vex[k], G->vex[w], G->vex[w]);
                PrintDist(dist[w]);
                dist[w] = dist[k] + G->edge[k][w];
                printf(" 改成 %d", dist[w]);
                if (S[w]) {
                    printf("  ← 但 %c 已定稿，不会再拿它更新别人！", G->vex[w]);
                }
                printf("\n");
                path[w] = k;
            }
        }
    }

    printf("  最终 dist: ");
    for (int v = 0; v < G->vexnum; v++) {
        printf("%c=", G->vex[v]);
        PrintDist(dist[v]);
        printf("  ");
    }
    printf("\n");

    /* 把最后一个顶点（D）的路径回溯出来，看它选的是哪条路 */
    {
        int stack[MAXV], top = 0, cur = G->vexnum - 1;
        while (cur != -1) {
            stack[top++] = cur;
            cur = path[cur];
        }
        printf("  D 的前驱链被记为：");
        for (int k = top - 1; k >= 0; k--) {
            printf("%c", G->vex[stack[k]]);
            if (k > 0) {
                printf("→");
            }
        }
        printf("，但 dist[D] 还是 %d。\n", dist[G->vexnum - 1]);
        printf("  前驱链和距离已经对不上了（真值 -2）—— 这就是负权把 Dijkstra 搞乱的现场。\n\n");
    }
}

void NegativeWeightDemo(void)
{
    MGraph G;
    int n = 4;
    int i, j;

    G.vexnum = n;
    G.arcnum = 4;
    for (i = 0; i < n; i++) {
        G.vex[i] = 'A' + i;
    }
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            G.edge[i][j] = (i == j) ? 0 : INF;
        }
    }
    G.edge[0][1] = 1;    /* A→B 1 */
    G.edge[0][2] = 2;    /* A→C 2 */
    G.edge[2][1] = -5;   /* C→B -5 */
    G.edge[1][3] = 1;    /* B→D 1 */

    printf("##################################################\n");
    printf("#   反例：Dijkstra 遇到负权边会给出错误答案        #\n");
    printf("##################################################\n\n");

    printf("图：A→B 1，A→C 2，C→B -5，B→D 1\n");
    printf("真实最短路 A→D = A→C→B→D = 2 + (-5) + 1 = -2\n\n");

    /* 先跑宽松版，把错误产生的过程完整暴露出来 */
    DijkstraLoose(&G, 0);

    printf("--- 用暴力枚举所有路径验证正确答案 ---\n");
    printf("  可能的路径（只枚举简单路径）：\n");
    printf("    A→B→D            长度 = 1 + 1          = 2\n");
    printf("    A→C→B→D          长度 = 2 + (-5) + 1   = -2   ← 最短\n");
    printf("    A→B→D→…           D 没有出边，走不动\n");
    printf("    A→C→B→D 之外没有别的 A→D 路径\n\n");

    printf("  ★ Dijkstra 给出 D = 2，正确答案是 -2，错了！\n");
    printf("  ★ 错因：B 以 dist=1 被'定稿'后，C 通过负权边把 dist[B] 改成 -3，\n");
    printf("     但 B 已经在 S 里、不会再被处理一次，于是 D 永远停在 2。\n");
    printf("  ★ 根子在于 Dijkstra 的前提：'绕路不会更短'。有负权时这个前提崩了。\n");
    printf("  ★ 结论：Dijkstra 只适用于【权值非负】的图；负权用 Bellman-Ford / SPFA。\n\n");
}

/* ============================================================
 * 四、测试
 * ============================================================ */
int main(void)
{
    MGraph G;

    printf("##################################################\n");
    printf("#   Dijkstra 单源最短路径（不能有负权边！）       #\n");
    printf("##################################################\n\n");

    CreateGraph(&G);
    PrintMatrix(&G);
    Dijkstra(&G, 0);

    NegativeWeightDemo();

    printf("--- 复杂度小结 ---\n");
    printf("  朴素 Dijkstra：O(n^2)，n 次找最小 + n 次松弛，每次 O(n)\n");
    printf("  堆优化 Dijkstra：O((n+e) log n)\n");
    printf("  注意：Dijkstra 求的是'单源'，且要求边权非负。\n");

    return 0;
}
