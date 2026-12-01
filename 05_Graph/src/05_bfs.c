/*
 * ============================================================
 * 05_bfs.c —— 图的遍历之一：广度优先搜索 BFS（Breadth-First Search）
 * ============================================================
 *
 * 【BFS 在干什么？一句话：像水波一样，一圈一圈往外扩。】
 *
 * 从起点 s 出发：
 *   第 0 圈：s 自己
 *   第 1 圈：所有与 s 直接相邻、还没被访问过的点
 *   第 2 圈：所有与第 1 圈相邻、还没被访问过的点
 *   ……
 *
 * 【生活比喻：往湖里扔一颗石子】
 * 石子落点就是起点，水波一圈一圈荡开，先淹到离落点近的岸边，
 * 再淹到远的。"离落点几米"就是"离起点几条边"——所以 BFS 天然
 * 能求出【无权图的最短路径】（边数最少的那条）。
 *
 * 【生活比喻 2：地铁换乘】
 * 你在 A 站，想知道到各个站最少要坐几站。BFS 就是：
 * 先看 A 的直达站（1 站），再看直达站的直达站（2 站）……
 * 第一次到达某站时坐的站数，一定是最少的。
 *
 * 【为什么一定要用队列？】
 * 因为队列是"先进先出"（FIFO）。BFS 要求"先发现的先扩展"：
 * 第 1 圈的点必须全部处理完，才能轮到第 2 圈。
 * 如果用栈（后进先出），就会变成"一条道走到黑"，那就成 DFS 了。
 *
 * 【BFS 的三个必备零件】
 *   ① visited[] 数组：标记"这个点我来过了"，防止重复访问和死循环
 *      （图中可能有环，不标记会无限转）
 *   ② 队列：存"已发现但还没扩展邻居"的点
 *   ③ 对每个点：出队 → 把它的未访问邻居全部入队并标记
 *
 * 【本文件包含】
 *   ① 邻接表建图
 *   ② 手写循环队列（数组实现）
 *   ③ BFS 基本遍历：打印访问序列 + 每个点的层次
 *   ④ BFS 求无权图单源最短路径：dist[] 数组 + path[] 前驱数组
 *   ⑤ 用"邻接矩阵"再跑一次，对比遍历序列的不同
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 05_bfs.c -o 05_bfs.exe
 *   ./05_bfs.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

#define MAXV 100
#define INF  0x3f3f3f3f

/* ============================================================
 * 一、邻接表结构（和 02 号文件一样，这里再写一遍方便单独编译）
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

/* ============================================================
 * 二、循环队列（BFS 专用）
 * ============================================================
 *
 * 【为什么用循环队列？】
 * 普通数组队列，队头出队后 front 一直往后走，前面的空间就浪费了。
 * 循环队列让 rear 走到末尾后绕回 0，把空间反复利用起来。
 *
 * 【循环队列的三要素】
 *   front：指向队头元素
 *   rear ：指向"队尾元素的下一个空位"
 *   队空：front == rear
 *   队满：(rear + 1) % MAXQ == front   ← 故意空一格来区分空和满
 *
 * 【注意】这里 MAXQ 要开得比顶点数大，否则图大一点队列就满了。
 */
#define MAXQ (MAXV + 1)

typedef struct {
    int data[MAXQ];
    int front;
    int rear;
} Queue;

void InitQueue(Queue *q)
{
    q->front = 0;
    q->rear = 0;
}

int QueueEmpty(const Queue *q)
{
    return q->front == q->rear;
}

int QueueFull(const Queue *q)
{
    return (q->rear + 1) % MAXQ == q->front;
}

int EnQueue(Queue *q, int x)
{
    if (QueueFull(q)) {
        printf("  [错误] 队列满了，入队失败\n");
        return 0;
    }
    q->data[q->rear] = x;              /* 放进 rear 指的空位 */
    q->rear = (q->rear + 1) % MAXQ;    /* rear 后移，溢出就绕回 0 */
    return 1;
}

int DeQueue(Queue *q, int *x)
{
    if (QueueEmpty(q)) {
        return 0;
    }
    *x = q->data[q->front];            /* 取出队头 */
    q->front = (q->front + 1) % MAXQ;  /* front 后移，溢出就绕回 0 */
    return 1;
}

/* ============================================================
 * 三、建图
 * ============================================================ */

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
 * CreateGraph —— 建一张无向图（8 个顶点，9 条边）
 *
 *   A —— B —— C
 *   |  /  \     \
 *   D —— E —— F —— G
 *        |         |
 *        H ————————
 *
 * 精确的边：
 *   (A,B) (A,D) (B,C) (B,D) (B,E) (C,G) (D,E) (E,F) (E,H) (F,G) (G,H)
 */
void CreateGraph(ALGraph *G)
{
    int i;
    G->vexnum = 8;
    G->arcnum = 11;

    for (i = 0; i < G->vexnum; i++) {
        G->vex[i].data = 'A' + i;
        G->vex[i].first = NULL;
    }

    int e[11][2] = {
        {0,1}, {0,3}, {1,2}, {1,3}, {1,4},
        {2,6}, {3,4}, {4,5}, {4,7}, {5,6}, {6,7}
    };

    for (i = 0; i < G->arcnum; i++) {
        AddEdge(G, e[i][0], e[i][1]);
        AddEdge(G, e[i][1], e[i][0]);   /* 无向图，插两次 */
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
    printf("（注意：头插法，邻居顺序是输入顺序的逆序）\n\n");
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
 * 四、BFS 基本遍历
 * ============================================================ */

/*
 * BFS —— 从顶点 s 出发做广度优先遍历
 * 参数：G、s（起点下标）
 * 返回：无
 *
 * 【每一步在干什么】
 *   ① visited[s] = 1，s 入队
 *   ② 只要队列不空：
 *        a. 出队一个 u，访问它（打印）
 *        b. 遍历 u 的所有邻居 v：
 *             如果 visited[v] == 0：
 *                 visited[v] = 1（立刻标记！）
 *                 v 入队
 *
 * 【最容易写错的地方：标记时机】
 * 一定要【入队时】就标记 visited = 1，不能等【出队时】才标记。
 * 为什么？考虑 A 的邻居 B、C，B、C 又都连着 D：
 *   - 如果出队时才标记：B 入队、C 入队（此时 D 未标记）；
 *     B 出队，把 D 入队；C 出队，发现 D 还没标记，又把 D 入队 —— D 进队两次！
 *   - 如果入队时就标记：B 入队时把 D……不，D 是 B 出队时才处理，
 *     但只要"入队即标记"，D 第一次被入队后就不会再被入队。
 * 结论：**入队即标记**，这是 BFS 的铁律。
 */
void BFS(const ALGraph *G, int s)
{
    int visited[MAXV] = {0};
    int level[MAXV];           /* level[v] = v 在第几层（离起点几条边） */
    Queue q;

    InitQueue(&q);

    /* ① 起点入队并标记 */
    visited[s] = 1;
    level[s] = 0;
    EnQueue(&q, s);

    printf("BFS 从 %c 出发的访问序列：", G->vex[s].data);

    /* ② 队列不空就继续 */
    while (!QueueEmpty(&q)) {
        int u;
        DeQueue(&q, &u);

        /* a. 访问 u */
        printf("%c ", G->vex[u].data);

        /* b. 把 u 的未访问邻居全部入队 */
        for (EdgeNode *p = G->vex[u].first; p != NULL; p = p->next) {
            int v = p->adjvex;
            if (!visited[v]) {
                visited[v] = 1;         /* ← 入队即标记，关键！ */
                level[v] = level[u] + 1;/* 邻居的层数 = 我的层数 + 1 */
                EnQueue(&q, v);
            }
        }
    }
    printf("\n\n");

    /* ③ 打印层次，直观看出"一圈一圈" */
    printf("各顶点离起点 %c 的边数（层次）：\n", G->vex[s].data);
    for (int i = 0; i < G->vexnum; i++) {
        printf("  %c: %d 层\n", G->vex[i].data, level[i]);
    }
    printf("\n");
}

/* ============================================================
 * 五、BFS 求无权图单源最短路径
 * ============================================================ */

/*
 * BFSShortestPath —— 从 s 出发，求到所有点的最短路径（边数最少）
 * 参数：G、s
 *
 * 【核心原理】
 * BFS 是按"层"扩展的。顶点 v 第一次被访问时，一定是通过
 * 【边数最少】的那条路径到达的。为什么？
 * 因为第 k 层的点全部处理完，才会处理第 k+1 层。
 * 如果存在一条更短的路径（比如 2 条边），那 v 早就在第 2 层被发现了，
 * 不可能拖到第 3 层。
 *
 * 【两个辅助数组】
 *   dist[v]：s 到 v 的最短边数
 *   path[v]：v 的"前驱"（我是从谁走过来的），用来回溯路径
 *
 * 【回溯路径的方法】
 * 从终点 t 出发，不断 path[t] = path[path[t]]，直到回到 s，
 * 把沿途的点压进一个临时数组，再倒着打印 —— 就是一条最短路径。
 */
void BFSShortestPath(const ALGraph *G, int s)
{
    int visited[MAXV] = {0};
    int dist[MAXV];
    int path[MAXV];
    Queue q;

    /* ① 初始化 */
    for (int i = 0; i < G->vexnum; i++) {
        dist[i] = INF;
        path[i] = -1;
    }

    InitQueue(&q);
    visited[s] = 1;
    dist[s] = 0;
    EnQueue(&q, s);

    /* ② BFS 主体，边扩展边更新 dist/path */
    while (!QueueEmpty(&q)) {
        int u;
        DeQueue(&q, &u);
        for (EdgeNode *p = G->vex[u].first; p != NULL; p = p->next) {
            int v = p->adjvex;
            if (!visited[v]) {
                visited[v] = 1;
                dist[v] = dist[u] + 1;   /* 最短距离 = 前驱距离 + 1 */
                path[v] = u;             /* 记录前驱，方便回溯 */
                EnQueue(&q, v);
            }
        }
    }

    /* ③ 打印结果表 */
    printf("BFS 求无权图单源最短路径（起点 %c）：\n", G->vex[s].data);
    printf("  终点   最短边数   路径\n");
    for (int t = 0; t < G->vexnum; t++) {
        printf("   %c       ", G->vex[t].data);
        if (dist[t] == INF) {
            printf("不可达     —\n");
            continue;
        }
        printf("%d        ", dist[t]);

        /* 回溯：把路径上的点收集到一个栈（数组倒着存）里 */
        int stack[MAXV];
        int top = 0;
        int cur = t;
        while (cur != -1) {
            stack[top++] = cur;
            cur = path[cur];
        }
        /* 倒着打印，就是 s → ... → t */
        for (int k = top - 1; k >= 0; k--) {
            printf("%c", G->vex[stack[k]].data);
            if (k > 0) {
                printf(" → ");
            }
        }
        printf("\n");
    }
    printf("\n");
}

/* ============================================================
 * 六、测试
 * ============================================================ */
int main(void)
{
    ALGraph G;

    printf("##################################################\n");
    printf("#   广度优先搜索 BFS（Breadth-First Search）     #\n");
    printf("##################################################\n\n");

    CreateGraph(&G);
    PrintGraph(&G);

    /* ---------- 1. 基本 BFS ---------- */
    printf("--- 1. 从 A 出发 BFS ---\n");
    BFS(&G, 0);

    printf("--- 2. 从 E 出发 BFS（换起点，序列会变）---\n");
    BFS(&G, 4);

    /* ---------- 3. 最短路径 ---------- */
    printf("--- 3. BFS 求无权图最短路径 ---\n");
    BFSShortestPath(&G, 0);

    /* ---------- 4. 小结 ---------- */
    printf("--- 小结 ---\n");
    printf("  · BFS 用【队列】，先进先出，保证一圈一圈扩展\n");
    printf("  · 时间 O(n+e)（邻接表）：每个顶点进队一次、每条边看两次\n");
    printf("  · 空间 O(n)：visited 数组 + 队列\n");
    printf("  · 无权图最短路径、判断连通性、求连通分量，都用 BFS 打底\n");
    printf("  · 若用邻接矩阵，时间会变成 O(n^2)，因为每个点都要扫一整行\n");

    FreeGraph(&G);
    printf("\n图已销毁。\n");

    return 0;
}
