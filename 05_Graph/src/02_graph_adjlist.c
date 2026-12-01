/*
 * ============================================================
 * 02_graph_adjlist.c —— 图的存储：邻接表（Adjacency List）
 * ============================================================
 *
 * 【这个文件在干什么？】
 * 给每个顶点挂一条单链表，链上存的是"这个顶点的所有邻居"。
 *
 *   顶点 0 [A] → [1|→] → [2|→] → NULL      意思是：A 连着 B(1) 和 C(2)
 *   顶点 1 [B] → [0|→] → [3|→] → NULL
 *   顶点 2 [C] → [0|→] → [3|→] → NULL
 *   顶点 3 [D] → [1|→] → [2|→] → NULL
 *
 * 【生活比喻：通讯录】
 * 手机通讯录不是一张"所有人 × 所有人"的大表格（那太费纸），
 * 而是"每个人下面记着自己的联系人"。A 的联系人里记着 B、C，
 * 就说明 A 和 B、A 和 C 有来往。没人来往的人，联系人列表就是空的。
 * 这样只记"真实存在的联系"，不浪费空间。
 *
 * 【和邻接矩阵的核心区别】
 *   邻接矩阵：空间 O(n^2)，查任意两点有无边 O(1)，求度要看一整行 O(n)
 *   邻接表  ：空间 O(n+e)，查两点有无边 O(该点的度)，求度只需数自己那条链
 *
 * 【本文件包含】
 *   ① 边结点 EdgeNode 和顶点结点 VNode 的结构体定义
 *   ② 建无向图（一条边要插两次！）
 *   ③ 建有向图（一条边只插一次）
 *   ④ 打印邻接表
 *   ⑤ 求无向图的度、有向图的出度、入度（入度必须扫描全表！）
 *   ⑥ 对比：为什么邻接表"出度好求、入度难求"
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 02_graph_adjlist.c -o 02_graph_adjlist.exe
 *   ./02_graph_adjlist.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

#define MAXV 100

/* ============================================================
 * 一、结构体定义（这是本章最重要的两个结构体，务必背下来）
 * ============================================================
 *
 * 邻接表由"两套结点"组成，缺一不可：
 *
 *   ┌─────────────────┐        ┌──────────────────┐
 *   │  顶点结点 VNode  │  ───→  │  边结点 EdgeNode  │
 *   │  data: 顶点名    │        │  adjvex: 邻居编号  │
 *   │  first: 链表头   │        │  weight: 权值      │
 *   └─────────────────┘        │  next: 下一条边    │
 *                              └──────────────────┘
 *
 * 顶点结点放在一个数组里（这样能随机访问第 i 个顶点），
 * 边结点是链表结点（用 malloc 动态申请）。
 */
typedef struct EdgeNode {
    int adjvex;                 /* 这条边指向的【邻居顶点】在顶点数组里的下标 */
    int weight;                 /* 权值（无权图可以不用，填 1） */
    struct EdgeNode *next;      /* 指向"下一个邻居" */
} EdgeNode;

typedef struct VNode {
    char data;                  /* 顶点名字，比如 'A' */
    EdgeNode *first;            /* 指向本顶点邻接链表的第一个边结点 */
} VNode, AdjList[MAXV];         /* AdjList 是"VNode 数组"这个类型的别名 */

typedef struct {
    AdjList vertices;           /* 顶点数组，vertices[i] 是第 i 个顶点 */
    int vexnum;                 /* 顶点数 */
    int arcnum;                 /* 边数 */
} ALGraph;

/*
 * 【新手疑问】为什么 AdjList 定义成数组类型？
 * typedef struct VNode { ... } VNode, AdjList[MAXV];
 * 这一行同时做了两件事：
 *   1. 定义结构体类型 struct VNode，并起别名 VNode
 *   2. 定义类型 AdjList，它是"VNode 的数组"，长度 MAXV
 * 于是 ALGraph 里写 AdjList vertices; 就等于写了 VNode vertices[MAXV];
 * 这样写图的结构体更清晰，教材（严蔚敏版）就是这么写的。
 */

/* ============================================================
 * 二、建图
 * ============================================================ */

/*
 * AddEdgeOneWay —— 在顶点 u 的链表头部插入一个"指向 v"的边结点
 * 参数：G、u（起点下标）、v（终点下标）、w（权值）
 * 返回：1 成功，0 内存分配失败
 *
 * 【为什么用"头插法"？】
 * 因为头插法 O(1)，不用遍历链表找尾巴。邻接表里邻居的先后顺序
 * 其实无所谓（反正是"集合"），所以头插最省事。
 *
 * 【副作用】头插会导致链表顺序和输入顺序相反。这点在 408 选择题里
 * 会考："按输入顺序建邻接表，打印出来的邻接点顺序是什么？" —— 是倒序！
 */
int AddEdgeOneWay(ALGraph *G, int u, int v, int w)
{
    EdgeNode *e = (EdgeNode *)malloc(sizeof(EdgeNode));
    if (e == NULL) {
        printf("  [错误] 内存分配失败\n");
        return 0;
    }
    e->adjvex = v;             /* 这条边通向 v */
    e->weight = w;
    e->next = G->vertices[u].first;   /* ① 新结点先接上原来的链头 */
    G->vertices[u].first = e;         /* ② 链头指向新结点 */
    return 1;
}

/*
 * CreateUDG —— 建立无向图
 * 无向边 (u,v) 要插【两次】：u 的链里插 v，v 的链里插 u。
 * 这就是邻接表存无向图的"双倍存储"代价：每条边占两个边结点。
 * （对比：邻接矩阵一条无向边占两个格子，但矩阵本来就 n^2 格，无所谓）
 */
void CreateUDG(ALGraph *G)
{
    int i;

    G->vexnum = 5;
    G->arcnum = 6;

    /* ① 初始化顶点表：填名字，链表头置空 */
    for (i = 0; i < G->vexnum; i++) {
        G->vertices[i].data = 'A' + i;
        G->vertices[i].first = NULL;
    }

    /* ② 无向边：(A,B) (A,C) (A,D) (B,E) (C,E) (D,E)
     * 即下标：(0,1) (0,2) (0,3) (1,4) (2,4) (3,4) */
    int edges[6][2] = { {0,1}, {0,2}, {0,3}, {1,4}, {2,4}, {3,4} };

    for (i = 0; i < G->arcnum; i++) {
        int u = edges[i][0];
        int v = edges[i][1];
        AddEdgeOneWay(G, u, v, 1);   /* u 的链表里记 v */
        AddEdgeOneWay(G, v, u, 1);   /* v 的链表里记 u（无向图必须两条） */
    }
}

/*
 * CreateDG —— 建立有向图（Directed Graph）
 * 有向边 <u,v> 只插一次：只往 u 的链表里插 v。
 * 因为"u 能到 v"不代表"v 能到 u"。
 * 这就是为什么邻接表存有向图时，求"出度"很简单（数自己的链），
 * 求"入度"很麻烦（要翻所有人的链，看谁提到了我）。
 */
void CreateDG(ALGraph *G)
{
    int i;

    G->vexnum = 4;
    G->arcnum = 5;

    for (i = 0; i < G->vexnum; i++) {
        G->vertices[i].data = 'A' + i;
        G->vertices[i].first = NULL;
    }

    /* 有向边：A→B, A→C, B→D, C→D, D→A */
    int arcs[5][2] = { {0,1}, {0,2}, {1,3}, {2,3}, {3,0} };

    for (i = 0; i < G->arcnum; i++) {
        AddEdgeOneWay(G, arcs[i][0], arcs[i][1], 1);   /* 只插一次 */
    }
}

/* ============================================================
 * 三、打印
 * ============================================================ */

/*
 * PrintALGraph —— 按"顶点: (邻居1) → (邻居2) → NULL"的格式打印
 */
void PrintALGraph(const ALGraph *G, const char *title)
{
    int i;

    printf("\n===== %s 的邻接表 =====\n", title);
    printf("顶点数 = %d，边数 = %d\n\n", G->vexnum, G->arcnum);

    for (i = 0; i < G->vexnum; i++) {
        printf("  [%d] %c |", i, G->vertices[i].data);
        for (EdgeNode *p = G->vertices[i].first; p != NULL; p = p->next) {
            printf(" → %c(%d)", G->vertices[p->adjvex].data, p->adjvex);
        }
        printf(" → NULL\n");
    }
    printf("\n");
    printf("  （注意：因为用头插法，链上顺序和输入顺序是反的！）\n\n");
}

/* ============================================================
 * 四、求度
 * ============================================================ */

/*
 * DegreeUDG —— 无向图求度：数自己那条链上有几个结点
 * 复杂度：O(该顶点的度)，非常快。
 */
int DegreeUDG(const ALGraph *G, int v)
{
    int deg = 0;
    for (EdgeNode *p = G->vertices[v].first; p != NULL; p = p->next) {
        deg++;
    }
    return deg;
}

/*
 * OutDegreeDG —— 有向图求出度：同样数自己的链，O(出度)
 * 【考点】邻接表求有向图出度，只需要扫一行。
 */
int OutDegreeDG(const ALGraph *G, int v)
{
    int deg = 0;
    for (EdgeNode *p = G->vertices[v].first; p != NULL; p = p->next) {
        deg++;
    }
    return deg;
}

/*
 * InDegreeDG —— 有向图求入度：必须把【所有】顶点的链都翻一遍，
 * 看谁的链里出现了 v。复杂度 O(n+e)，代价很大。
 *
 * 【这就是 408 常考的那句话】
 *   "邻接表便于求有向图的出度，不便于求入度。"
 * 想同时方便求出入度怎么办？用【十字链表】（见 03 号文件）。
 */
int InDegreeDG(const ALGraph *G, int v)
{
    int i, deg = 0;
    for (i = 0; i < G->vexnum; i++) {
        for (EdgeNode *p = G->vertices[i].first; p != NULL; p = p->next) {
            if (p->adjvex == v) {
                deg++;              /* 有人指向 v，入度 +1 */
            }
        }
    }
    return deg;
}

/*
 * FreeALGraph —— 释放所有边结点
 * 每个顶点的链都要逐结点 free，最后别忘了把 first 置 NULL。
 */
void FreeALGraph(ALGraph *G)
{
    int i;
    for (i = 0; i < G->vexnum; i++) {
        EdgeNode *p = G->vertices[i].first;
        while (p != NULL) {
            EdgeNode *next = p->next;   /* 先存下一个，再 free 当前 */
            free(p);
            p = next;
        }
        G->vertices[i].first = NULL;
    }
}

/* ============================================================
 * 五、测试
 * ============================================================ */
int main(void)
{
    ALGraph UG, DG;
    int i;

    printf("##################################################\n");
    printf("#        邻接表（Adjacency List）演示            #\n");
    printf("##################################################\n");

    /* ---------- 1. 无向图 ---------- */
    CreateUDG(&UG);
    PrintALGraph(&UG, "无向图 (A-B, A-C, A-D, B-E, C-E, D-E)");

    printf("--- 无向图各顶点的度（数自己的链）---\n");
    int sum = 0;
    for (i = 0; i < UG.vexnum; i++) {
        int d = DegreeUDG(&UG, i);
        sum += d;
        printf("  顶点 %c 的度 = %d\n", UG.vertices[i].data, d);
    }
    printf("  度之和 = %d，边数 = %d，2×边数 = %d √\n",
           sum, UG.arcnum, 2 * UG.arcnum);
    printf("  （邻接表存无向图，边结点总数 = 2e = %d 个）\n\n", 2 * UG.arcnum);

    /* ---------- 2. 有向图 ---------- */
    CreateDG(&DG);
    PrintALGraph(&DG, "有向图 (A→B, A→C, B→D, C→D, D→A)");

    printf("--- 有向图出度 / 入度 ---\n");
    printf("  顶点   出度(数自己链)   入度(扫全表)\n");
    for (i = 0; i < DG.vexnum; i++) {
        printf("   %c        %d              %d\n",
               DG.vertices[i].data,
               OutDegreeDG(&DG, i),
               InDegreeDG(&DG, i));
    }
    printf("\n  ★ 出度 O(出度)，入度 O(n+e) —— 这就是邻接表的软肋\n");
    printf("  ★ 想同时快求出入度 → 用十字链表（有向图专属）\n\n");

    /* ---------- 3. 空间账 ---------- */
    printf("--- 空间开销 ---\n");
    printf("  顶点结点 %d 个 + 边结点 %d 个（无向图 2e = %d）\n",
           UG.vexnum, 2 * UG.arcnum, 2 * UG.arcnum);
    printf("  → 空间 O(n+e)，稀疏图（e 远小于 n^2）时完胜邻接矩阵\n");
    printf("  → 但查'两点间有没有边'要遍历链表，最坏 O(n)，不如矩阵 O(1)\n");

    FreeALGraph(&UG);
    FreeALGraph(&DG);

    printf("\n##################################################\n");
    printf("#                  演示结束                      #\n");
    printf("##################################################\n");

    return 0;
}
