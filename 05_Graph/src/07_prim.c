/*
 * ============================================================
 * 07_prim.c —— 最小生成树（MST）之一：Prim 算法
 * ============================================================
 *
 * 【先搞清楚：什么是最小生成树？】
 * 一张【连通的无向带权图】，它的生成树是"包含全部 n 个顶点、只有 n-1 条边、
 * 且没有回路"的子图。生成树可能有很多棵，其中【边权之和最小】的那棵，
 * 就叫最小生成树（Minimum Spanning Tree, MST）。
 *
 * 【生活比喻：用最少的钱把几个村子通上电】
 * 有 n 个村子，修电线的成本（两村之间拉线的花费）不一样。
 * 你要让所有村子都通电（连通），又不能修成环（环路是浪费钱），
 * 怎么修最省钱？答案就是最小生成树。
 * 修 n-1 条线、连通、不绕圈、总花费最小 —— 就是 MST。
 *
 * 【Prim 的思路：从"一个点"开始，像滚雪球一样把点一个个吸进来】
 *   ① 随便选一个起点，放进集合 U（已加入树的点）
 *   ② 在"U 内的点"和"U 外的点"之间的所有边里，挑权值最小的那条
 *   ③ 把这条边连着的那个 U 外的点，拉进 U
 *   ④ 重复 ②③，直到所有点都进 U（共 n-1 次）
 *
 * 【生活比喻 2：滚雪球】
 * 雪球从山坡上滚下来，沿途粘住碰到的雪。雪球 = U，粘上的雪 = 新加入的点。
 * 每次只粘"离雪球最近"的那团雪 —— 这就是 Prim。
 *
 * 【为什么这样做是对的？—— 切分定理（Cut Property）】
 * 把图的顶点分成两个集合 U 和 V-U，横跨这两个集合的所有边里，
 * 权值最小的那条边，一定属于某棵最小生成树。
 * 证明（反证）：假设最小生成树 T 里没有这条最小边 e，那把 e 加进 T 会形成
 * 一个环（因为 T 是生成树，加了边必成环）。这个环上一定还有另一条横跨
 * U 和 V-U 的边 e'。把 e' 换成 e，树还是连通的，但总权值不会变大（因为
 * e 是横跨边里最小的）。所以存在一棵包含 e 的最小生成树。
 *
 * 这个定理就是 Prim 和 Kruskal 的共同理论基础，408 选择题考过。
 *
 * 【Prim 的复杂度】
 * 用邻接矩阵 + 朴素实现：O(n^2)，只和顶点数有关，和边数无关。
 * 所以 Prim 适合【稠密图】（边很多，e 接近 n^2）。
 *
 * 【本文件包含】
 *   ① 邻接矩阵存带权无向图
 *   ② Prim 算法实现，每轮打印 lowcost[] 和 adjvex[]
 *   ③ 输出选中的每条边、总权值
 *   ④ 演示"从不同的点出发，得到同一棵 MST（可能不同但同权）"
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 07_prim.c -o 07_prim.exe
 *   ./07_prim.exe
 * ============================================================
 */

#include <stdio.h>

#define MAXV 100
#define INF  0x3f3f3f3f

/* ============================================================
 * 一、邻接矩阵（带权无向图）
 * ============================================================ */
typedef struct {
    char vex[MAXV];
    int  edge[MAXV][MAXV];
    int  vexnum;
    int  arcnum;
} MGraph;

/*
 * CreateGraph —— 建经典的 6 顶点带权无向图（严蔚敏教材上的那个例子）
 *
 *          B
 *       6/ | \3
 *       / 5|  \
 *      A   |   E
 *       \1 |  /6
 *        \ C /
 *        5|\ 4
 *        / | \
 *       D  |  F
 *        \2/
 *
 * 更精确地说，10 条边：
 *   A-B 6, A-C 1, A-D 5,
 *   B-C 5, B-E 3,
 *   C-D 5, C-E 6, C-F 4,
 *   D-F 2,
 *   E-F 6
 *
 * 这组数据是精心设计的：A-C(1)、F-D(2)、B-E(3)、C-F(4)、B-C(5)
 * 依次被选中，总权值 1+2+3+4+5 = 15。
 */
void CreateGraph(MGraph *G)
{
    int i, j;

    G->vexnum = 6;
    G->arcnum = 10;

    for (i = 0; i < G->vexnum; i++) {
        G->vex[i] = 'A' + i;
    }

    /* 初始化：自己到自己 0，其余 INF */
    for (i = 0; i < G->vexnum; i++) {
        for (j = 0; j < G->vexnum; j++) {
            G->edge[i][j] = (i == j) ? 0 : INF;
        }
    }

    /* 无向边，对称赋值 */
    int e[10][3] = {
        {0,1,6}, {0,2,1}, {0,3,5},
        {1,2,5}, {1,4,3},
        {2,3,5}, {2,4,6}, {2,5,4},
        {3,5,2},
        {4,5,6}
    };

    for (i = 0; i < G->arcnum; i++) {
        int u = e[i][0], v = e[i][1], w = e[i][2];
        G->edge[u][v] = w;
        G->edge[v][u] = w;    /* 无向图，对称 */
    }
}

void PrintMatrix(const MGraph *G)
{
    printf("邻接矩阵（INF 表示无边）：\n      ");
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
 * 二、Prim 算法
 * ============================================================
 *
 * 【两个核心数组 —— 这两个数组是 Prim 的灵魂，必须理解透】
 *
 *  lowcost[v]：顶点 v（v 在 U 外）到"整个 U 集合"的最短距离。
 *              注意不是"到某个点的距离"，是"到 U 里任意一点的最小值"。
 *              如果 v 已经在 U 里，lowcost[v] = 0（已加入，不用再考虑）。
 *
 *  adjvex[v] ：lowcost[v] 这条最短边，在 U 里的那个端点是几号。
 *              也就是"v 将来要连到 U 里的谁"。
 *
 * 【举例】初始 U = {A}，则：
 *   lowcost[B] = 6, adjvex[B] = A    （B 连 A 要 6）
 *   lowcost[C] = 1, adjvex[C] = A
 *   lowcost[D] = 5, adjvex[D] = A
 *   lowcost[E] = INF, adjvex[E] = -1  （E 和 A 不直接相邻）
 *   lowcost[F] = INF, adjvex[F] = -1
 *
 * 【每轮做三件事】
 *   ① 在 U 外的点里找 lowcost 最小的那个 k
 *   ② 把 k 加入 U（lowcost[k] = 0），输出边 (adjvex[k], k)
 *   ③ 用 k 去更新其他 U 外点的 lowcost：如果 edge[k][w] < lowcost[w]，就更新
 *
 * 【为什么时间复杂度是 O(n^2)？】
 * 外层循环 n-1 次，内层两个 for 各 O(n)，合起来 O(n^2)。
 * 只和顶点数有关，和边数无关 → 适合稠密图。
 */
/*
 * PrintW —— 小工具：把权值打印成人看得懂的样子。
 * 无穷大直接打印 ∞，否则 1061109567 那一串数字会把表格撑爆。
 */
static void PrintW(int w)
{
    if (w >= INF) {
        printf("∞");
    } else {
        printf("%d", w);
    }
}

void Prim(const MGraph *G, int start)
{
    int lowcost[MAXV];        /* U 外各点到 U 的最短距离 */
    int adjvex[MAXV];         /* 该最短边在 U 中的端点 */
    int total = 0;            /* MST 总权值 */
    int picked = 0;           /* 已选边数，应为 n-1 */

    /* ---------- 初始化：U = {start} ---------- */
    for (int v = 0; v < G->vexnum; v++) {
        lowcost[v] = G->edge[start][v];   /* 到 U 的距离 = 直接到 start 的距离 */
        adjvex[v] = start;                /* 最短边在 U 里的端点暂时都是 start */
    }
    lowcost[start] = 0;                   /* start 已在 U 里，标记为 0 */
    adjvex[start] = -1;                   /* start 没有"前驱" */

    printf("========== Prim 算法（起点 %c）==========\n\n", G->vex[start]);
    printf("初始：U = { %c }\n\n", G->vex[start]);

    /* ---------- 主循环：还要加入 n-1 个点 ---------- */
    for (int round = 1; round < G->vexnum; round++) {

        /* ① 找 U 外 lowcost 最小的点 k */
        int k = -1;
        int minv = INF;
        for (int v = 0; v < G->vexnum; v++) {
            if (lowcost[v] != 0 && lowcost[v] < minv) {
                minv = lowcost[v];
                k = v;
            }
        }

        if (k == -1) {
            printf("  图不连通，无法生成最小生成树！\n");
            return;
        }

        /* ② 把 k 加入 U */
        printf("第 %d 轮：\n", round);
        printf("  当前 lowcost[]：");
        for (int v = 0; v < G->vexnum; v++) {
            if (lowcost[v] == 0) {
                printf("%c=U  ", G->vex[v]);
            } else {
                printf("%c=", G->vex[v]);
                PrintW(lowcost[v]);
                printf("  ");
            }
        }
        printf("\n");

        printf("  → 选中最小的 %c（lowcost = %d），通过边 (%c,%c) 权 %d\n",
               G->vex[k], minv, G->vex[adjvex[k]], G->vex[k], minv);

        total += minv;
        picked++;
        lowcost[k] = 0;                 /* 标记 k 已进 U */

        /* ③ 用 k 更新其他点的 lowcost */
        printf("  更新：");
        int updated = 0;
        for (int w = 0; w < G->vexnum; w++) {
            if (lowcost[w] != 0 && G->edge[k][w] < lowcost[w]) {
                printf("%c:", G->vex[w]);
                PrintW(lowcost[w]);
                printf("→");
                PrintW(G->edge[k][w]);
                printf("(经%c)  ", G->vex[k]);
                lowcost[w] = G->edge[k][w];
                adjvex[w] = k;
                updated = 1;
            }
        }
        if (!updated) {
            printf("（无变化）");
        }
        printf("\n\n");
    }

    printf("========== 结果 ==========\n");
    printf("共选了 %d 条边（应为 n-1 = %d 条）\n", picked, G->vexnum - 1);
    printf("最小生成树总权值 = %d\n\n", total);
}

/*
 * PrimPrintEdges —— 再跑一遍 Prim，但这次把选中的边存下来最后统一打印
 * 这样输出更清晰，方便和 Kruskal 的结果对比。
 */
void PrimPrintEdges(const MGraph *G, int start)
{
    int lowcost[MAXV], adjvex[MAXV];
    int eu[MAXV], ev[MAXV], ew[MAXV];
    int cnt = 0, total = 0;

    for (int v = 0; v < G->vexnum; v++) {
        lowcost[v] = G->edge[start][v];
        adjvex[v] = start;
    }
    lowcost[start] = 0;
    adjvex[start] = -1;

    for (int round = 1; round < G->vexnum; round++) {
        int k = -1, minv = INF;
        for (int v = 0; v < G->vexnum; v++) {
            if (lowcost[v] != 0 && lowcost[v] < minv) {
                minv = lowcost[v];
                k = v;
            }
        }
        if (k == -1) {
            return;
        }
        eu[cnt] = adjvex[k];
        ev[cnt] = k;
        ew[cnt] = minv;
        cnt++;
        total += minv;
        lowcost[k] = 0;

        for (int w = 0; w < G->vexnum; w++) {
            if (lowcost[w] != 0 && G->edge[k][w] < lowcost[w]) {
                lowcost[w] = G->edge[k][w];
                adjvex[w] = k;
            }
        }
    }

    printf("MST 的边（Prim，起点 %c）：\n", G->vex[start]);
    for (int i = 0; i < cnt; i++) {
        printf("  (%c,%c) 权 = %d\n", G->vex[eu[i]], G->vex[ev[i]], ew[i]);
    }
    printf("  总权值 = %d\n\n", total);
}

/* ============================================================
 * 三、测试
 * ============================================================ */
int main(void)
{
    MGraph G;

    printf("##################################################\n");
    printf("#      Prim 最小生成树（从点出发，适合稠密图）    #\n");
    printf("##################################################\n\n");

    CreateGraph(&G);
    PrintMatrix(&G);

    /* ---------- 1. 详细过程 ---------- */
    Prim(&G, 0);      /* 从 A 出发 */

    /* ---------- 2. 边清单 ---------- */
    PrimPrintEdges(&G, 0);

    /* ---------- 3. 换起点验证 ---------- */
    printf("--- 换个起点，从 D 出发，看看结果 ---\n");
    PrimPrintEdges(&G, 3);
    printf("  ★ 起点不同，选边的顺序可能不同，但总权值一定相同（都是 15）。\n");
    printf("  ★ 这就是 MST 的性质：权值唯一，形态可能不唯一（当有等权边时）。\n\n");

    printf("--- 复杂度小结 ---\n");
    printf("  Prim（邻接矩阵 + 朴素实现）：O(n^2)，与边数无关 → 稠密图首选\n");
    printf("  Prim（堆优化 + 邻接表）：O(e log n)，稀疏图也能用\n");
    printf("  Kruskal：O(e log e)，稀疏图首选（见 08 号文件）\n");

    return 0;
}
