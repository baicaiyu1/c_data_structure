/*
 * ============================================================
 * 10_floyd.c —— 多源最短路径：Floyd（弗洛伊德）算法
 * ============================================================
 *
 * 【问题：多源最短路径】
 * 求图中【任意两个顶点之间】的最短路径。
 * 你可能会想："对每个顶点跑一次 Dijkstra 不就行了？"
 * 可以，n 次 Dijkstra 的代价是 O(n^3)（朴素版），和 Floyd 一样。
 * 但 Floyd 的代码只有三重循环、五行，短得离谱，而且能处理负权边
 * （只要没有负权回路）。所以 408 考多源最短路，一律用 Floyd。
 *
 * 【核心思想：允许"中转站"逐个开放】
 * 假设顶点编号 0..n-1。我们一轮一轮地"批准"中转站：
 *   第 0 轮：只允许经过顶点 0 中转
 *   第 1 轮：允许经过顶点 0、1 中转
 *   ...
 *   第 k 轮：允许经过 0..k 中转
 * 每一轮，对所有 (i,j) 问一句：
 *   "从 i 到 j，如果中途经过 k，会不会更短？"
 *   会 → 更新 dist[i][j] = dist[i][k] + dist[k][j]
 *
 * 【生活比喻：中转航班】
 * 你有一张"任意两城之间直飞票价"的表。现在逐个开放中转城市：
 * 先开放北京中转，看"上海→广州"是否能靠"上海→北京→广州"更便宜；
 * 再开放上海中转，再更新一遍……
 * 等所有城市都开放完，表里剩下的就是"任意两城的最便宜走法"。
 *
 * 【为什么能这样？—— 动态规划】
 * 设 d_k(i,j) = 只允许经过前 k 个顶点中转时，i 到 j 的最短距离。
 * 那么 d_k(i,j) = min( d_{k-1}(i,j),  d_{k-1}(i,k) + d_{k-1}(k,j) )
 * 就两条选择：不经过 k，或者经过 k（分成 i→k 和 k→j 两段）。
 * 这个递推式就是 Floyd 的全部。dist 数组就地滚动更新即可。
 *
 * 【最容易考的一句话：三重循环的顺序为什么不能换？】
 * 必须写成：
 *     for (k)          ← 中转站必须在最外层
 *         for (i)
 *             for (j)
 * 因为第 k 轮更新 dist[i][j] 时，要用到"第 k-1 轮的结果" dist[i][k] 和 dist[k][j]。
 * 把 k 放最外层，能保证处理到 k 时，所有以 0..k-1 为中转的最短路都已经算好了。
 * 如果写成 for(i) for(j) for(k)，那么每个 (i,j) 只被"扫一遍所有中转站"，
 * 而有些路径需要多个中转站接力，一遍扫不干净，结果就会错。
 * 本文件最后专门用错误顺序跑一遍，让你看到错误答案。
 *
 * 【本文件包含】
 *   ① 邻接矩阵初始化（含 path 矩阵）
 *   ② Floyd 三重循环，每轮打印整个 dist 矩阵
 *   ③ 打印任意两点最短距离 + 路径
 *   ④ 反例：把三重循环顺序写错，结果如何错
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 10_floyd.c -o 10_floyd.exe
 *   ./10_floyd.exe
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

static void PrintW(int w)
{
    if (w >= INF / 2) {
        printf("%6s", "∞");
    } else {
        printf("%6d", w);
    }
}

/*
 * CreateGraph —— 和 09 号文件相同的 5 顶点有向图，方便对比结果
 *   A→B 10, A→E 5, B→C 1, B→E 2, C→D 4,
 *   D→A 7,  D→C 6, E→C 9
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

/*
 * PrintMatrix —— 打印一个 n×n 的整数矩阵
 */
void PrintMatrix(const int m[][MAXV], int n, const char *vex, const char *title)
{
    printf("%s\n", title);
    printf("        ");
    for (int j = 0; j < n; j++) {
        printf("%6c", vex[j]);
    }
    printf("\n");
    for (int i = 0; i < n; i++) {
        printf("    %c | ", vex[i]);
        for (int j = 0; j < n; j++) {
            PrintW(m[i][j]);
        }
        printf("\n");
    }
    printf("\n");
}

/* ============================================================
 * 一、Floyd 正确版本
 * ============================================================ */

/*
 * Floyd —— 求任意两点最短路径
 * 参数：G、dist[][MAXV]（输出：距离矩阵）、path[][MAXV]（输出：前驱矩阵）
 *
 * 【path[i][j] 的含义】
 * 从 i 到 j 的最短路径上，j 的【前一个顶点】是 path[i][j]。
 * 初始时，如果 i 和 j 直接相连，path[i][j] = i（j 的前驱就是 i）。
 * 更新时如果发现经过 k 更短，就令 path[i][j] = path[k][j]
 * （因为新路径的最后一段是 k→j，所以 j 的前驱就是"k 到 j 路径上 j 的前驱"）。
 *
 * 【回溯路径】
 * 从 j 开始，不断 p = path[i][p]，直到 p == i，把沿途点压栈再倒序打印。
 */
void Floyd(const MGraph *G, int dist[][MAXV], int path[][MAXV])
{
    int n = G->vexnum;

    /* ---------- 初始化 ---------- */
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            dist[i][j] = G->edge[i][j];
            if (i != j && G->edge[i][j] < INF) {
                path[i][j] = i;      /* 直达：j 的前驱是 i */
            } else {
                path[i][j] = -1;     /* 没有直达路径 */
            }
        }
    }

    PrintMatrix(dist, n, G->vex, "初始 dist（只有直达边）：");

    /* ---------- 三重循环：k 必须在最外层 ---------- */
    for (int k = 0; k < n; k++) {
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                /* 防溢出：INF + 任何数会变成负数，必须先判 INF */
                if (dist[i][k] >= INF || dist[k][j] >= INF) {
                    continue;
                }
                if (dist[i][k] + dist[k][j] < dist[i][j]) {
                    dist[i][j] = dist[i][k] + dist[k][j];
                    path[i][j] = path[k][j];
                }
            }
        }
        char buf[64];
        snprintf(buf, sizeof(buf), "第 %d 轮：允许经过 %c 中转后的 dist：", k, G->vex[k]);
        PrintMatrix(dist, n, G->vex, buf);
    }
}

/*
 * PrintPath —— 打印 i 到 j 的路径
 */
void PrintPath(const MGraph *G, int path[][MAXV], int i, int j)
{
    if (i == j) {
        printf("%c", G->vex[i]);
        return;
    }
    if (path[i][j] == -1) {
        printf("不可达");
        return;
    }

    /* 递归打印"到 j 的前驱"的路径，再打印 j */
    /* 用栈更安全，不依赖递归深度 */
    int stack[MAXV], top = 0;
    int cur = j;
    while (cur != i && cur != -1) {
        stack[top++] = cur;
        cur = path[i][cur];
    }
    if (cur == -1) {
        printf("不可达");
        return;
    }
    stack[top++] = i;

    for (int k = top - 1; k >= 0; k--) {
        printf("%c", G->vex[stack[k]]);
        if (k > 0) {
            printf("→");
        }
    }
}

/* ============================================================
 * 二、错误版本：三重循环顺序写错
 * ============================================================ */

/*
 * FloydWrong —— 把循环顺序写成 i, j, k
 *
 * 这不是"稍微不准"，而是"可能大错"。原因：
 * 对某个固定的 (i,j)，它只被"一口气扫完所有 k"，中间没有"前一轮"的概念。
 * 但最短路径可能需要"接力"：i→k1→k2→j，其中 i→k1→k2 这一段
 * 只有在 k2 已经被当作中转站处理过之后才成立。
 * 顺序错了，就永远等不到那个"之后"。
 *
 * 本例中 B→A 需要 B→C→D→A 三次接力，错误版本就永远算不出来，
 * 所以 B→A 的结果是 ∞（正确值是 12）。
 */
void FloydWrong(const MGraph *G, int dist[][MAXV])
{
    int n = G->vexnum;

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            dist[i][j] = G->edge[i][j];
        }
    }

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            for (int k = 0; k < n; k++) {
                if (dist[i][k] >= INF || dist[k][j] >= INF) {
                    continue;
                }
                if (dist[i][k] + dist[k][j] < dist[i][j]) {
                    dist[i][j] = dist[i][k] + dist[k][j];
                }
            }
        }
    }
}

/* ============================================================
 * 三、测试
 * ============================================================ */
int main(void)
{
    MGraph G;
    static int dist[MAXV][MAXV];
    static int path[MAXV][MAXV];
    static int wrong[MAXV][MAXV];
    int n;

    printf("##################################################\n");
    printf("#   Floyd 多源最短路径（O(n^3)，可处理负权）       #\n");
    printf("##################################################\n\n");

    CreateGraph(&G);
    n = G.vexnum;

    PrintMatrix(G.edge, n, G.vex, "原图邻接矩阵：");

    /* ---------- 1. 正确版本 ---------- */
    Floyd(&G, dist, path);

    /* ---------- 2. 结果表 ---------- */
    printf("========== 任意两点最短距离 ==========\n");
    printf("        ");
    for (int j = 0; j < n; j++) {
        printf("%6c", G.vex[j]);
    }
    printf("\n");
    for (int i = 0; i < n; i++) {
        printf("    %c | ", G.vex[i]);
        for (int j = 0; j < n; j++) {
            PrintW(dist[i][j]);
        }
        printf("\n");
    }
    printf("\n");

    printf("========== 具体路径 ==========\n");
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (i == j) {
                continue;
            }
            printf("  %c → %c : ", G.vex[i], G.vex[j]);
            if (dist[i][j] >= INF / 2) {
                printf("不可达\n");
            } else {
                printf("距离 %-3d 路径 ", dist[i][j]);
                PrintPath(&G, path, i, j);
                printf("\n");
            }
        }
    }
    printf("\n");

    /* ---------- 3. 对照 Dijkstra ---------- */
    printf("--- 对照 09 号文件的 Dijkstra（起点 A）---\n");
    printf("  A→B : 10 √\n");
    printf("  A→C : 11 √\n");
    printf("  A→D : 15 √\n");
    printf("  A→E : 5  √\n");
    printf("  Floyd 第一行（A 出发）和 Dijkstra 结果完全一致。\n\n");

    /* ---------- 4. 错误循环顺序 ---------- */
    printf("##################################################\n");
    printf("#   反例：把三重循环写成 for(i) for(j) for(k)      #\n");
    printf("##################################################\n\n");

    FloydWrong(&G, wrong);
    PrintMatrix(wrong, n, G.vex, "错误顺序算出的 dist：");

    printf("对照上表（错误）和刚才（正确）：\n");
    printf("  B→A 正确 = %d，错误 = ", dist[1][0]);
    PrintW(wrong[1][0]);
    printf("\n");
    printf("  B→A 的真实路径是 B→C→D→A，需要连续 3 次中转，\n");
    printf("  错误顺序下每个 (i,j) 只被'一口气扫完 k'，扫不出这种接力路径。\n");
    printf("  （其余格子'碰巧'对了，但'碰巧对'在考场上等于错。）\n\n");

    int diff = 0;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (dist[i][j] != wrong[i][j]) {
                diff++;
            }
        }
    }
    printf("  一共 %d 个格子的结果不同（共 %d 格）。\n", diff, n * n);
    printf("  ★ 结论：k 必须放最外层，这不是风格问题，是对错问题。\n\n");

    printf("--- 复杂度小结 ---\n");
    printf("  时间 O(n^3)，空间 O(n^2)，代码三重循环 5 行。\n");
    printf("  n 次 Dijkstra 也是 O(n^3)，但常数更大，且不能处理负权边。\n");

    return 0;
}
