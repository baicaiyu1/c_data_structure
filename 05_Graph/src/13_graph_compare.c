/*
 * ============================================================
 * 13_graph_compare.c —— 同一张图，两种存储，两种遍历结果
 * ============================================================
 *
 * 【这个文件要回答一个 408 选择题常考的问题】
 *   "同一个图，用邻接矩阵存和用邻接表存，BFS/DFS 的遍历序列一样吗？"
 *
 * 答案：**不一定一样**。因为"先访问哪个邻居"取决于存储结构给出的邻居顺序：
 *   · 邻接矩阵：邻居顺序 = 顶点编号 0,1,2,...,n-1 的自然顺序
 *   · 邻接表  ：邻居顺序 = 链表里的顺序（用头插法建表就是输入顺序的【逆序】）
 *
 * 顺序不同，遍历时"先钻哪条分支"就不同，序列自然不同。
 *
 * 这一点非常重要，因为 408 经常给你一个图 + 一种存储方式，
 * 让你手推遍历序列。你要是脑补成另一种存储的顺序，就全错了。
 *
 * 【这个文件还顺便算一笔"空间账"】
 *   · 邻接矩阵：永远 n^2 个格子，不管有多少边
 *   · 邻接表  ：n 个顶点结点 + 2e 个边结点（无向图）
 * 用具体数字告诉你"稀疏图用邻接表省多少"。
 *
 * 【本文件包含】
 *   ① 同一组边，分别建邻接矩阵和邻接表
 *   ② 两种结构各跑 BFS，打印序列，对比
 *   ③ 两种结构各跑 DFS，打印序列，对比
 *   ④ 打印两种结构的空间开销（格子数 / 结点数）
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 13_graph_compare.c -o 13_graph_compare.exe
 *   ./13_graph_compare.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

#define MAXV 100

/* ============================================================
 * 一、两张"皮"：矩阵版和链表版
 * ============================================================ */

/* ---------- 邻接矩阵 ---------- */
typedef struct {
    char vex[MAXV];
    int  edge[MAXV][MAXV];
    int  vexnum, arcnum;
} MGraph;

/* ---------- 邻接表 ---------- */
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
    int vexnum, arcnum;
} ALGraph;

/* ============================================================
 * 二、同一组边
 * ============================================================ */

/*
 * 图（无向，6 个顶点）：
 *
 *      A —— B
 *      | \   \
 *      |  \   D —— E —— F
 *      |   \ /      /
 *      C —— +  ————
 *
 * 精确的边（11 条）：
 *   (A,B) (A,C) (A,D) (B,D) (C,D) (D,E) (E,F) (B,F)
 *
 * 用下标：(0,1) (0,2) (0,3) (1,3) (2,3) (3,4) (4,5) (1,5)
 */
static int EDGES[8][2] = {
    {0,1}, {0,2}, {0,3}, {1,3},
    {2,3}, {3,4}, {4,5}, {1,5}
};
static const int N = 6;
static const int M = 8;

void BuildMatrix(MGraph *G)
{
    int i, j;

    G->vexnum = N;
    G->arcnum = M;

    for (i = 0; i < N; i++) {
        G->vex[i] = 'A' + i;
        for (j = 0; j < N; j++) {
            G->edge[i][j] = 0;
        }
    }
    for (i = 0; i < M; i++) {
        int u = EDGES[i][0], v = EDGES[i][1];
        G->edge[u][v] = 1;
        G->edge[v][u] = 1;
    }
}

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

void BuildList(ALGraph *G)
{
    int i;

    G->vexnum = N;
    G->arcnum = M;

    for (i = 0; i < N; i++) {
        G->vex[i].data = 'A' + i;
        G->vex[i].first = NULL;
    }
    for (i = 0; i < M; i++) {
        AddEdge(G, EDGES[i][0], EDGES[i][1]);
        AddEdge(G, EDGES[i][1], EDGES[i][0]);
    }
}

void PrintMatrixGraph(const MGraph *G)
{
    printf("邻接矩阵：\n      ");
    for (int j = 0; j < G->vexnum; j++) {
        printf("%3c", G->vex[j]);
    }
    printf("\n");
    for (int i = 0; i < G->vexnum; i++) {
        printf("  %c | ", G->vex[i]);
        for (int j = 0; j < G->vexnum; j++) {
            printf("%3d", G->edge[i][j]);
        }
        printf("\n");
    }
    printf("\n");
}

void PrintListGraph(const ALGraph *G)
{
    printf("邻接表（头插法，所以邻居是输入顺序的逆序）：\n");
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
 * 三、两套 BFS
 * ============================================================ */

/* ---------- 矩阵版 BFS ---------- */
void BFS_Matrix(const MGraph *G, int s)
{
    int visited[MAXV] = {0};
    int queue[MAXV], front = 0, rear = 0;

    visited[s] = 1;
    queue[rear++] = s;

    printf("  矩阵版 BFS：");
    while (front < rear) {
        int u = queue[front++];
        printf("%c ", G->vex[u]);

        /* 关键：按 0,1,2,...,n-1 的自然顺序扫一整行 */
        for (int v = 0; v < G->vexnum; v++) {
            if (G->edge[u][v] && !visited[v]) {
                visited[v] = 1;
                queue[rear++] = v;
            }
        }
    }
    printf("\n");
}

/* ---------- 链表版 BFS ---------- */
void BFS_List(const ALGraph *G, int s)
{
    int visited[MAXV] = {0};
    int queue[MAXV], front = 0, rear = 0;

    visited[s] = 1;
    queue[rear++] = s;

    printf("  链表版 BFS：");
    while (front < rear) {
        int u = queue[front++];
        printf("%c ", G->vex[u].data);

        /* 关键：按链表顺序遍历邻居（头插法 = 输入逆序） */
        for (EdgeNode *p = G->vex[u].first; p != NULL; p = p->next) {
            int v = p->adjvex;
            if (!visited[v]) {
                visited[v] = 1;
                queue[rear++] = v;
            }
        }
    }
    printf("\n");
}

/* ============================================================
 * 四、两套 DFS
 * ============================================================ */

void DFS_Matrix_Rec(const MGraph *G, int v, int visited[])
{
    visited[v] = 1;
    printf("%c ", G->vex[v]);

    /* 同样按编号顺序 */
    for (int w = 0; w < G->vexnum; w++) {
        if (G->edge[v][w] && !visited[w]) {
            DFS_Matrix_Rec(G, w, visited);
        }
    }
}

void DFS_Matrix(const MGraph *G, int s)
{
    int visited[MAXV] = {0};
    printf("  矩阵版 DFS：");
    DFS_Matrix_Rec(G, s, visited);
    printf("\n");
}

void DFS_List_Rec(const ALGraph *G, int v, int visited[])
{
    visited[v] = 1;
    printf("%c ", G->vex[v].data);

    for (EdgeNode *p = G->vex[v].first; p != NULL; p = p->next) {
        if (!visited[p->adjvex]) {
            DFS_List_Rec(G, p->adjvex, visited);
        }
    }
}

void DFS_List(const ALGraph *G, int s)
{
    int visited[MAXV] = {0};
    printf("  链表版 DFS：");
    DFS_List_Rec(G, s, visited);
    printf("\n");
}

/* ============================================================
 * 五、空间账
 * ============================================================ */
void ReportSpace(const MGraph *MG, const ALGraph *LG)
{
    int n = MG->vexnum;
    int e = MG->arcnum;

    int matrixCells = n * n;
    int listVex = n;
    int listEdgeNodes = 0;
    for (int i = 0; i < LG->vexnum; i++) {
        for (EdgeNode *p = LG->vex[i].first; p != NULL; p = p->next) {
            listEdgeNodes++;
        }
    }

    printf("--- 空间账 ---\n");
    printf("  n = %d 个顶点，e = %d 条边（无向图）\n", n, e);
    printf("  邻接矩阵：%d × %d = %d 个格子\n", n, n, matrixCells);
    printf("  邻接表  ：%d 个顶点结点 + %d 个边结点 = %d 个结点\n",
           listVex, listEdgeNodes, listVex + listEdgeNodes);
    printf("  本例邻接表省了 %d 个存储单元（%.1f%%）。\n",
           matrixCells - (listVex + listEdgeNodes),
           100.0 * (matrixCells - (listVex + listEdgeNodes)) / matrixCells);

    printf("\n  推而广之：\n");
    printf("    稠密图 e ≈ n^2：两者差不多，但矩阵查边 O(1)，更划算\n");
    printf("    稀疏图 e ≈ n  ：矩阵要 n^2 格，链表只要 2n，差距巨大\n\n");
}

/* ============================================================
 * 六、测试
 * ============================================================ */
int main(void)
{
    MGraph MG;
    ALGraph LG;

    printf("##################################################\n");
    printf("#   同一张图：邻接矩阵 vs 邻接表                   #\n");
    printf("##################################################\n\n");

    BuildMatrix(&MG);
    BuildList(&LG);

    PrintMatrixGraph(&MG);
    PrintListGraph(&LG);

    printf("--- BFS 对比（都从 A 出发）---\n");
    BFS_Matrix(&MG, 0);
    BFS_List(&LG, 0);
    printf("\n");

    printf("--- DFS 对比（都从 A 出发）---\n");
    DFS_Matrix(&MG, 0);
    DFS_List(&LG, 0);
    printf("\n");

    printf("--- 为什么序列不一样？---\n");
    printf("  A 的邻居有 B、C、D。\n");
    printf("  矩阵按编号顺序扫：先遇到 B(1)，再 C(2)，再 D(3)。\n");
    printf("  链表用头插法建表，链上是 D→C→B，所以先遇到 D。\n");
    printf("  '先遇到谁就先访问谁'，顺序一变，整棵遍历树就变了。\n");
    printf("  ★ 408 手推遍历序列时，必须看清楚题目给的是哪种存储、邻居是什么顺序。\n\n");

    ReportSpace(&MG, &LG);

    printf("--- 结论速记 ---\n");
    printf("  · 邻接矩阵：空间 O(n^2)，查边 O(1)，遍历 O(n^2)，适合稠密图\n");
    printf("  · 邻接表  ：空间 O(n+e)，查边 O(度)，遍历 O(n+e)，适合稀疏图\n");
    printf("  · 遍历序列取决于'邻居的访问顺序'，而顺序由存储结构决定\n");

    /* 释放链表 */
    for (int i = 0; i < LG.vexnum; i++) {
        EdgeNode *p = LG.vex[i].first;
        while (p != NULL) {
            EdgeNode *n = p->next;
            free(p);
            p = n;
        }
        LG.vex[i].first = NULL;
    }

    return 0;
}
