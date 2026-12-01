/*
 * ============================================================
 * 11_topo_sort.c —— 拓扑排序（Topological Sort）与 AOV 网
 * ============================================================
 *
 * 【什么是 AOV 网？】
 * AOV = Activity On Vertex，顶点表示活动，有向边表示活动之间的【先后关系】。
 * 例：<C1, C3> 表示"课程 C1 必须在 C3 之前学完"。
 *
 * AOV 网有两个硬性前提：
 *   ① 是有向图
 *   ② 不能有回路（有回路就意味着"C1 要先学 C2，C2 又要先学 C1"，死锁）
 *
 * 【什么是拓扑排序？】
 * 把 AOV 网的所有顶点排成一个线性序列，使得对图中任意一条有向边 <u,v>，
 * u 在序列里都排在 v 前面。这个序列就叫拓扑序列。
 *
 * 【生活比喻：穿衣服】
 * 穿衣有先后：内裤 → 裤子 → 鞋；袜子 → 鞋；衬衫 → 领带 → 外套。
 * "鞋"必须排在"袜子"和"裤子"后面，但"袜子"和"裤子"谁先谁后无所谓。
 * 拓扑排序就是给出一个"合法的穿衣顺序"。
 *
 * 【生活比喻 2：大学课程表】
 * "数据结构"要求先修"C 语言"，"操作系统"要求先修"数据结构"。
 * 教务排课时必须保证先修课排在前面 —— 这就是拓扑排序。
 *
 * 【Kahn 算法的思路：每次摘掉一个"没有前置任务"的点】
 *   ① 统计每个顶点的入度（入度 = 有几个前置任务）
 *   ② 把所有入度为 0 的点放进一个容器（栈或队列）
 *   ③ 从容器里取出一个点 v，输出它
 *   ④ 把 v 的所有出边删掉（等价于：v 的邻居的入度减 1）
 *   ⑤ 如果某个邻居的入度变成 0，把它放进容器
 *   ⑥ 重复 ③~⑤，直到容器空
 *   ⑦ 如果输出的点数 < n，说明图里有环，拓扑排序失败
 *
 * 【为什么"入度为 0"就代表"没有前置任务"？】
 * 入度 = 指向它的边数 = 有多少个活动必须在它之前完成。
 * 入度为 0，就是"没人挡着我，我现在就能做"。
 *
 * 【考点：拓扑序列唯一吗？】
 * 不唯一。容器里同时有多个入度为 0 的点时，先取谁都可以，
 * 所以同一个 AOV 网可能有多个合法拓扑序列。
 * 只有当"每一步容器里恰好只有一个点"时，拓扑序列才唯一。
 * 另外，如果 AOV 网是一条链，拓扑序列唯一。
 *
 * 【考点：怎么判断有环？】
 * 拓扑排序结束时，如果输出的顶点数少于 n，剩下的点入度都 > 0，
 * 它们互相等待，构成了环。这是判断有向图有环的标准方法。
 *
 * 【本文件包含】
 *   ① 邻接表存 AOV 网
 *   ② 用【栈】实现拓扑排序（408 教材常用栈），每步打印入度表
 *   ③ 用【队列】再实现一遍，得到另一个合法序列，证明"不唯一"
 *   ④ 造一个带环的图，验证"拓扑排序能判环"
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 11_topo_sort.c -o 11_topo_sort.exe
 *   ./11_topo_sort.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

#define MAXV 100

/* ============================================================
 * 一、邻接表
 * ============================================================ */
typedef struct EdgeNode {
    int adjvex;
    struct EdgeNode *next;
} EdgeNode;

typedef struct VNode {
    char data;
    EdgeNode *first;
} VNode;

typedef struct {
    VNode vex[MAXV];     /* 顶点数组：vex[i].data 是名字，vex[i].first 是出边链头 */
    int vexnum;
    int arcnum;
} ALGraph;

int AddArc(ALGraph *G, int u, int v)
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
 * InitGraph —— 初始化一张空图
 */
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

void PrintGraph(const ALGraph *G)
{
    printf("AOV 网的邻接表：\n");
    for (int i = 0; i < G->vexnum; i++) {
        printf("  %c: ", G->vex[i].data);
        for (EdgeNode *p = G->vex[i].first; p != NULL; p = p->next) {
            printf("%c ", G->vex[p->adjvex].data);
        }
        printf("\n");
    }
    printf("\n");
}

/*
 * CalcInDegree —— 计算所有顶点的入度
 * 参数：G、indeg[]（输出数组）
 *
 * 【为什么算入度要扫全表？】
 * 因为邻接表存的是"出边"。想知道"谁指向 v"，必须把所有顶点的链都翻一遍。
 * 这就是 02 号文件说的"邻接表求入度难"。拓扑排序恰好需要入度，
 * 所以一开始就要 O(n+e) 扫一遍把所有入度算出来，之后再增量维护。
 */
void CalcInDegree(const ALGraph *G, int indeg[])
{
    for (int i = 0; i < G->vexnum; i++) {
        indeg[i] = 0;
    }
    for (int i = 0; i < G->vexnum; i++) {
        for (EdgeNode *p = G->vex[i].first; p != NULL; p = p->next) {
            indeg[p->adjvex]++;
        }
    }
}

void PrintInDeg(const ALGraph *G, const int indeg[])
{
    printf("  入度表：");
    for (int i = 0; i < G->vexnum; i++) {
        printf("%c=%d  ", G->vex[i].data, indeg[i]);
    }
    printf("\n");
}

/* ============================================================
 * 二、拓扑排序（栈实现）
 * ============================================================ */

/*
 * TopoSortStack —— 用栈实现拓扑排序
 * 参数：G
 * 返回：1 成功（无环），0 失败（有环）
 *
 * 【为什么用栈？】
 * 教材（严蔚敏版）用的是栈，理由是"后发现的先处理"，实现简单。
 * 用队列也可以，只是得到的序列不同（两者都合法）。
 *
 * 【栈在这里的作用】
 * 它只负责"存放入度为 0 的候选点"，和 DFS 的栈完全不是一个用途。
 * 别把两者搞混：拓扑排序的栈里装的都是"随时可以输出"的点。
 */
int TopoSortStack(const ALGraph *G)
{
    int indeg[MAXV];
    int stack[MAXV];
    int top = 0;
    int printed = 0;      /* 已输出顶点数 */

    CalcInDegree(G, indeg);

    printf("========== 拓扑排序（栈实现）==========\n\n");
    PrintInDeg(G, indeg);
    printf("\n");

    /* ① 入度为 0 的全部入栈 */
    for (int i = 0; i < G->vexnum; i++) {
        if (indeg[i] == 0) {
            stack[top++] = i;
        }
    }

    printf("初始栈内容（从栈底到栈顶）：");
    for (int i = 0; i < top; i++) {
        printf("%c ", G->vex[stack[i]].data);
    }
    printf("\n\n");

    printf("拓扑序列：");

    /* ② 不断出栈 */
    while (top > 0) {
        int u = stack[--top];         /* 出栈：后进先出 */
        printf("%c ", G->vex[u].data);
        printed++;

        /* ③ 删掉 u 的所有出边：邻居入度减 1 */
        printf("\n    （输出 %c 后，", G->vex[u].data);
        int anyZero = 0;
        for (EdgeNode *p = G->vex[u].first; p != NULL; p = p->next) {
            int v = p->adjvex;
            indeg[v]--;
            printf("%c 入度→%d", G->vex[v].data, indeg[v]);
            if (indeg[v] == 0) {
                stack[top++] = v;     /* 新解锁的点入栈 */
                printf("（入栈）");
                anyZero = 1;
            }
            printf("  ");
        }
        if (!anyZero && G->vex[u].first == NULL) {
            printf("%c 没有出边", G->vex[u].data);
        }
        printf("）\n");
    }
    printf("\n\n");

    /* ④ 判环 */
    if (printed < G->vexnum) {
        printf("× 拓扑排序失败：只输出了 %d 个顶点，共 %d 个。\n", printed, G->vexnum);
        printf("  剩下的顶点入度都 > 0，它们互相等待 → 图中存在【回路】。\n");
        printf("  剩下的顶点：");
        for (int i = 0; i < G->vexnum; i++) {
            if (indeg[i] > 0) {
                printf("%c(入度%d) ", G->vex[i].data, indeg[i]);
            }
        }
        printf("\n\n");
        return 0;
    }

    printf("√ 拓扑排序成功，%d 个顶点全部输出，图中无环。\n\n", printed);
    return 1;
}

/* ============================================================
 * 三、拓扑排序（队列实现）—— 证明序列不唯一
 * ============================================================ */

/*
 * TopoSortQueue —— 用队列实现拓扑排序
 * 和栈版的唯一区别：出栈改成出队（先进先出）。
 * 因此"同样入度为 0 的候选点"，出队的顺序和出栈的顺序相反，
 * 得到的拓扑序列也就不同 —— 但两个序列都合法。
 */
void TopoSortQueue(const ALGraph *G)
{
    int indeg[MAXV];
    int queue[MAXV];
    int front = 0, rear = 0;
    int printed = 0;

    CalcInDegree(G, indeg);

    printf("========== 拓扑排序（队列实现）==========\n\n");

    for (int i = 0; i < G->vexnum; i++) {
        if (indeg[i] == 0) {
            queue[rear++] = i;
        }
    }

    printf("初始队列（队头 → 队尾）：");
    for (int i = front; i < rear; i++) {
        printf("%c ", G->vex[queue[i]].data);
    }
    printf("\n");

    printf("拓扑序列：");
    while (front < rear) {
        int u = queue[front++];        /* 出队 */
        printf("%c ", G->vex[u].data);
        printed++;

        for (EdgeNode *p = G->vex[u].first; p != NULL; p = p->next) {
            int v = p->adjvex;
            if (--indeg[v] == 0) {
                queue[rear++] = v;
            }
        }
    }
    printf("\n");

    if (printed == G->vexnum) {
        printf("√ 成功（和栈版序列不同，但同样合法）\n\n");
    } else {
        printf("× 有环，失败\n\n");
    }
}

/* ============================================================
 * 四、测试
 * ============================================================ */
int main(void)
{
    ALGraph G, C;

    printf("##################################################\n");
    printf("#   拓扑排序（Topological Sort）· AOV 网          #\n");
    printf("##################################################\n\n");

    /* ---------- 1. 无环 AOV 网 ---------- */
    /*
     * 6 门课的先修关系：
     *   A→C, A→D          （C、D 要先学 A）
     *   B→D, B→E
     *   C→F
     *   D→F
     *   E→F
     * 入度：A=0, B=0, C=1, D=2, E=1, F=3
     */
    InitGraph(&G, 6);
    AddArc(&G, 0, 2);   /* A→C */
    AddArc(&G, 0, 3);   /* A→D */
    AddArc(&G, 1, 3);   /* B→D */
    AddArc(&G, 1, 4);   /* B→E */
    AddArc(&G, 2, 5);   /* C→F */
    AddArc(&G, 3, 5);   /* D→F */
    AddArc(&G, 4, 5);   /* E→F */
    G.arcnum = 7;

    PrintGraph(&G);
    TopoSortStack(&G);
    TopoSortQueue(&G);

    printf("--- 为什么两个序列不同？---\n");
    printf("  初始入度为 0 的有 A、B 两个。\n");
    printf("  栈：B 后进先出 → 先输出 B；队列：A 先进先出 → 先输出 A。\n");
    printf("  两种都是合法拓扑序列 → 拓扑序列【不唯一】。\n\n");

    /* ---------- 2. 有环的图 ---------- */
    printf("##################################################\n");
    printf("#   反过来：有环的图，拓扑排序应当失败             #\n");
    printf("##################################################\n\n");

    /*
     * 三角形环：X→Y→Z→X，外加 W→X
     */
    InitGraph(&C, 4);
    C.vex[0].data = 'W';
    C.vex[1].data = 'X';
    C.vex[2].data = 'Y';
    C.vex[3].data = 'Z';
    AddArc(&C, 0, 1);   /* W→X */
    AddArc(&C, 1, 2);   /* X→Y */
    AddArc(&C, 2, 3);   /* Y→Z */
    AddArc(&C, 3, 1);   /* Z→X ← 成环 */
    C.arcnum = 4;

    PrintGraph(&C);
    TopoSortStack(&C);

    printf("--- 小结 ---\n");
    printf("  · 时间 O(n+e)：每个顶点进出容器一次，每条边被处理一次\n");
    printf("  · 空间 O(n)：入度数组 + 容器\n");
    printf("  · 拓扑序列不唯一；只有当每步容器里只有一个候选点时唯一\n");
    printf("  · 输出顶点数 < n <=> 有环（这是判断有向图有环的标准方法）\n");
    printf("  · 拓扑排序是判断 AOV 网是否可行的唯一手段\n");

    FreeGraph(&G);
    FreeGraph(&C);
    printf("\n内存已释放。\n");

    return 0;
}
