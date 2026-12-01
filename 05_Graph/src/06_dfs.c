/*
 * ============================================================
 * 06_dfs.c —— 图的遍历之二：深度优先搜索 DFS（Depth-First Search）
 * ============================================================
 *
 * 【DFS 在干什么？一句话：一条道走到黑，走不动了就退回来换条路。】
 *
 * 从起点 s 出发：
 *   ① 访问 s
 *   ② 挑一个 s 的邻居，走过去，重复①
 *   ③ 如果当前点没有未访问的邻居了，就"退回"上一个点，再找别的邻居
 *   ④ 直到所有能到达的点都访问完
 *
 * 【生活比喻：走迷宫】
 * 你手里只有一支粉笔。进迷宫后：
 *   · 每到路口，在墙上画个记号（visited = 1）；
 *   · 随便挑一条没走过的岔路往前走；
 *   · 走到死胡同，就原路退回到上一个路口，换一条没走过的岔路；
 *   · 直到退回起点、所有岔路都试过，结束。
 * "退回上一个路口"这个动作，就是"递归返回"，也就是栈的"出栈"。
 *
 * 【生活比喻 2：查族谱】
 * 查"我的祖先"：先查我爸，再查我爸的爸，再查我爸的爸的爸……
 * 一路往上顶，顶到查不到了，再退回来查我爸的兄弟。这就是深度优先。
 *
 * 【DFS 和 BFS 的对比】
 *   BFS：用【队列】，一圈一圈，稳扎稳打，像水波。
 *   DFS：用【栈】（或递归），一头扎到底，像打井。
 *   两者都必须有 visited[]，否则有环的图会死循环。
 *
 * 【DFS 的两个重要副产品：时间戳】
 * 在 DFS 过程中给每个顶点打两个时间：
 *   dfn[v]（discovery time）：第一次访问 v 的时间
 *   fin[v]（finish time）    ：v 的所有邻居都处理完、即将返回的时间
 *
 * 这两个时间戳在 408 里主要用于：
 *   · 判断有向图是否有环（看有没有"回边"）
 *   · 求强连通分量（Tarjan 算法）
 *   · 拓扑排序的另一种实现
 *
 * 【本文件包含】
 *   ① 递归版 DFS（最常用，考试写这个）
 *   ② 非递归版 DFS（用显式栈模拟递归，理解"栈"到底怎么用的）
 *   ③ 带时间戳的 DFS（dfn / fin）
 *   ④ DFS 求连通分量个数（对非连通图，每个分量起一次 DFS）
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 06_dfs.c -o 06_dfs.exe
 *   ./06_dfs.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

#define MAXV 100

/* ============================================================
 * 一、邻接表结构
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

/*
 * CreateGraph —— 建一张无向图（7 个顶点）
 *
 *   A —— B —— C
 *   |    |    |
 *   D —— E —— F
 *         \
 *          G（孤立点，用来演示"非连通"）
 *
 * 边：(A,B) (A,D) (B,C) (B,E) (C,F) (D,E) (E,F)
 * 顶点 G 没有任何边 —— 它是一个单独的连通分量。
 */
void CreateGraph(ALGraph *G)
{
    int i;
    G->vexnum = 7;
    G->arcnum = 7;

    for (i = 0; i < G->vexnum; i++) {
        G->vex[i].data = 'A' + i;
        G->vex[i].first = NULL;
    }

    int e[7][2] = {
        {0,1}, {0,3}, {1,2}, {1,4}, {2,5}, {3,4}, {4,5}
    };

    for (i = 0; i < G->arcnum; i++) {
        AddEdge(G, e[i][0], e[i][1]);
        AddEdge(G, e[i][1], e[i][0]);
    }
}

void PrintGraph(const ALGraph *G)
{
    printf("图的邻接表：\n");
    for (int i = 0; i < G->vexnum; i++) {
        printf("  %c: ", G->vex[i].data);
        for (EdgeNode *p = G->vex[i].first; p != NULL; p = p->next) {
            printf("%c ", G->vex[p->adjvex].data);
        }
        printf("\n");
    }
    printf("\n");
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

/* ============================================================
 * 二、递归版 DFS
 * ============================================================ */

/*
 * DFS_Rec —— 递归的深度优先遍历
 * 参数：G、v（当前顶点）、visited[]（访问标记）
 *
 * 【递归函数的三段式】
 *   ① 处理当前点：标记 + 打印
 *   ② 遍历所有邻居：遇到没访问的就"钻进去"递归
 *   ③ （隐式地）返回：回到上一层，继续找下一个邻居
 *
 * 【为什么标记要放在最前面？】
 * 如果不先标记，遇到 A-B-A 这种来回的边，就会 A→B→A→B…… 无限递归。
 * 先标记，第二次走到 A 时直接跳过。
 *
 * 【递归的深度 = 图的最长路径长度】
 * 图很大（比如 10 万个点连成一条链）时，递归会栈溢出。
 * 实际工程中会用非递归版；但 408 考试图规模小，写递归最省事。
 */
void DFS_Rec(const ALGraph *G, int v, int visited[])
{
    visited[v] = 1;
    printf("%c ", G->vex[v].data);

    for (EdgeNode *p = G->vex[v].first; p != NULL; p = p->next) {
        int w = p->adjvex;
        if (!visited[w]) {
            DFS_Rec(G, w, visited);
        }
    }
}

/*
 * DFS_Traverse —— 对整张图做 DFS（处理非连通图）
 * 参数：G
 *
 * 【为什么要外面套一层循环？】
 * 因为图可能不连通。从一个点 DFS 只能走完它所在的连通分量，
 * 其他分量要用一个新起点重新起一次 DFS。
 * 无向图中，外层循环执行了几次（从多少个不同的点起 DFS），
 * 就说明图有几个连通分量。这个技巧在 14 号文件里专门用。
 */
void DFS_Traverse(const ALGraph *G)
{
    int visited[MAXV] = {0};
    printf("DFS（递归版）访问序列：");
    for (int i = 0; i < G->vexnum; i++) {
        if (!visited[i]) {
            DFS_Rec(G, i, visited);
        }
    }
    printf("\n\n");
}

/* ============================================================
 * 三、非递归版 DFS（显式栈）
 * ============================================================ */

/*
 * DFS_NonRec —— 用栈模拟递归
 * 参数：G、s（起点）
 *
 * 【递归和栈的关系】
 * 递归的本质就是"系统帮你维护了一个调用栈"。
 * 你每进一层递归，系统压一个栈帧；每返回一层，弹一个栈帧。
 * 我们完全可以自己用一个数组当栈，手动压、手动弹。
 *
 * 【写法一（最直观，但会把点重复入栈）】
 *   栈里存"待访问的点"。出栈时如果已经访问过就跳过。
 *
 *   压栈 s
 *   while 栈不空:
 *       u = 出栈
 *       if visited[u]: continue     ← 可能被压了多次，跳过
 *       visited[u] = 1; 访问 u
 *       把 u 的所有未访问邻居压栈
 *
 * 【易错点】这样写，访问序列和递归版【不一定相同】，因为栈是"后进先出"，
 * 递归也是"先挑第一个邻居"，顺序上其实是一致的——但前提是你压栈的顺序
 * 要和递归遍历邻居的顺序【相反】。否则先压进去的邻居会最后才出栈。
 *
 * 本函数为了和递归版对比，故意按"链表正序压栈"，
 * 这样出栈时恰好是链表逆序，你能看到两者的差异，从而理解"顺序由谁决定"。
 */
void DFS_NonRec(const ALGraph *G, int s)
{
    int visited[MAXV] = {0};
    int stack[MAXV * MAXV];       /* 可能重复入栈，所以开大一点 */
    int top = 0;

    stack[top++] = s;

    printf("DFS（非递归/栈）从 %c 出发：", G->vex[s].data);

    while (top > 0) {
        int u = stack[--top];     /* 出栈 */

        if (visited[u]) {
            continue;             /* 之前已经被访问过，跳过 */
        }

        visited[u] = 1;
        printf("%c ", G->vex[u].data);

        /* 把 u 的所有未访问邻居压栈 */
        for (EdgeNode *p = G->vex[u].first; p != NULL; p = p->next) {
            int w = p->adjvex;
            if (!visited[w]) {
                stack[top++] = w;
            }
        }
    }
    printf("\n\n");
}

/* ============================================================
 * 四、带时间戳的 DFS
 * ============================================================ */

int dfn[MAXV];    /* 第一次访问的时间（发现时间） */
int fin[MAXV];    /* 处理完所有邻居、即将返回的时间（完成时间） */
int timer;        /* 全局时钟，每访问/完成一个点就 +1 */

/*
 * DFS_Timestamp —— 带时间戳的 DFS
 * 参数：G、v
 *
 * 【时间戳的含义】
 *   dfn[v] < dfn[w] 说明 v 比 w 先被发现。
 *   fin[v] 一定大于 v 的所有后代顶点的 fin —— 这是 DFS 的"括号性质"。
 *
 * 【括号性质（408 常考）】
 * 对任意两个顶点 u、v，只有三种关系，不可能有其他：
 *   ① [dfn[u], fin[u]] 完全包含 [dfn[v], fin[v]]  →  v 是 u 的后代
 *   ② [dfn[v], fin[v]] 完全包含 [dfn[u], fin[u]]  →  u 是 v 的后代
 *   ③ 两个区间完全不相交                            →  两者在 DFS 树中无祖孙关系
 * 绝不会出现"部分重叠"。这就是"括号"这个名字的由来（像嵌套的括号）。
 */
void DFS_Timestamp(const ALGraph *G, int v)
{
    dfn[v] = ++timer;             /* 进入时打第一个时间戳 */

    for (EdgeNode *p = G->vex[v].first; p != NULL; p = p->next) {
        int w = p->adjvex;
        if (dfn[w] == 0) {         /* 0 表示还没访问过 */
            DFS_Timestamp(G, w);
        }
    }

    fin[v] = ++timer;             /* 离开时打第二个时间戳 */
}

/* ============================================================
 * 五、测试
 * ============================================================ */
int main(void)
{
    ALGraph G;
    int i;

    printf("##################################################\n");
    printf("#   深度优先搜索 DFS（Depth-First Search）       #\n");
    printf("##################################################\n\n");

    CreateGraph(&G);
    PrintGraph(&G);

    /* ---------- 1. 递归版 ---------- */
    printf("--- 1. 递归版 DFS（整张图，含孤立点 G）---\n");
    DFS_Traverse(&G);

    /* ---------- 2. 非递归版 ---------- */
    printf("--- 2. 非递归版 DFS（显式栈，从 A 出发）---\n");
    DFS_NonRec(&G, 0);

    printf("【对比】递归版从 A 出发是：A D E F C B（先钻 A 的第一个邻居 D）\n");
    printf("       非递归版是：A B C F E D —— 因为 A 的邻居 D、B 依次压栈，\n");
    printf("       栈是后进先出，B 先出栈，所以整条链的顺序被倒过来了。\n");
    printf("       这说明：DFS 序列【取决于你按什么顺序遍历邻居】。\n");
    printf("       只要两者遍历邻居的顺序一致，结果就一定一致。\n\n");

    /* ---------- 3. 时间戳 ---------- */
    printf("--- 3. 带时间戳的 DFS ---\n");
    for (i = 0; i < G.vexnum; i++) {
        dfn[i] = 0;
        fin[i] = 0;
    }
    timer = 0;
    for (i = 0; i < G.vexnum; i++) {
        if (dfn[i] == 0) {
            DFS_Timestamp(&G, i);
        }
    }

    printf("  顶点   dfn(发现)   fin(完成)\n");
    for (i = 0; i < G.vexnum; i++) {
        printf("   %c      %2d          %2d\n", G.vex[i].data, dfn[i], fin[i]);
    }
    printf("\n  观察 dfn/fin 的区间，你会发现它们像括号一样嵌套或分离：\n");
    for (i = 0; i < G.vexnum; i++) {
        printf("   %c: [%2d, %2d]\n", G.vex[i].data, dfn[i], fin[i]);
    }
    printf("\n");

    /* ---------- 4. 小结 ---------- */
    printf("--- 小结 ---\n");
    printf("  · DFS 用【栈】（递归就是系统栈），一条路走到黑\n");
    printf("  · 时间 O(n+e)（邻接表），空间 O(n)（递归深度最坏 n）\n");
    printf("  · 递归版最常考，非递归版考过'用栈实现 DFS'\n");
    printf("  · 时间戳 dfn/fin 用于判环、求强连通分量\n");
    printf("  · 连通分量个数 = 外层 for 循环里真正起 DFS 的次数\n");

    FreeGraph(&G);
    printf("\n图已销毁。\n");

    return 0;
}
