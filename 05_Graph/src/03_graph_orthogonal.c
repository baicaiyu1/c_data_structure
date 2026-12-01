/*
 * ============================================================
 * 03_graph_orthogonal.c —— 有向图的存储：十字链表（Orthogonal List）
 * ============================================================
 *
 * 【为什么需要十字链表？】
 * 上一节我们发现：普通邻接表存有向图时，"出度好求、入度难求"。
 * 因为邻接表只记录了"我指向谁"，没记录"谁指向我"。
 *
 * 有人想：那我再建一个"逆邻接表"（每个顶点挂"谁指向我"的链）不就行了？
 * 可以，但那要两套链表、两倍结点，而且两套数据还得同步维护，很笨。
 *
 * 十字链表的巧思：让【一个弧结点同时属于两条链】。
 *   · 挂在"弧尾顶点"的出边链上（tlink = 同尾链）
 *   · 同时挂在"弧头顶点"的入边链上（hlink = 同头链）
 *
 * 一个结点，两条链，出入度都 O(该点度数) 就能求出来，内存还是 O(n+e)。
 *
 * 【生活比喻：双向登记的关系网】
 * 假设 A 给 B 转了一笔钱。银行系统里这条转账记录要能被两种方式查到：
 *   · 查"A 都转给过谁" → 按【付款人】查（出边链 firstout）
 *   · 查"谁给 B 转过钱" → 按【收款人】查（入边链 firstin）
 * 如果存两份记录，改一条要改两处，容易不一致；
 * 十字链表的做法是"一条记录，两头都能索引到"，像十字路口一样四通八达。
 *
 * 【结构长什么样】
 *
 *  顶点结点： [data | firstin | firstout]
 *                 ↓          ↓
 *                 │          └──→ 出边链（我指向别人）：靠 tlink 串起来
 *                 └─────────────→ 入边链（别人指向我）：靠 hlink 串起来
 *
 *  弧结点：  [tailvex | headvex | hlink | tlink | weight]
 *            弧尾      弧头      同头链   同尾链
 *
 *  【关键理解】tlink 连的是"同一个弧尾"的下一条弧；
 *             hlink 连的是"同一个弧头"的下一条弧。
 *  所以：
 *    顺着 firstout 一路走 tlink，数出来的是【出度】；
 *    顺着 firstin  一路走 hlink，数出来的是【入度】。
 *
 * 【本文件包含】
 *   ① 十字链表的结构体定义
 *   ② 建图（每条弧插入两条链）
 *   ③ 打印出边链和入边链
 *   ④ 用十字链表求出度、入度
 *   ⑤ 和"普通邻接表 + 逆邻接表"做对比说明
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 03_graph_orthogonal.c -o 03_graph_orthogonal.exe
 *   ./03_graph_orthogonal.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

#define MAXV 100

/* ============================================================
 * 一、结构体定义
 * ============================================================ */

/*
 * ArcBox —— 弧结点（一条有向边 <tailvex, headvex>）
 *
 * 注意一个弧结点会被"两条链"同时引用：
 *   它在 tailvex 顶点的 firstout 链上（通过 tlink 串联）
 *   它在 headvex 顶点的 firstin  链上（通过 hlink 串联）
 * 所以千万别写"free 两次"，一个结点只 malloc 一次、只 free 一次。
 */
typedef struct ArcBox {
    int tailvex;                /* 弧尾（起点）的顶点下标 */
    int headvex;                /* 弧头（终点）的顶点下标 */
    struct ArcBox *hlink;       /* 指向"下一条同弧头的弧"（同一个终点） */
    struct ArcBox *tlink;       /* 指向"下一条同弧尾的弧"（同一个起点） */
    int weight;                 /* 权值 */
} ArcBox;

/*
 * VexNode —— 顶点结点
 * firstin ：入边链的头（所有指向我的弧）
 * firstout：出边链的头（所有我指出去的弧）
 */
typedef struct VexNode {
    char data;
    ArcBox *firstin;
    ArcBox *firstout;
} VexNode;

typedef struct {
    VexNode xlist[MAXV];
    int vexnum;
    int arcnum;
} OLGraph;

/* ============================================================
 * 二、建图
 * ============================================================ */

/*
 * AddArc —— 插入一条弧 <u,v>，同时挂到两条链上
 * 参数：G、u（弧尾）、v（弧头）、w（权值）
 * 返回：1 成功，0 失败
 *
 * 【插入的四个步骤，顺序很重要】
 *   ① malloc 一个弧结点 p，填 tailvex / headvex / weight
 *   ② p->tlink = 顶点 u 的出边链头   （头插法：新结点接上旧链头）
 *   ③ 顶点 u 的出边链头 = p
 *   ④ p->hlink = 顶点 v 的入边链头
 *   ⑤ 顶点 v 的入边链头 = p
 * 注意 ②③ 和 ④⑤ 是两条独立的链，互不干扰，都改的是同一个 p 的两个指针域。
 * 这两句谁先谁后都行，因为 hlink 和 tlink 是两个不同的成员。
 */
int AddArc(OLGraph *G, int u, int v, int w)
{
    ArcBox *p = (ArcBox *)malloc(sizeof(ArcBox));
    if (p == NULL) {
        printf("  [错误] 内存分配失败\n");
        return 0;
    }

    p->tailvex = u;
    p->headvex = v;
    p->weight = w;

    /* 挂到 u 的出边链（同尾链） */
    p->tlink = G->xlist[u].firstout;
    G->xlist[u].firstout = p;

    /* 挂到 v 的入边链（同头链） */
    p->hlink = G->xlist[v].firstin;
    G->xlist[v].firstin = p;

    return 1;
}

/*
 * CreateOLGraph —— 建一个有向图
 * 本例用 5 个顶点 A~E，弧：
 *   A→B(2)  A→D(1)  B→C(3)  C→A(4)  C→E(5)  D→E(6)  E→B(7)
 */
void CreateOLGraph(OLGraph *G)
{
    int i;

    G->vexnum = 5;
    G->arcnum = 7;

    for (i = 0; i < G->vexnum; i++) {
        G->xlist[i].data = 'A' + i;
        G->xlist[i].firstin = NULL;
        G->xlist[i].firstout = NULL;
    }

    int arcs[7][3] = {
        {0, 1, 2},   /* A→B 2 */
        {0, 3, 1},   /* A→D 1 */
        {1, 2, 3},   /* B→C 3 */
        {2, 0, 4},   /* C→A 4 */
        {2, 4, 5},   /* C→E 5 */
        {3, 4, 6},   /* D→E 6 */
        {4, 1, 7}    /* E→B 7 */
    };

    for (i = 0; i < G->arcnum; i++) {
        AddArc(G, arcs[i][0], arcs[i][1], arcs[i][2]);
    }
}

/* ============================================================
 * 三、打印
 * ============================================================ */

/*
 * PrintOLGraph —— 分别打印每个顶点的"出边链"和"入边链"
 *
 * 为什么分两行打印？因为这两条链是十字链表的全部意义所在：
 * 一条链给出"我指向谁"，一条链给出"谁指向我"。
 * 你能亲眼看到：同一条弧，在两个顶点的链里都出现了。
 */
void PrintOLGraph(const OLGraph *G)
{
    int i;

    printf("\n===== 十字链表 =====\n");
    printf("顶点数 = %d，弧数 = %d\n\n", G->vexnum, G->arcnum);

    for (i = 0; i < G->vexnum; i++) {
        printf("  顶点 %c\n", G->xlist[i].data);

        /* 出边链 */
        printf("    出边(我→谁): ");
        if (G->xlist[i].firstout == NULL) {
            printf("（无）");
        }
        for (ArcBox *p = G->xlist[i].firstout; p != NULL; p = p->tlink) {
            printf("<%c,%c>%d  ",
                   G->xlist[p->tailvex].data,
                   G->xlist[p->headvex].data,
                   p->weight);
        }
        printf("\n");

        /* 入边链 */
        printf("    入边(谁→我): ");
        if (G->xlist[i].firstin == NULL) {
            printf("（无）");
        }
        for (ArcBox *p = G->xlist[i].firstin; p != NULL; p = p->hlink) {
            printf("<%c,%c>%d  ",
                   G->xlist[p->tailvex].data,
                   G->xlist[p->headvex].data,
                   p->weight);
        }
        printf("\n\n");
    }
}

/* ============================================================
 * 四、求度
 * ============================================================ */

/*
 * OutDegree —— 出度：顺着 firstout 一路走 tlink
 * 复杂度 O(出度)，和普通邻接表一样快。
 */
int OutDegree(const OLGraph *G, int v)
{
    int deg = 0;
    for (ArcBox *p = G->xlist[v].firstout; p != NULL; p = p->tlink) {
        deg++;
    }
    return deg;
}

/*
 * InDegree —— 入度：顺着 firstin 一路走 hlink
 * 复杂度 O(入度)。
 *
 * 【这就是十字链表的价值】
 * 同样求入度，普通邻接表要 O(n+e) 扫全表；
 * 十字链表只要 O(入度)，一下从"翻遍通讯录"变成"查我自己的收件箱"。
 */
int InDegree(const OLGraph *G, int v)
{
    int deg = 0;
    for (ArcBox *p = G->xlist[v].firstin; p != NULL; p = p->hlink) {
        deg++;
    }
    return deg;
}

/*
 * FreeOLGraph —— 释放所有弧结点
 *
 * 【易错】每条弧在两个链里都出现，但它是【同一个结点】。
 * 如果按"出边链 free 一遍 + 入边链 free 一遍"，就会 double free 崩溃。
 * 正确做法：只按出边链遍历（每条弧恰好被它的弧尾顶点拥有一次），
 * 每个顶点沿 tlink 走一遍，就能不重不漏地释放所有弧结点。
 */
void FreeOLGraph(OLGraph *G)
{
    int i;
    for (i = 0; i < G->vexnum; i++) {
        ArcBox *p = G->xlist[i].firstout;
        while (p != NULL) {
            ArcBox *next = p->tlink;    /* 注意：走 tlink，不是 hlink */
            free(p);
            p = next;
        }
        G->xlist[i].firstout = NULL;
        G->xlist[i].firstin = NULL;     /* 入链头也清空，防止悬空指针 */
    }
}

/* ============================================================
 * 五、测试
 * ============================================================ */
int main(void)
{
    OLGraph G;
    int i;

    printf("##################################################\n");
    printf("#      十字链表（Orthogonal List）演示           #\n");
    printf("#      仅用于【有向图】                          #\n");
    printf("##################################################\n");

    CreateOLGraph(&G);
    PrintOLGraph(&G);

    printf("--- 出度 / 入度（两条链各数一遍，都是 O(度数)）---\n");
    printf("  顶点   出度   入度\n");
    for (i = 0; i < G.vexnum; i++) {
        printf("   %c      %d      %d\n",
               G.xlist[i].data, OutDegree(&G, i), InDegree(&G, i));
    }

    printf("\n--- 注意一个细节 ---\n");
    printf("  弧 <A,B> 这个结点，同时出现在 A 的出边链和 B 的入边链里，\n");
    printf("  但内存里只有【一份】。这就是十字链表比'邻接表+逆邻接表'省的地方。\n");
    printf("  空间：O(n+e)，和有向图邻接表一样。\n");

    FreeOLGraph(&G);
    printf("\n  内存已全部释放（每条弧只 free 一次，没有 double free）。\n");

    printf("\n##################################################\n");
    printf("#                  演示结束                      #\n");
    printf("##################################################\n");

    return 0;
}
