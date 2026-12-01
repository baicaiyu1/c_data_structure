/*
 * ============================================================
 * 12_critical_path.c —— 关键路径（Critical Path）与 AOE 网
 * ============================================================
 *
 * 【什么是 AOE 网？】
 * AOE = Activity On Edge，顶点表示【事件】（一个时刻/一个里程碑），
 * 有向边表示【活动】（要做的事，带持续时间）。
 *
 * 和 AOV 的区别：
 *   AOV：顶点是活动，边只表示先后关系，没有时间。
 *   AOE：边是活动，带持续时间；顶点是"活动开始/结束的时刻"。
 *
 * 【生活比喻：装修房子】
 *   事件："开工"、"水电完工"、"瓦工完工"、"全部完工"
 *   活动："改水电（5 天）"、"贴瓷砖（3 天）"、"刷墙（4 天）"
 * 有些活动可以并行（贴瓷砖和刷墙可以同时进行），有些必须等前面的。
 * 整个工程最短要多久完工？哪几项活动一天都不能拖？
 * 这就是关键路径要回答的两个问题。
 *
 * 【四个核心量（408 必考，务必背下来）】
 *
 *   ve(k)：事件 k 的【最早】发生时间
 *          含义：所有指向 k 的活动都完工的最早时刻。
 *          算法：从源点开始，按拓扑序【正向】推
 *                ve[k] = max{ ve[j] + w(j→k) }  对所有指向 k 的边
 *          源点 ve = 0。
 *
 *   vl(k)：事件 k 的【最迟】发生时间
 *          含义：在不推迟整个工程的前提下，k 最晚能拖到什么时候。
 *          算法：从汇点开始，按【逆拓扑序】倒推
 *                vl[j] = min{ vl[k] - w(j→k) }  对所有从 j 出发的边
 *          汇点 vl = ve（工程总工期）。
 *
 *   e(i)：活动 i 的【最早】开始时间
 *          e(i) = ve(该活动的起点)
 *          因为起点事件一发生，活动立刻就能开工。
 *
 *   l(i)：活动 i 的【最迟】开始时间
 *          l(i) = vl(该活动的终点) - 活动持续时间
 *          因为要在终点最迟时间之前干完。
 *
 *   d(i) = l(i) - e(i)：时间余量（松弛时间）
 *          d = 0 的活动就是【关键活动】，它们一点都不能拖。
 *
 * 【关键路径】
 * 由关键活动组成的、从源点到汇点的路径，就是关键路径。
 * 关键路径的长度 = 整个工程的最短工期。
 * 注意：关键路径可能不止一条！
 *
 * 【为什么要按拓扑序 / 逆拓扑序算？】
 * ve 是从前向后推的，算 ve[k] 时要求所有前驱的 ve 都已算好 —— 拓扑序保证这一点。
 * vl 是从后向前推的，算 vl[j] 时要求所有后继的 vl 都已算好 —— 逆拓扑序保证这一点。
 * 所以 AOE 的关键路径算法，第一步永远是"求拓扑序列"。
 *
 * 【本文件包含】
 *   ① AOE 网的邻接矩阵 + 活动表
 *   ② 拓扑排序（求 ve 用）
 *   ③ 正推 ve、倒推 vl，每步打印
 *   ④ 计算每个活动的 e、l、d，打出完整表格
 *   ⑤ 找出关键活动、打印关键路径、给出总工期
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 12_critical_path.c -o 12_critical_path.exe
 *   ./12_critical_path.exe
 * ============================================================
 */

#include <stdio.h>

#define MAXV 100
#define INF  0x3f3f3f3f

typedef struct {
    char vex[MAXV];
    int  edge[MAXV][MAXV];   /* 边上的权 = 活动持续时间；无权用 INF */
    int  vexnum;
    int  arcnum;
} MGraph;

/*
 * Activity —— 活动（一条有向边）
 * 为了方便打印 e/l/d 表，把所有活动单独存一份。
 */
typedef struct {
    char name[8];   /* 活动名，如 "a1" */
    int  u;         /* 起点事件 */
    int  v;         /* 终点事件 */
    int  w;         /* 持续时间 */
} Activity;

/* ============================================================
 * 一、建图
 * ============================================================ */

/*
 * CreateAOE —— 建一张经典的 6 事件 AOE 网（王道/严蔚敏同款例子）
 *
 *              a1=3          a3=2
 *        A ─────────→ B ─────────→ D
 *        │             ╲            │ ╲
 *        │a2=2          ╲a4=3      │  ╲a6=2
 *        │               ↘          │   ↘
 *        ↓                E ────────┼──→ F
 *        C ──────────────↗   a7=1   │
 *             a5=4                 （E→F）
 *
 * 更清楚的边表：
 *   a1: A→B 3
 *   a2: A→C 2
 *   a3: B→D 2
 *   a4: B→E 3
 *   a5: C→D 4
 *   a6: D→F 2
 *   a7: E→F 1
 *
 * 手算结果（先别急着看，自己算一遍再对照代码输出）：
 *   ve: A=0, B=3, C=2, D=max(3+2, 2+4)=6, E=3+3=6, F=max(6+2, 6+1)=8
 *   vl: F=8, E=7, D=6, C=2, B=min(6-2,7-3)=4, A=min(4-3,2-2)=0
 *   关键活动：a2(d=0)、a5(d=0)、a6(d=0)
 *   关键路径：A→C→D→F，工期 2+4+2 = 8
 */
void CreateAOE(MGraph *G, Activity acts[], int *actNum)
{
    int i, j;

    G->vexnum = 6;
    G->arcnum = 7;

    for (i = 0; i < G->vexnum; i++) {
        G->vex[i] = 'A' + i;
    }
    for (i = 0; i < G->vexnum; i++) {
        for (j = 0; j < G->vexnum; j++) {
            G->edge[i][j] = INF;
        }
    }

    struct { const char *name; int u, v, w; } data[7] = {
        {"a1", 0, 1, 3},
        {"a2", 0, 2, 2},
        {"a3", 1, 3, 2},
        {"a4", 1, 4, 3},
        {"a5", 2, 3, 4},
        {"a6", 3, 5, 2},
        {"a7", 4, 5, 1}
    };

    for (i = 0; i < 7; i++) {
        G->edge[data[i].u][data[i].v] = data[i].w;
        int k = 0;
        while (data[i].name[k] != '\0' && k < 7) {
            acts[i].name[k] = data[i].name[k];
            k++;
        }
        acts[i].name[k] = '\0';
        acts[i].u = data[i].u;
        acts[i].v = data[i].v;
        acts[i].w = data[i].w;
    }
    *actNum = 7;
}

void PrintGraph(const MGraph *G)
{
    printf("AOE 网的边表：\n");
    for (int i = 0; i < G->vexnum; i++) {
        for (int j = 0; j < G->vexnum; j++) {
            if (G->edge[i][j] < INF) {
                printf("  %c → %c   持续 %d\n", G->vex[i], G->vex[j], G->edge[i][j]);
            }
        }
    }
    printf("\n");
}

/* ============================================================
 * 二、拓扑排序（求 ve 的前置条件）
 * ============================================================ */

/*
 * TopoOrder —— 求拓扑序列，结果放在 topo[] 里
 * 返回：1 成功，0 有环
 *
 * 【为什么关键路径算法第一步是拓扑排序？】
 * ve 的计算依赖"所有前驱的 ve 已算好"，而拓扑序恰好保证了
 * "处理到某个点时，它的所有前驱都已经处理过"。
 * 如果图有环，就根本不存在拓扑序，AOE 网本身就不合法（工程永远开不了工）。
 */
int TopoOrder(const MGraph *G, int topo[])
{
    int indeg[MAXV] = {0};
    int stack[MAXV], top = 0, cnt = 0;
    int i, j;

    /* ① 统计入度 */
    for (i = 0; i < G->vexnum; i++) {
        for (j = 0; j < G->vexnum; j++) {
            if (G->edge[j][i] < INF) {
                indeg[i]++;
            }
        }
    }

    /* ② 入度为 0 的入栈 */
    for (i = 0; i < G->vexnum; i++) {
        if (indeg[i] == 0) {
            stack[top++] = i;
        }
    }

    /* ③ 反复出栈 */
    while (top > 0) {
        int u = stack[--top];
        topo[cnt++] = u;
        for (j = 0; j < G->vexnum; j++) {
            if (G->edge[u][j] < INF) {
                if (--indeg[j] == 0) {
                    stack[top++] = j;
                }
            }
        }
    }

    return cnt == G->vexnum;
}

/* ============================================================
 * 三、关键路径主算法
 * ============================================================ */

/*
 * CriticalPath —— 求 ve、vl、e、l、d 以及关键路径
 * 参数：G、acts（活动表）、actNum
 *
 * 【步骤总览】
 *   ① 求拓扑序列（顺便判环）
 *   ② 正向推 ve：按拓扑序遍历每个点 u，用 u 的每条出边去更新 ve[v]
 *   ③ 反向推 vl：按逆拓扑序遍历每个点 u，用 u 的每条出边去更新 vl[u]
 *   ④ 对每个活动求 e、l、d
 *   ⑤ d == 0 的就是关键活动
 *
 * 【ve 的递推公式，再说一遍】
 *   ve[源点] = 0
 *   ve[v] = max( ve[u] + w(u,v) )  对所有指向 v 的边 u→v
 * 为什么要 max？因为 v 这个事件必须等【所有】前置活动都完成才能发生，
 * 所以取最晚的（最大的）那个。
 *
 * 【vl 的递推公式】
 *   vl[汇点] = ve[汇点]（工期）
 *   vl[u] = min( vl[v] - w(u,v) )  对所有从 u 出发的边 u→v
 * 为什么要 min？因为 u 之后可能有多条路要走，要保证【每一条】都不拖后腿，
 * 所以取最紧的（最小的）那个。
 */
void CriticalPath(const MGraph *G, const Activity acts[], int actNum)
{
    int topo[MAXV];
    int ve[MAXV], vl[MAXV];
    int n = G->vexnum;
    int i, j;

    printf("========== 关键路径计算 ==========\n\n");

    /* ---------- ① 拓扑排序 ---------- */
    if (!TopoOrder(G, topo)) {
        printf("图中有环，AOE 网不合法，无法求关键路径。\n");
        return;
    }

    printf("第 1 步：拓扑序列 = ");
    for (i = 0; i < n; i++) {
        printf("%c ", G->vex[topo[i]]);
    }
    printf("\n\n");

    /* ---------- ② 正向求 ve ---------- */
    for (i = 0; i < n; i++) {
        ve[i] = 0;          /* 初始化：都当 0，后面取 max */
    }

    printf("第 2 步：正推 ve（事件最早发生时间）\n");
    for (i = 0; i < n; i++) {
        int u = topo[i];
        for (j = 0; j < n; j++) {
            if (G->edge[u][j] < INF) {
                int cand = ve[u] + G->edge[u][j];
                if (cand > ve[j]) {
                    printf("  ve[%c] = max(旧值, ve[%c]+%d=%d) → %d\n",
                           G->vex[j], G->vex[u], G->edge[u][j], cand, cand);
                    ve[j] = cand;
                }
            }
        }
    }
    printf("  ve 结果：");
    for (i = 0; i < n; i++) {
        printf("%c=%d  ", G->vex[i], ve[i]);
    }
    printf("\n\n");

    /* ---------- ③ 反向求 vl ---------- */
    int totalTime = ve[topo[n - 1]];     /* 汇点的 ve 就是总工期 */

    for (i = 0; i < n; i++) {
        vl[i] = totalTime;               /* 初始化：都当工期，后面取 min */
    }

    printf("第 3 步：倒推 vl（事件最迟发生时间），总工期 = %d\n", totalTime);
    for (i = n - 1; i >= 0; i--) {
        int u = topo[i];
        for (j = 0; j < n; j++) {
            if (G->edge[u][j] < INF) {
                int cand = vl[j] - G->edge[u][j];
                if (cand < vl[u]) {
                    printf("  vl[%c] = min(旧值, vl[%c]-%d=%d) → %d\n",
                           G->vex[u], G->vex[j], G->edge[u][j], cand, cand);
                    vl[u] = cand;
                }
            }
        }
    }
    printf("  vl 结果：");
    for (i = 0; i < n; i++) {
        printf("%c=%d  ", G->vex[i], vl[i]);
    }
    printf("\n\n");

    /* ---------- ④ 计算每个活动的 e、l、d ---------- */
    printf("第 4 步：计算活动的 e（最早开始）、l（最迟开始）、d（余量）\n\n");
    printf("  活动   起点→终点   持续   e=ve(起点)  l=vl(终点)-持续   d=l-e   是否关键\n");
    printf("  ------------------------------------------------------------------------\n");

    int criticalCount = 0;
    for (i = 0; i < actNum; i++) {
        int e = ve[acts[i].u];
        int l = vl[acts[i].v] - acts[i].w;
        int d = l - e;

        printf("   %-4s   %c → %c      %-4d    %-8d     %-14d     %-4d   %s\n",
               acts[i].name,
               G->vex[acts[i].u], G->vex[acts[i].v],
               acts[i].w, e, l, d,
               (d == 0) ? "★ 关键活动" : "");

        if (d == 0) {
            criticalCount++;
        }
    }
    printf("\n");

    /* ---------- ⑤ 找关键路径 ---------- */
    printf("第 5 步：关键路径\n");
    printf("  关键活动共 %d 个：", criticalCount);
    for (i = 0; i < actNum; i++) {
        int e = ve[acts[i].u];
        int l = vl[acts[i].v] - acts[i].w;
        if (l - e == 0) {
            printf("%s(%c→%c) ", acts[i].name, G->vex[acts[i].u], G->vex[acts[i].v]);
        }
    }
    printf("\n\n");

    /*
     * 顺着"关键活动"从源点走到汇点，就得到一条关键路径。
     * 做法：从源点出发，每次都找一条"从当前点出发且 d == 0"的边，
     * 走过去；如果有多条，说明有多条关键路径（本例只有一条）。
     *
     * 注意：如果存在多条关键路径，这种"贪心走一条"只能打印其中一条。
     * 要找全部，得用 DFS 枚举。
     */
    int cur = topo[0];
    int path[MAXV], plen = 0;
    path[plen++] = cur;

    while (1) {
        int next = -1;
        for (i = 0; i < actNum; i++) {
            if (acts[i].u == cur) {
                int e = ve[acts[i].u];
                int l = vl[acts[i].v] - acts[i].w;
                if (l - e == 0) {
                    next = acts[i].v;
                    break;
                }
            }
        }
        if (next == -1) {
            break;
        }
        path[plen++] = next;
        cur = next;
    }

    printf("  关键路径：");
    for (i = 0; i < plen; i++) {
        printf("%c", G->vex[path[i]]);
        if (i < plen - 1) {
            printf(" → ");
        }
    }
    printf("\n");
    printf("  总工期 = %d\n\n", totalTime);

    printf("--- 怎么用这张表 ---\n");
    printf("  · d = 0 的活动，推迟一天工程就推迟一天，必须盯紧（关键活动）\n");
    printf("  · d > 0 的活动，可以在余量范围内推迟，不影响工期（非关键活动）\n");
    printf("  · 想缩短工期，只能压缩关键活动的持续时间；压缩非关键活动没用\n");
    printf("  · 关键活动压缩得太多，关键路径可能会变成另一条\n");
}

/* ============================================================
 * 四、测试
 * ============================================================ */
int main(void)
{
    MGraph G;
    Activity acts[MAXV];
    int actNum;

    printf("##################################################\n");
    printf("#   关键路径（Critical Path）· AOE 网              #\n");
    printf("#   ve / vl / e / l / d 全套计算                   #\n");
    printf("##################################################\n\n");

    CreateAOE(&G, acts, &actNum);
    PrintGraph(&G);

    CriticalPath(&G, acts, actNum);

    printf("--- 复杂度 ---\n");
    printf("  拓扑排序 O(n+e)，正推 ve O(n+e)，倒推 vl O(n+e)，算 e/l/d O(e)。\n");
    printf("  总复杂度 O(n+e)，非常高效。\n\n");

    printf("--- 选择题高频结论 ---\n");
    printf("  1. 关键路径是从源点到汇点的【最长】路径（长度 = 工期）\n");
    printf("  2. 关键路径可能不唯一，但长度唯一\n");
    printf("  3. 关键活动延期 → 工期延期；非关键活动在余量内延期 → 工期不变\n");
    printf("  4. 缩短关键活动不一定能缩短工期（可能出现新的关键路径）\n");
    printf("  5. 所有关键活动都在关键路径上；关键路径上的活动都是关键活动\n");

    return 0;
}
