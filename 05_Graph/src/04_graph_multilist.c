/*
 * ============================================================
 * 04_graph_multilist.c —— 无向图的存储：邻接多重表（Adjacency Multilist）
 * ============================================================
 *
 * 【为什么无向图需要"邻接多重表"？】
 * 普通邻接表存无向图有个尴尬之处：每条无向边要存【两个】边结点。
 * 比如边 (A,B)，既要在 A 的链里出现一次，又要在 B 的链里出现一次。
 * 两个结点表示同一条边，会带来麻烦：
 *
 *   · 做"删除一条边"的操作时，你得找到两处、改两条链，容易漏。
 *   · 做"标记这条边已访问"时，标记了 A 链里的那个，B 链里那个还是未标记，
 *     遍历时可能重复处理同一条边。
 *   · 空间上明明只有 e 条边，却要 2e 个结点。
 *
 * 邻接多重表的思路和十字链表一样：**一条边只建一个结点，两个顶点都指向它**。
 *
 * 【生活比喻：一张合同，两家各执一份？不，是只有一份原件，双方都能查阅。】
 * A 和 B 签了一份合同。如果各存一份复印件（普通邻接表），改条款要改两份；
 * 邻接多重表的做法是"只存一份原件，放在一个共享柜子里，
 * A 和 B 的档案里各记一个'取件号'指向同一份"。改一次就全改了。
 *
 * 【结构长什么样】
 *
 *  顶点结点： [data | firstedge] ──┐
 *                                   ↓
 *  边结点：  [ivex | jvex | ilink | jlink | weight]
 *             端点i  端点j  i端链   j端链
 *
 *  一条边 (i,j) 同时挂在 i 的边链和 j 的边链上：
 *    · 在 i 的链里，沿 ilink 找"下一条也连着 i 的边"
 *    · 在 j 的链里，沿 jlink 找"下一条也连着 j 的边"
 *
 *  【关键技巧】怎么知道走到某个边结点时，自己是从哪一端来的？
 *  比较 p->ivex 和当前顶点 v：
 *    如果 p->ivex == v，说明我是"i 端"，下一条走 p->ilink，另一端是 p->jvex；
 *    如果 p->jvex == v，说明我是"j 端"，下一条走 p->jlink，另一端是 p->ivex。
 *  这个"判断 + 取另一个"的写法在邻接多重表的代码里到处都是，必须记熟。
 *
 * 【本文件包含】
 *   ① 邻接多重表的结构体定义
 *   ② 建无向图（一条边只 malloc 一次）
 *   ③ 打印每个顶点的边链（含"另一端是谁"）
 *   ④ 求度
 *   ⑤ 演示"删除一条边"只需改一次（对比普通邻接表要改两处）
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 04_graph_multilist.c -o 04_graph_multilist.exe
 *   ./04_graph_multilist.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

#define MAXV 100

/* ============================================================
 * 一、结构体定义
 * ============================================================ */

/*
 * EBox —— 边结点（一条无向边）
 * ivex / jvex：这条边的两个端点下标
 * ilink      ：下一条"也连着 ivex"的边
 * jlink      ：下一条"也连着 jvex"的边
 *
 * 注意：一条边只 malloc 一次，同时被两个顶点引用。
 * 释放时也只能 free 一次！办法是遍历时只从"i 端"出发（见 FreeAMLGraph）。
 */
typedef struct EBox {
    int ivex;
    int jvex;
    struct EBox *ilink;
    struct EBox *jlink;
    int weight;
} EBox;

typedef struct VexBox {
    char data;
    EBox *firstedge;
} VexBox;

typedef struct {
    VexBox adjmulist[MAXV];
    int vexnum;     /* 顶点数 */
    int edgenum;    /* 边数（注意：不是 2e！这是邻接多重表的好处） */
} AMLGraph;

/* ============================================================
 * 二、建图
 * ============================================================ */

/*
 * AddEdge —— 插入一条无向边 (i,j)
 * 参数：G、i、j（两个端点下标）、w（权值）
 * 返回：1 成功，0 失败
 *
 * 【四个步骤】
 *   ① malloc 一个边结点 p，填 ivex=i, jvex=j, weight=w
 *   ② p->ilink = 顶点 i 的边链头；顶点 i 的边链头 = p   （挂到 i 的链上）
 *   ③ p->jlink = 顶点 j 的边链头；顶点 j 的边链头 = p   （挂到 j 的链上）
 *
 * 只 malloc 一次！这就是和普通邻接表最本质的区别。
 */
int AddEdge(AMLGraph *G, int i, int j, int w)
{
    EBox *p = (EBox *)malloc(sizeof(EBox));
    if (p == NULL) {
        printf("  [错误] 内存分配失败\n");
        return 0;
    }

    p->ivex = i;
    p->jvex = j;
    p->weight = w;

    /* 挂到 i 的边链（用 ilink 串） */
    p->ilink = G->adjmulist[i].firstedge;
    G->adjmulist[i].firstedge = p;

    /* 挂到 j 的边链（用 jlink 串） */
    p->jlink = G->adjmulist[j].firstedge;
    G->adjmulist[j].firstedge = p;

    return 1;
}

/*
 * CreateAMLGraph —— 建无向图
 * 顶点 5 个 A~E，边 6 条：
 *   (A,B) (A,C) (B,C) (B,D) (C,E) (D,E)
 * 这是一个"两个三角形拼起来"的经典图。
 */
void CreateAMLGraph(AMLGraph *G)
{
    int k;

    G->vexnum = 5;
    G->edgenum = 6;

    for (k = 0; k < G->vexnum; k++) {
        G->adjmulist[k].data = 'A' + k;
        G->adjmulist[k].firstedge = NULL;
    }

    int edges[6][2] = { {0,1}, {0,2}, {1,2}, {1,3}, {2,4}, {3,4} };

    for (k = 0; k < G->edgenum; k++) {
        AddEdge(G, edges[k][0], edges[k][1], 1);
    }
}

/* ============================================================
 * 三、打印
 * ============================================================ */

/*
 * PrintAMLGraph —— 打印每个顶点的边链
 *
 * 【这段代码是邻接多重表的"标准模板"，请重点看 OtherEnd 和 NextEdge 的思路】
 * 因为 p 可能以 i 端出现，也可能以 j 端出现，所以：
 *   另一端 = (p->ivex == v) ? p->jvex : p->ivex
 *   下一条 = (p->ivex == v) ? p->ilink : p->jlink
 */
void PrintAMLGraph(const AMLGraph *G)
{
    int v;

    printf("\n===== 邻接多重表 =====\n");
    printf("顶点数 = %d，边数 = %d（只用了 %d 个边结点，不是 %d 个！）\n\n",
           G->vexnum, G->edgenum, G->edgenum, 2 * G->edgenum);

    for (v = 0; v < G->vexnum; v++) {
        printf("  顶点 %c 的边链: ", G->adjmulist[v].data);

        for (EBox *p = G->adjmulist[v].firstedge; p != NULL; ) {
            /* 判断从哪一端进来的，取出"另一端"和"下一条" */
            int other = (p->ivex == v) ? p->jvex : p->ivex;
            printf("-(%c,%c)- ",
                   G->adjmulist[v].data,
                   G->adjmulist[other].data);

            /* 关键：走到下一条 */
            p = (p->ivex == v) ? p->ilink : p->jlink;
        }
        printf("\n");
    }
    printf("\n");
}

/* ============================================================
 * 四、求度
 * ============================================================ */

/*
 * Degree —— 求顶点 v 的度
 * 沿 v 的边链走，每条边贡献 1 度。
 *
 * 注意这里也必须用"判断端点"的方式取下一跳，不能死写 p->ilink！
 * 如果写死 ilink，当某条边是以 j 端挂在 v 的链上时，就会走错链甚至死循环。
 */
int Degree(const AMLGraph *G, int v)
{
    int deg = 0;
    for (EBox *p = G->adjmulist[v].firstedge; p != NULL; ) {
        deg++;
        p = (p->ivex == v) ? p->ilink : p->jlink;
    }
    return deg;
}

/* ============================================================
 * 五、删除一条边（邻接多重表的最大优势）
 * ============================================================ */

/*
 * DeleteEdge —— 删除无向边 (i,j)
 * 返回：1 删成功，0 没找到
 *
 * 【对比】普通邻接表删一条边要：
 *   在 i 的链里找 j、摘下来 free；在 j 的链里找 i、摘下来 free —— 两处。
 * 邻接多重表只需要：在 i 的链里找到那个结点、从【两条】链上摘下来、free 一次。
 *
 * 本函数为了简洁，只在 i 的链里找（因为这条边一定挂在 i 的链上），
 * 找到后同时摘 ilink 侧的链和 jlink 侧的链。
 *
 * 【摘链的通用套路】用"前驱指针 pre"辅助删除：
 *   如果 pre == NULL，说明删的是链头 → 改 firstedge
 *   否则 pre->xxx = p->xxx
 */
int DeleteEdge(AMLGraph *G, int i, int j)
{
    /* ---------- 第一步：在 i 的链里找这条边 ---------- */
    EBox *pre = NULL;
    EBox *p = G->adjmulist[i].firstedge;
    int fromI = 1;      /* 记录我们是沿 ilink 还是 jlink 走的 */

    while (p != NULL) {
        /* 判断这条边是不是 (i,j)：两个端点对上即可，方向无所谓 */
        if ((p->ivex == i && p->jvex == j) || (p->ivex == j && p->jvex == i)) {
            break;
        }
        /* 走向下一条，同时记下是从哪条链走的 */
        pre = p;
        if (p->ivex == i) {
            p = p->ilink;
        } else {
            p = p->jlink;
            fromI = 0;      /* 说明 i 是这条边的 jvex 端 */
        }
    }

    if (p == NULL) {
        return 0;           /* 没找到这条边 */
    }

    /* ---------- 第二步：从 i 的链上摘下来 ---------- */
    if (pre == NULL) {
        G->adjmulist[i].firstedge = fromI ? p->ilink : p->jlink;
    } else {
        if (pre->ivex == i) {
            pre->ilink = (fromI ? p->ilink : p->jlink);
        } else {
            pre->jlink = (fromI ? p->ilink : p->jlink);
        }
    }

    /* ---------- 第三步：从 j 的链上摘下来 ---------- */
    /* 这条边的另一端是 j，我们沿 j 的链再走一遍，找到 p 的前驱 */
    int other = (p->ivex == i) ? p->jvex : p->ivex;
    EBox *pre2 = NULL;
    EBox *q = G->adjmulist[other].firstedge;
    int fromOther = 1;

    while (q != NULL && q != p) {
        pre2 = q;
        if (q->ivex == other) {
            q = q->ilink;
        } else {
            q = q->jlink;
            fromOther = 0;
        }
    }

    /* q 一定等于 p（因为这条边就在 other 的链里） */
    if (q == p) {
        if (pre2 == NULL) {
            G->adjmulist[other].firstedge = fromOther ? p->ilink : p->jlink;
        } else {
            if (pre2->ivex == other) {
                pre2->ilink = (fromOther ? p->ilink : p->jlink);
            } else {
                pre2->jlink = (fromOther ? p->ilink : p->jlink);
            }
        }
    }

    /* ---------- 第四步：只 free 一次 ---------- */
    free(p);
    G->edgenum--;
    return 1;
}

/*
 * FreeAMLGraph —— 释放整张图
 *
 * 【重要】每条边只在 i 端遍历时 free 一次。
 * 做法：对于每个顶点 v，只看那些"满足 ivex == v"的边结点去 free，
 * 因为每条边只可能被它的 ivex 顶点"认领"一次，不会重复。
 * 但这样会漏掉"ivex 顶点链上走不到"的边吗？不会——每条边一定挂在
 * 它的 ivex 顶点的链上，所以按顺序遍历每个顶点、只 free ivex==v 的结点，
 * 就能恰好每条边 free 一次。
 *
 * 不过这条路要小心：链的遍历本身也得能走完全程。所以更稳妥的做法是：
 * 先收集所有边（用一个指针数组），去重后统一 free。
 * 这里为了教学，用"只从 ivex 端 free"的写法，并在遍历时把链走完整。
 */
void FreeAMLGraph(AMLGraph *G)
{
    int v;
    for (v = 0; v < G->vexnum; v++) {
        EBox *p = G->adjmulist[v].firstedge;
        while (p != NULL) {
            EBox *next = (p->ivex == v) ? p->ilink : p->jlink;
            if (p->ivex == v) {
                free(p);            /* 只在 ivex 端 free，保证每条边一次 */
            }
            p = next;
        }
        G->adjmulist[v].firstedge = NULL;
    }
}

/* ============================================================
 * 六、测试
 * ============================================================ */
int main(void)
{
    AMLGraph G;
    int v;

    printf("##################################################\n");
    printf("#   邻接多重表（Adjacency Multilist）演示        #\n");
    printf("#   仅用于【无向图】，一条边只存一个结点          #\n");
    printf("##################################################\n");

    CreateAMLGraph(&G);
    PrintAMLGraph(&G);

    printf("--- 各顶点度数 ---\n");
    int sum = 0;
    for (v = 0; v < G.vexnum; v++) {
        int d = Degree(&G, v);
        sum += d;
        printf("  顶点 %c 的度 = %d\n", G.adjmulist[v].data, d);
    }
    printf("  度之和 = %d = 2×边数 = %d √\n\n", sum, 2 * G.edgenum);

    printf("--- 删除边 (A,C) 演示 ---\n");
    printf("  删除前边数 = %d\n", G.edgenum);
    if (DeleteEdge(&G, 0, 2)) {
        printf("  删除成功，删除后边数 = %d\n", G.edgenum);
    }
    printf("  删除后的边链：\n");
    PrintAMLGraph(&G);

    printf("--- 再删一次同一条边 ---\n");
    if (!DeleteEdge(&G, 0, 2)) {
        printf("  找不到 (A,C)，删除失败（正确，它已经被删了）\n");
    }

    printf("\n--- 小结 ---\n");
    printf("  邻接多重表：无向图专用，一个边结点，两条链共享，\n");
    printf("  删除边/标记边只改一处，空间 O(n+e) 且常数比邻接表小一半。\n");

    FreeAMLGraph(&G);
    printf("\n  内存已释放。\n");

    printf("\n##################################################\n");
    printf("#                  演示结束                      #\n");
    printf("##################################################\n");

    return 0;
}
