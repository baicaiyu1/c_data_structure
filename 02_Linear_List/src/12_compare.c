/*
 * ============================================================
 * 12_compare.c —— 顺序表 vs 链表：同一组操作，谁更快？
 * ============================================================
 *
 * 【这个文件在做什么？】
 * 用同一组数据（20000 个整数），分别用【动态顺序表】和【单链表】实现，
 * 做同样的操作，统计：
 *   - 元素移动次数 / 指针步进次数
 *   - 实际耗时（clock 计时）
 *
 * 对比的操作：
 *   ① 建表（尾插 20000 个）
 *   ② 在表头插入 2000 个（顺序表要整体后移，链表 O(1)）
 *   ③ 删除表头 2000 个
 *   ④ 随机按位访问 1000 次（顺序表 O(1)，链表 O(n)）
 *
 * 【预期结论】
 *   插入/删除：链表碾压顺序表（顺序表每次都要搬 n 个元素）。
 *   随机访问：顺序表碾压链表（链表每次都要从头数）。
 *
 * 【生活比喻】
 *   顺序表像"电影院连座"：找座位快（对号入座），但中间加座要整排挪。
 *   链表像"手拉手的一串人"：加人撤人快（松开手重牵），但找第 5 个人
 *   只能从头一个一个数。
 *
 * 【说明】
 *   耗时受机器、编译器优化影响，每次运行可能不同，但数量级关系稳定。
 *   真正有说服力的是"操作次数"，它是确定性的。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall 12_compare.c -o 12_compare.exe
 *   ./12_compare.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>           /* clock() 计时 */

#define N 20000             /* 基础数据量 */
#define FRONT_OPS 2000      /* 表头插入/删除的次数 */
#define ACCESS_OPS 1000     /* 随机访问次数 */

/* ============================================================
 * 一、全局计数器（统计"工作量"，与机器无关）
 * ============================================================ */
static long long g_seqMoves = 0;    /* 顺序表元素移动次数 */
static long long g_linkSteps = 0;   /* 链表指针步进次数 */

/* ============================================================
 * 二、动态顺序表
 * ============================================================ */
typedef struct {
    int *data;
    int length;
    int maxSize;
} SeqList;

/* 初始化，容量固定为 cap（本实验不需要扩容，避免扩容干扰计时） */
int SeqInit(SeqList *L, int cap)
{
    L->data = (int *)malloc((size_t)cap * sizeof(int));
    if (L->data == NULL) {
        return 0;
    }
    L->length = 0;
    L->maxSize = cap;
    return 1;
}

void SeqFree(SeqList *L)
{
    free(L->data);
    L->data = NULL;
    L->length = 0;
    L->maxSize = 0;
}

/*
 * SeqInsertAt —— 在第 i 个位置插入（位序 1 开始）
 * 每次元素后移都 g_seqMoves++
 */
int SeqInsertAt(SeqList *L, int i, int e)
{
    if (i < 1 || i > L->length + 1 || L->length >= L->maxSize) {
        return 0;
    }

    for (int j = L->length; j >= i; j--) {
        L->data[j] = L->data[j - 1];
        g_seqMoves++;                   /* 统计一次移动 */
    }
    L->data[i - 1] = e;
    L->length++;
    return 1;
}

/*
 * SeqDeleteAt —— 删除第 i 个
 * 每次元素前移都 g_seqMoves++
 */
int SeqDeleteAt(SeqList *L, int i)
{
    if (i < 1 || i > L->length) {
        return 0;
    }
    for (int j = i; j < L->length; j++) {
        L->data[j - 1] = L->data[j];
        g_seqMoves++;                   /* 统计一次移动 */
    }
    L->length--;
    return 1;
}

/* 按位访问，O(1) */
int SeqGet(SeqList L, int i, int *e)
{
    if (i < 1 || i > L.length) {
        return 0;
    }
    *e = L.data[i - 1];
    return 1;
}

/* ============================================================
 * 三、单链表
 * ============================================================ */
typedef struct LNode {
    int data;
    struct LNode *next;
} LNode, *LinkList;

/* 初始化头结点 */
LinkList LinkInit(void)
{
    LinkList head = (LinkList)malloc(sizeof(LNode));
    if (head == NULL) {
        return NULL;
    }
    head->data = 0;
    head->next = NULL;
    return head;
}

/* 尾插（建表时用，维护尾指针，O(1)） */
int LinkAppend(LNode **tail, int e)
{
    LNode *s = (LNode *)malloc(sizeof(LNode));
    if (s == NULL) {
        return 0;
    }
    s->data = e;
    s->next = NULL;

    (*tail)->next = s;
    *tail = s;
    return 1;
}

/* 在头结点之后插入（表头插入），O(1) */
int LinkInsertFront(LinkList head, int e)
{
    LNode *s = (LNode *)malloc(sizeof(LNode));
    if (s == NULL) {
        return 0;
    }
    s->data = e;
    s->next = head->next;
    head->next = s;
    g_linkSteps++;                      /* 记 1 次指针操作 */
    return 1;
}

/* 删除第一个数据结点，O(1) */
int LinkDeleteFront(LinkList head)
{
    LNode *q = head->next;
    if (q == NULL) {
        return 0;
    }
    head->next = q->next;
    free(q);
    g_linkSteps++;                      /* 记 1 次指针操作 */
    return 1;
}

/* 按位访问，O(n)，每走一步 g_linkSteps++ */
int LinkGet(LinkList head, int i, int *e)
{
    if (i < 1) {
        return 0;
    }
    LNode *p = head->next;
    int j = 1;
    while (p != NULL && j < i) {
        p = p->next;
        j++;
        g_linkSteps++;                  /* 统计一次步进 */
    }
    if (p == NULL) {
        return 0;
    }
    *e = p->data;
    return 1;
}

/* 释放链表 */
void LinkFree(LinkList head)
{
    LNode *p = head;
    while (p != NULL) {
        LNode *next = p->next;
        free(p);
        p = next;
    }
}

/* ============================================================
 * 四、计时辅助
 * ============================================================ */
static double NowSeconds(clock_t start)
{
    return (double)(clock() - start) / CLOCKS_PER_SEC;
}

/* ============================================================
 * 五、主实验
 * ============================================================ */
int main(void)
{
    SeqList seq;
    LinkList link;
    LNode *tail;
    clock_t t0;
    double tSeq, tLink;
    int e;
    int cap = N + FRONT_OPS + 10;

    printf("========== 顺序表 vs 链表 性能对比 ==========\n");
    printf("数据量 N = %d，表头插入/删除 %d 次，随机访问 %d 次\n\n",
           N, FRONT_OPS, ACCESS_OPS);

    /* ---------- 初始化 ---------- */
    if (!SeqInit(&seq, cap)) {
        printf("顺序表初始化失败\n");
        return 1;
    }
    link = LinkInit();
    if (link == NULL) {
        printf("链表初始化失败\n");
        SeqFree(&seq);
        return 1;
    }
    tail = link;

    /* ---------- ① 建表 ---------- */
    printf("【1】建表：尾插 %d 个元素\n", N);

    g_seqMoves = 0;
    t0 = clock();
    for (int i = 1; i <= N; i++) {
        SeqInsertAt(&seq, seq.length + 1, i);   /* 追加，不移动 */
    }
    tSeq = NowSeconds(t0);

    g_linkSteps = 0;
    t0 = clock();
    for (int i = 1; i <= N; i++) {
        LinkAppend(&tail, i);
    }
    tLink = NowSeconds(t0);

    printf("  顺序表：移动 %lld 次，耗时 %.6f 秒\n", g_seqMoves, tSeq);
    printf("  链表  ：步进 %lld 次，耗时 %.6f 秒\n", g_linkSteps, tLink);
    printf("  （尾插两者都是 O(1)，差距主要来自 malloc 和缓存）\n\n");

    /* ---------- ② 表头插入 ---------- */
    printf("【2】表头插入 %d 次（顺序表每次都要整体后移）\n", FRONT_OPS);

    g_seqMoves = 0;
    t0 = clock();
    for (int i = 0; i < FRONT_OPS; i++) {
        SeqInsertAt(&seq, 1, 0);                /* 每次插到第 1 个位置 */
    }
    tSeq = NowSeconds(t0);

    g_linkSteps = 0;
    t0 = clock();
    for (int i = 0; i < FRONT_OPS; i++) {
        LinkInsertFront(link, 0);               /* 每次插到头结点后 */
    }
    tLink = NowSeconds(t0);

    printf("  顺序表：移动 %lld 次，耗时 %.6f 秒\n", g_seqMoves, tSeq);
    printf("  链表  ：步进 %lld 次，耗时 %.6f 秒\n", g_linkSteps, tLink);
    printf("  ★ 顺序表每次移动约 %d 个元素，链表每次只改 2 根指针\n\n", N);

    /* ---------- ③ 删除表头 ---------- */
    printf("【3】删除表头 %d 次\n", FRONT_OPS);

    g_seqMoves = 0;
    t0 = clock();
    for (int i = 0; i < FRONT_OPS; i++) {
        SeqDeleteAt(&seq, 1);
    }
    tSeq = NowSeconds(t0);

    g_linkSteps = 0;
    t0 = clock();
    for (int i = 0; i < FRONT_OPS; i++) {
        LinkDeleteFront(link);
    }
    tLink = NowSeconds(t0);

    printf("  顺序表：移动 %lld 次，耗时 %.6f 秒\n", g_seqMoves, tSeq);
    printf("  链表  ：步进 %lld 次，耗时 %.6f 秒\n", g_linkSteps, tLink);
    printf("\n");

    /* ---------- ④ 随机按位访问 ---------- */
    printf("【4】按位访问 %d 次（位置随机）\n", ACCESS_OPS);

    long long sumSeq = 0;
    g_seqMoves = 0;
    g_linkSteps = 0;

    t0 = clock();
    for (int i = 0; i < ACCESS_OPS; i++) {
        int pos = (i * 7919) % seq.length + 1;  /* 伪随机位置 */
        if (SeqGet(seq, pos, &e)) {
            sumSeq += e;
        }
    }
    tSeq = NowSeconds(t0);

    long long sumLink = 0;
    t0 = clock();
    for (int i = 0; i < ACCESS_OPS; i++) {
        int pos = (i * 7919) % seq.length + 1;
        if (LinkGet(link, pos, &e)) {
            sumLink += e;
        }
    }
    tLink = NowSeconds(t0);

    printf("  顺序表：移动 0 次（直接算地址），耗时 %.6f 秒\n", tSeq);
    printf("  链表  ：步进 %lld 次，耗时 %.6f 秒\n", g_linkSteps, tLink);
    printf("  ★ 顺序表 O(1)，链表 O(n)，这里是数量级的差距\n");
    printf("  （校验和：顺序表 %lld，链表 %lld，两者应相同）\n\n",
           sumSeq, sumLink);

    /* ---------- ⑤ 内存占用 ---------- */
    printf("【5】内存占用对比\n");
    printf("  顺序表：容量 %d × %d 字节 = %d 字节（约 %.1f KB）\n",
           cap, (int)sizeof(int), cap * (int)sizeof(int),
           cap * (double)sizeof(int) / 1024.0);
    printf("  链表  ：%d 个结点 × %d 字节 = %d 字节（约 %.1f KB）\n",
           N, (int)sizeof(LNode), N * (int)sizeof(LNode),
           N * (double)sizeof(LNode) / 1024.0);
    printf("  ★ 链表每个结点多存一个指针，存储密度更低\n\n");

    /* ---------- 清理 ---------- */
    SeqFree(&seq);
    LinkFree(link);
    link = NULL;

    printf("========== 实验结束 ==========\n");
    printf("结论：\n");
    printf("  频繁插入删除（尤其在表头/中间）→ 选链表\n");
    printf("  频繁按位查找、遍历 → 选顺序表\n");
    printf("  表长固定、查多改少 → 顺序表\n");
    return 0;
}
