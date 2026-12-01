/*
 * ============================================================
 * 08_circular_list.c —— 循环单链表 与 循环双链表
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 把链表的尾巴接回头部，形成"环"：
 *
 *   循环单链表：尾结点->next = 头结点
 *   循环双链表：尾结点->next = 头结点，头结点->prior = 尾结点
 *
 * 重点掌握：
 *   ① 判空条件：head->next == head（不是 == NULL！）
 *   ② 判尾条件：p->next == head（不是 == NULL！）
 *   ③ 遍历终止条件：p == head（回到起点），不是 p == NULL
 *   ④ 两个循环单链表 O(1) 合并
 *
 * 【生活比喻】
 * 普通链表像一条"有头有尾的队伍"，走到队尾就结束了。
 * 循环链表像"圆桌坐的一圈人"：没有队尾，一直往右走能走遍所有人，
 * 最后回到起点。所以判"结束"不能看"有没有下一个人"（永远有），
 * 而要看"是不是回到起点了"。
 *
 * 【最容易错的三个点】
 *   1. 判空写成 head->next == NULL（那是普通链表）
 *   2. 判尾写成 p->next == NULL（循环链表里根本没有 NULL）
 *   3. 遍历写成 while (p != NULL)，会死循环
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall 08_circular_list.c -o 08_circular_list.exe
 *   ./08_circular_list.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

/* ============================================================
 * 第一部分：循环单链表
 * ============================================================ */

typedef struct LNode {
    int data;
    struct LNode *next;
} LNode, *LinkList;

/*
 * CS_Init —— 初始化循环单链表
 * 空表：头结点的 next 指向自己
 *
 *   head → [头] ──┐
 *            ↑    │
 *            └────┘
 */
LinkList CS_Init(void)
{
    LinkList head = (LinkList)malloc(sizeof(LNode));
    if (head == NULL) {
        return NULL;
    }
    head->data = 0;
    head->next = head;              /* 关键：指回自己 */
    return head;
}

/*
 * CS_Empty —— 判空
 * 返回：1 空，0 非空
 * 条件：head->next == head
 */
int CS_Empty(LinkList head)
{
    return (head->next == head) ? 1 : 0;
}

/*
 * CS_IsTail —— 判断 p 是不是尾结点
 * 条件：p->next == head
 * （普通单链表是 p->next == NULL，别混）
 */
int CS_IsTail(LinkList head, LNode *p)
{
    return (p != NULL && p->next == head) ? 1 : 0;
}

/*
 * CS_InsertAfter —— 在 p 之后插入 e
 * 和普通单链表完全一样，因为不涉及"尾"的判断。
 */
int CS_InsertAfter(LNode *p, int e)
{
    if (p == NULL) {
        return 0;
    }
    LNode *s = (LNode *)malloc(sizeof(LNode));
    if (s == NULL) {
        return 0;
    }
    s->data = e;
    s->next = p->next;              /* 先接 */
    p->next = s;                    /* 后断 */
    return 1;
}

/*
 * CS_Tail —— 找尾结点
 * 从 head 开始，只要 p->next != head 就往后走。
 * 空表时返回 head 本身（头结点就是"尾巴"）。
 * 复杂度 O(n)。
 */
LNode *CS_Tail(LinkList head)
{
    LNode *p = head;
    while (p->next != head) {
        p = p->next;
    }
    return p;
}

/*
 * CS_Append —— 尾插
 * 先找尾结点，再在它后面插入。
 * 复杂度 O(n)（因为每次都要找尾；如果维护尾指针可以 O(1)）。
 */
int CS_Append(LinkList head, int e)
{
    LNode *tail = CS_Tail(head);
    return CS_InsertAfter(tail, e);
}

/*
 * CS_Print —— 遍历打印
 *
 * 【关键】终止条件是 p == head（转一圈回到起点），不是 p == NULL！
 * 如果写 while (p != NULL)，因为环里没有 NULL，会死循环。
 */
void CS_Print(const char *name, LinkList head)
{
    printf("  %s: ", name);
    if (CS_Empty(head)) {
        printf("（空表）\n");
        return;
    }

    LNode *p = head->next;          /* 从第一个数据结点开始 */
    while (p != head) {             /* 回到头结点就停 */
        printf("%d -> ", p->data);
        p = p->next;
    }
    printf("(回到头结点)\n");
}

/*
 * CS_Merge —— 合并两个循环单链表（O(1)）
 * 参数：A、B 两个带头结点的循环单链表
 * 返回：合并后的头指针（复用 A 的头结点）
 *
 * 【步骤】
 *   ① 找 A、B 的尾结点 ra、rb
 *   ② ra->next = B->next     （A 的尾巴接 B 的第一个数据结点）
 *   ③ rb->next = A           （B 的尾巴接 A 的头结点，闭环）
 *   ④ free(B)                （B 的头结点没用了）
 *
 * 【为什么 O(1)？】只改了两根指针。但"找尾"如果每次都遍历就是 O(n)；
 * 真正 O(1) 的前提是【已经持有尾指针】。这里为了演示，找尾是 O(n)。
 *
 * 【空表处理】
 *   B 为空：B->next == B，直接 free(B)，A 不变。
 *   A 为空：ra = A，A->next = B->next，rb->next = A，仍然正确。
 */
LinkList CS_Merge(LinkList A, LinkList B)
{
    if (A == NULL || B == NULL) {
        return (A != NULL) ? A : B;
    }

    LNode *ra = CS_Tail(A);
    LNode *rb = CS_Tail(B);

    if (B->next != B) {             /* B 非空才接 */
        ra->next = B->next;         /* A 尾接 B 的第一个数据结点 */
        rb->next = A;               /* B 尾接 A 的头结点 */
    }

    free(B);                        /* B 的头结点释放 */
    B = NULL;
    return A;
}

/*
 * CS_Free —— 释放循环单链表
 * 先断开环（尾结点->next = NULL），再按普通链表释放。
 * 否则会绕着环转，永远走不到 NULL。
 */
void CS_Free(LinkList head)
{
    if (head == NULL) {
        return;
    }
    LNode *tail = CS_Tail(head);
    tail->next = NULL;              /* 断环 */

    LNode *p = head;
    while (p != NULL) {
        LNode *next = p->next;
        free(p);
        p = next;
    }
}

/* ============================================================
 * 第二部分：循环双链表
 * ============================================================ */

typedef struct DNode {
    int data;
    struct DNode *prior;
    struct DNode *next;
} DNode, *DLinkList;

/*
 * CD_Init —— 初始化循环双链表
 * 空表：head->next = head，head->prior = head
 */
DLinkList CD_Init(void)
{
    DLinkList head = (DLinkList)malloc(sizeof(DNode));
    if (head == NULL) {
        return NULL;
    }
    head->data = 0;
    head->next = head;
    head->prior = head;
    return head;
}

/*
 * CD_Empty —— 判空
 * 条件：head->next == head（此时 head->prior == head 也成立）
 */
int CD_Empty(DLinkList head)
{
    return (head->next == head) ? 1 : 0;
}

/*
 * CD_InsertAfter —— 在 p 之后插入 e
 *
 * 循环双链表里 p->next 永远非空（至少是头结点），
 * 所以不需要判空，四步直接写：
 *   ① s->next = p->next;
 *   ② s->prior = p;
 *   ③ p->next->prior = s;
 *   ④ p->next = s;
 */
int CD_InsertAfter(DNode *p, int e)
{
    if (p == NULL) {
        return 0;
    }
    DNode *s = (DNode *)malloc(sizeof(DNode));
    if (s == NULL) {
        return 0;
    }
    s->data = e;

    s->next = p->next;              /* ① */
    s->prior = p;                   /* ② */
    p->next->prior = s;             /* ③ 不用判空！ */
    p->next = s;                    /* ④ */

    return 1;
}

/*
 * CD_Append —— 尾插：插在头结点之前（因为头结点的 prior 就是尾结点）
 * O(1)！这是循环双链表最爽的地方：head->prior 直接就是尾巴。
 */
int CD_Append(DLinkList head, int e)
{
    return CD_InsertAfter(head->prior, e);
}

/*
 * CD_Delete —— 删除结点 p（p 不能是头结点）
 *
 *   ① p->prior->next = p->next;
 *   ② p->next->prior = p->prior;
 *   ③ free(p);
 * 循环双链表里两根指针都非空，不用判空。
 */
int CD_Delete(DNode *p)
{
    if (p == NULL || p->next == p) {    /* p 为空，或 p 是空表里的头结点 */
        printf("  [删除失败] p 为空或 p 是头结点\n");
        return 0;
    }

    p->prior->next = p->next;           /* ① */
    p->next->prior = p->prior;          /* ② */
    free(p);                            /* ③ */
    p = NULL;
    return 1;
}

/* 正向打印：p 从 head->next 出发，回到 head 停 */
void CD_PrintForward(const char *name, DLinkList head)
{
    printf("  %s（正向）: ", name);
    if (CD_Empty(head)) {
        printf("（空表）\n");
        return;
    }
    for (DNode *p = head->next; p != head; p = p->next) {
        printf("%d <-> ", p->data);
    }
    printf("(回到头结点)\n");
}

/* 反向打印：p 从 head->prior 出发，回到 head 停 */
void CD_PrintBackward(const char *name, DLinkList head)
{
    printf("  %s（反向）: ", name);
    if (CD_Empty(head)) {
        printf("（空表）\n");
        return;
    }
    for (DNode *p = head->prior; p != head; p = p->prior) {
        printf("%d <-> ", p->data);
    }
    printf("(回到头结点)\n");
}

/* 释放循环双链表：先断环，再顺着 next 释放 */
void CD_Free(DLinkList head)
{
    if (head == NULL) {
        return;
    }
    /* 断环：让尾结点的 next 指向 NULL */
    head->prior->next = NULL;

    DNode *p = head;
    while (p != NULL) {
        DNode *next = p->next;
        free(p);
        p = next;
    }
}

/* ============================================================
 * 第三部分：测试
 * ============================================================ */
int main(void)
{
    printf("========== 循环链表测试 ==========\n\n");

    /* ---------- 循环单链表 ---------- */
    printf("---------- 循环单链表 ----------\n");
    LinkList A = CS_Init();
    LinkList B = CS_Init();
    if (A == NULL || B == NULL) {
        return 1;
    }

    printf("【1】空表判空：A 是否为空 = %d\n", CS_Empty(A));
    CS_Print("A", A);
    printf("\n");

    printf("【2】尾插 1 2 3 到 A，尾插 4 5 到 B\n");
    CS_Append(A, 1);
    CS_Append(A, 2);
    CS_Append(A, 3);
    CS_Append(B, 4);
    CS_Append(B, 5);
    CS_Print("A", A);
    CS_Print("B", B);
    printf("  A 是否为空 = %d\n", CS_Empty(A));
    printf("\n");

    printf("【3】判尾测试\n");
    LNode *tailA = CS_Tail(A);
    printf("  A 的尾结点值是 %d，CS_IsTail 返回 %d\n",
           tailA->data, CS_IsTail(A, tailA));
    printf("  第一个结点值是 %d，CS_IsTail 返回 %d\n",
           A->next->data, CS_IsTail(A, A->next));
    printf("\n");

    printf("【4】合并 A 和 B（B 接到 A 后面）\n");
    A = CS_Merge(A, B);
    B = NULL;
    CS_Print("合并后", A);
    printf("  ★ 合并后仍是一个环，遍历能正常回到头结点\n\n");

    printf("【5】从任意结点出发都能遍历全表\n");
    LNode *start = A->next->next;       /* 从第 2 个数据结点出发 */
    printf("  从结点 %d 出发：", start->data);
    LNode *p = start;
    do {
        /* 环里包含头结点，打印时要跳过头结点（它的 data 是无效的 0） */
        if (p != A) {
            printf("%d -> ", p->data);
        }
        p = p->next;
    } while (p != start);
    printf("(回到起点)\n\n");

    CS_Free(A);
    A = NULL;

    /* ---------- 循环双链表 ---------- */
    printf("---------- 循环双链表 ----------\n");
    DLinkList D = CD_Init();
    if (D == NULL) {
        return 1;
    }

    printf("【6】空表判空：D 是否为空 = %d\n", CD_Empty(D));
    CD_PrintForward("D", D);
    printf("\n");

    printf("【7】尾插 10 20 30（CD_Append 是 O(1)）\n");
    CD_Append(D, 10);
    CD_Append(D, 20);
    CD_Append(D, 30);
    CD_PrintForward("D", D);
    CD_PrintBackward("D", D);
    printf("\n");

    printf("【8】在 20 之后插入 25\n");
    DNode *p20 = D->next;
    while (p20 != D && p20->data != 20) {
        p20 = p20->next;
    }
    if (p20 != D) {
        CD_InsertAfter(p20, 25);
    }
    CD_PrintForward("D", D);
    CD_PrintBackward("D", D);
    printf("\n");

    printf("【9】删除 25\n");
    DNode *p25 = D->next;
    while (p25 != D && p25->data != 25) {
        p25 = p25->next;
    }
    if (p25 != D) {
        CD_Delete(p25);
    }
    CD_PrintForward("D", D);
    CD_PrintBackward("D", D);
    printf("\n");

    printf("【10】删除第一个和最后一个数据结点\n");
    CD_Delete(D->next);                 /* 第一个数据结点 */
    CD_Delete(D->prior);                /* 最后一个数据结点 */
    CD_PrintForward("D", D);
    CD_PrintBackward("D", D);
    printf("\n");

    CD_Free(D);
    D = NULL;

    printf("========== 测试结束 ==========\n");
    return 0;
}
