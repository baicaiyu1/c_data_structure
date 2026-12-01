/*
 * ============================================================
 * 06_linklist_head_insert.c —— 在指定结点【之前】插入：两种写法
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 单链表只有 next 指针，没有 prior，"在 p 之前插入"比"在 p 之后插入"麻烦。
 * 本文件对比两种做法：
 *
 *   写法一（老实人）：从头遍历找 p 的前驱 pre，再在 pre 之后插入。
 *                     时间复杂度 O(n)。
 *
 *   写法二（偷梁换柱）：先把新结点 s 插到 p 的【后面】，
 *                     再交换 p 和 s 的 data。
 *                     时间复杂度 O(1)！这是 408 的高频技巧。
 *
 * 【生活比喻（偷梁换柱）】
 * 一队人按号码牌顺序站，你要在"20 号"前面插一个"99 号"，
 * 但队伍只能从后面挤进去。怎么办？
 *   让 99 号站到 20 号【后面】，然后两人【交换号码牌】。
 * 从号码牌的顺序看，99 就在 20 前面了。
 * 人没换位置，但"按号码排序"的结果对了 —— 因为线性表只关心值的顺序，
 * 不关心结点在内存里的物理位置。
 *
 * 【偷梁换柱的前提】
 *   p 必须是【数据结点】，不能是头结点（头结点的 data 是无效数据，
 *   交换后会污染链表）。p 可以是尾结点（后插后交换，仍然正确）。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall 06_linklist_head_insert.c -o 06_linklist_head_insert.exe
 *   ./06_linklist_head_insert.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

typedef struct LNode {
    int data;
    struct LNode *next;
} LNode, *LinkList;

/* ============================================================
 * 一、基础工具
 * ============================================================ */

/* 初始化：创建头结点，返回空表 */
LinkList InitList(void)
{
    LinkList head = (LinkList)malloc(sizeof(LNode));
    if (head == NULL) {
        return NULL;
    }
    head->data = 0;
    head->next = NULL;
    return head;
}

/* 尾插一个结点（用于构造测试数据） */
int Append(LinkList head, int e)
{
    LNode *s = (LNode *)malloc(sizeof(LNode));
    if (s == NULL) {
        return 0;
    }
    s->data = e;
    s->next = NULL;

    /* 找尾结点 */
    LNode *p = head;
    while (p->next != NULL) {
        p = p->next;
    }
    p->next = s;
    return 1;
}

/* 按值找结点，返回第一个值为 e 的结点指针，找不到返回 NULL */
LNode *FindNode(LinkList head, int e)
{
    for (LNode *p = head->next; p != NULL; p = p->next) {
        if (p->data == e) {
            return p;
        }
    }
    return NULL;
}

/* 打印 */
void PrintList(const char *name, LinkList head)
{
    printf("  %s: ", name);
    for (LNode *p = head->next; p != NULL; p = p->next) {
        printf("%d -> ", p->data);
    }
    printf("NULL\n");
}

/* 销毁 */
void FreeList(LinkList head)
{
    LNode *p = head;
    while (p != NULL) {
        LNode *next = p->next;
        free(p);
        p = next;
    }
}

/* ============================================================
 * 二、写法一：找前驱，在 pre 之后插入（O(n)）
 * ============================================================ */

/*
 * InsertBefore_Slow —— 在结点 p 之前插入值 e
 * 参数：head、目标结点 p、值 e
 * 返回：1 成功，0 失败
 *
 * 【步骤】
 *   ① p 不能为空
 *   ② 从头结点开始找前驱 pre：只要 pre->next != p 就往后走
 *   ③ 如果 pre 走到 NULL，说明 p 根本不在链表里（或 p 是头结点），失败
 *   ④ malloc 新结点 s
 *   ⑤ s->next = p; pre->next = s
 *
 * 【为什么 pre 从头结点开始？】
 * 如果 p 是第一个数据结点，它的前驱就是头结点。从头结点开始找，
 * 这种情况不用特判。这正是头结点的好处。
 *
 * 【复杂度】O(n)，最坏要遍历整条链表。
 */
int InsertBefore_Slow(LinkList head, LNode *p, int e)
{
    /* ① p 不能为空 */
    if (p == NULL) {
        printf("  [失败] p 为空\n");
        return 0;
    }

    /* ② 找 p 的前驱 */
    LNode *pre = head;
    while (pre != NULL && pre->next != p) {
        pre = pre->next;
    }

    /* ③ 没找到：p 不在链表里，或者 p 就是头结点（头结点没有前驱） */
    if (pre == NULL) {
        printf("  [失败] p 不在链表中，或 p 是头结点\n");
        return 0;
    }

    /* ④ 新结点 */
    LNode *s = (LNode *)malloc(sizeof(LNode));
    if (s == NULL) {
        printf("  [失败] 内存分配失败\n");
        return 0;
    }
    s->data = e;

    /* ⑤ 插到 pre 和 p 之间 */
    s->next = p;
    pre->next = s;

    return 1;
}

/* ============================================================
 * 三、写法二：偷梁换柱（O(1)）
 * ============================================================ */

/*
 * InsertBefore_Fast —— 在结点 p 之前插入值 e，O(1)
 * 参数：p（数据结点）、e
 * 返回：1 成功，0 失败
 *
 * 【步骤】
 *   ① p 不能为空
 *   ② malloc 新结点 s，s->data = e
 *   ③ 把 s 后插到 p 后面：
 *        s->next = p->next;
 *        p->next = s;
 *   ④ 交换 p 和 s 的 data：
 *        temp = p->data;
 *        p->data = s->data;
 *        s->data = temp;
 *
 * 【图解】原链表 10 → 20 → 30，在 20 前插 99
 *   第③步后：10 → 20 → 99 → 30
 *   第④步后：10 → 99 → 20 → 30
 *   逻辑上 99 在 20 前面 √
 *
 * 【注意】第③步的两行仍然要"先接后断"，不能反。
 *
 * 【为什么 O(1)？】没有遍历，只改了几根指针、交换了两个 int。
 */
int InsertBefore_Fast(LNode *p, int e)
{
    /* ① p 不能为空 */
    if (p == NULL) {
        printf("  [失败] p 为空\n");
        return 0;
    }

    /* ② 新结点 */
    LNode *s = (LNode *)malloc(sizeof(LNode));
    if (s == NULL) {
        printf("  [失败] 内存分配失败\n");
        return 0;
    }
    s->data = e;

    /* ③ 把 s 插到 p 后面（标准后插，先接后断） */
    s->next = p->next;
    p->next = s;

    /* ④ 交换数据：让 p 的位置装 e，s 的位置装原来的 p->data */
    int temp = p->data;
    p->data = s->data;
    s->data = temp;

    return 1;
}

/*
 * InsertAfter —— 对照用：在 p 之后插入，O(1)，最基础的操作
 */
int InsertAfter(LNode *p, int e)
{
    if (p == NULL) {
        return 0;
    }
    LNode *s = (LNode *)malloc(sizeof(LNode));
    if (s == NULL) {
        return 0;
    }
    s->data = e;
    s->next = p->next;          /* 先接 */
    p->next = s;                /* 后断 */
    return 1;
}

/* ============================================================
 * 四、测试：两种写法结果必须一样
 * ============================================================ */
int main(void)
{
    printf("========== 指定结点前插入：两种写法对比 ==========\n\n");

    /* ---------- 构造两条一样的链表 ---------- */
    LinkList L1 = InitList();
    LinkList L2 = InitList();
    if (L1 == NULL || L2 == NULL) {
        return 1;
    }
    int arr[] = {10, 20, 30, 40};
    for (int i = 0; i < 4; i++) {
        Append(L1, arr[i]);
        Append(L2, arr[i]);
    }

    printf("初始链表：\n");
    PrintList("L1", L1);
    PrintList("L2", L2);
    printf("\n");

    /* ---------- 写法一 ---------- */
    printf("【写法一】找前驱，O(n)，在 30 之前插入 99\n");
    LNode *p1 = FindNode(L1, 30);
    if (p1 != NULL) {
        InsertBefore_Slow(L1, p1, 99);
    }
    PrintList("L1", L1);
    printf("\n");

    /* ---------- 写法二 ---------- */
    printf("【写法二】偷梁换柱，O(1)，在 30 之前插入 99\n");
    LNode *p2 = FindNode(L2, 30);
    if (p2 != NULL) {
        InsertBefore_Fast(p2, 99);
    }
    PrintList("L2", L2);
    printf("  ★ 两条链表结果完全一样\n\n");

    /* ---------- 边界 1：在第一个结点前插入 ---------- */
    printf("【边界 1】在第一个结点 10 之前插入 5\n");
    InsertBefore_Slow(L1, FindNode(L1, 10), 5);
    InsertBefore_Fast(FindNode(L2, 10), 5);
    PrintList("L1（写法一）", L1);
    PrintList("L2（写法二）", L2);
    printf("\n");

    /* ---------- 边界 2：在尾结点前插入 ---------- */
    printf("【边界 2】在尾结点 40 之前插入 35\n");
    InsertBefore_Slow(L1, FindNode(L1, 40), 35);
    InsertBefore_Fast(FindNode(L2, 40), 35);
    PrintList("L1（写法一）", L1);
    PrintList("L2（写法二）", L2);
    printf("  ★ 偷梁换柱对尾结点也有效（因为后插后交换，尾结点变成新结点）\n\n");

    /* ---------- 后插对照（注意顺序不同） ---------- */
    printf("【对照】在 20 之后插入 22（这是后插，不是前插）\n");
    InsertAfter(FindNode(L1, 20), 22);
    PrintList("L1", L1);
    printf("  ★ 后插得到 ...20, 22, 30...；前插得到 ...20, 99, 30...\n\n");

    /* ---------- 错误情况 ---------- */
    printf("【错误情况】对 NULL 前插：\n");
    InsertBefore_Slow(L1, NULL, 1);
    InsertBefore_Fast(NULL, 1);
    printf("\n");

    /* ---------- 清理 ---------- */
    FreeList(L1);
    FreeList(L2);
    L1 = NULL;
    L2 = NULL;

    printf("========== 测试结束 ==========\n");
    return 0;
}
