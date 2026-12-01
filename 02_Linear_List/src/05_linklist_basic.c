/*
 * ============================================================
 * 05_linklist_basic.c —— 单链表基本操作：查找、插入、删除、求长
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 单链表的"增删改查"全家桶，全部基于【带头结点】的单链表：
 *
 *   GetElem     按序号查找（返回结点指针）
 *   LocateElem  按值查找（返回值所在的位序）
 *   ListInsert  在第 i 个位置插入
 *   ListDelete  删除第 i 个结点
 *   Length      求表长
 *
 * 【核心难点：找"前驱"】
 * 单链表只有 next，没有 prior。要插入/删除第 i 个位置，
 * 必须找到第 i-1 个结点（前驱），然后改它的 next。
 * 头结点在这里立大功：它天然就是"第 0 个结点"，
 * 所以插入/删除第 1 个位置时，前驱就是头结点，不用特判。
 *
 * 【位序约定】
 *   第 1 个数据结点 = head->next
 *   第 0 个结点     = head（头结点，不存数据）
 *   合法插入位序：1 ~ length+1
 *   合法删除位序：1 ~ length
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall 05_linklist_basic.c -o 05_linklist_basic.exe
 *   ./05_linklist_basic.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

/* 结点定义：data 存数据，next 指向下一个结点 */
typedef struct LNode {
    int data;
    struct LNode *next;
} LNode, *LinkList;

/* ============================================================
 * 一、初始化与销毁
 * ============================================================ */

/*
 * InitList —— 创建头结点，得到一个空表
 * 返回：头指针；失败返回 NULL
 *
 * 空表的标志：head != NULL 且 head->next == NULL
 */
LinkList InitList(void)
{
    LinkList head = (LinkList)malloc(sizeof(LNode));
    if (head == NULL) {
        return NULL;
    }
    head->data = 0;             /* 头结点数据域无效 */
    head->next = NULL;          /* 空表 */
    return head;
}

/*
 * FreeList —— 释放整条链表
 * 必须先保存 next 再 free 当前结点，否则 free 后取 next 是访问已释放内存。
 */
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
 * 二、基本操作
 * ============================================================ */

/*
 * Length —— 求表长
 * 返回：数据结点个数（不含头结点）
 * 复杂度：O(n)，要遍历
 */
int Length(LinkList head)
{
    int len = 0;
    for (LNode *p = head->next; p != NULL; p = p->next) {
        len++;
    }
    return len;
}

/*
 * PrintList —— 打印链表
 * 从 head->next 开始，跳过头结点
 */
void PrintList(const char *name, LinkList head)
{
    printf("  %s: ", name);
    for (LNode *p = head->next; p != NULL; p = p->next) {
        printf("%d -> ", p->data);
    }
    printf("NULL\n");
}

/*
 * GetElem —— 按序号查找，返回第 i 个结点的指针
 * 参数：head、位序 i（从 1 开始）
 * 返回：结点指针；i 非法或超范围返回 NULL
 * 复杂度：O(n)
 *
 * 【步骤】
 *   ① i < 1 直接返回 NULL
 *   ② p = head->next（第一个数据结点），j = 1（p 是第 1 个）
 *   ③ 只要 p 非空且 j < i，就 p = p->next、j++
 *   ④ 返回 p（i 超范围时 p 已经是 NULL，正好）
 *
 * 【走查】表 10→20→30，找第 2 个：
 *   初始 p=10, j=1
 *   j(1)<2 → p=20, j=2
 *   j(2)<2 不成立，退出，返回 20 √
 */
LNode *GetElem(LinkList head, int i)
{
    if (i < 1) {
        return NULL;
    }

    LNode *p = head->next;
    int j = 1;

    while (p != NULL && j < i) {
        p = p->next;
        j++;
    }

    return p;
}

/*
 * LocateElem —— 按值查找，返回第一个值为 e 的结点的【位序】
 * 返回：位序（1 开始）；找不到返回 0
 * 复杂度：O(n)
 *
 * 注意：循环变量 j 是位序，从 1 开始，和 p 同步走。
 * 不能像数组那样用下标，链表没有下标。
 */
int LocateElem(LinkList head, int e)
{
    LNode *p = head->next;
    int j = 1;

    while (p != NULL) {
        if (p->data == e) {
            return j;
        }
        p = p->next;
        j++;
    }

    return 0;
}

/*
 * ListInsert —— 在第 i 个位置插入元素 e
 * 参数：head、位序 i（1 ~ length+1）、值 e
 * 返回：1 成功，0 失败
 * 复杂度：O(n)（要找第 i-1 个结点）
 *
 * 【步骤】
 *   ① i < 1 非法
 *   ② 找第 i-1 个结点 p（前驱），j 从 0 开始，p 从头结点开始
 *   ③ 如果 p == NULL，说明 i 超过 length+1，非法
 *   ④ malloc 新结点 s，装 e
 *   ⑤ s->next = p->next; p->next = s（先接后断）
 *
 * 【为什么 p 从头结点开始、j 从 0 开始？】
 * 头结点是"第 0 个结点"。插入第 1 个位置时，前驱是第 0 个（头结点），
 * 循环一次都不进，p 就是 head，直接插在 head 后面，正确。
 * 如果 p 从 head->next 开始，插入第 1 个位置就要特判，容易漏。
 */
int ListInsert(LinkList head, int i, int e)
{
    /* ① 位序至少为 1 */
    if (i < 1) {
        printf("  [插入失败] 位序 %d 非法（必须 >= 1）\n", i);
        return 0;
    }

    /* ② 找第 i-1 个结点（前驱） */
    LNode *p = head;
    int j = 0;
    while (p != NULL && j < i - 1) {
        p = p->next;
        j++;
    }

    /* ③ 找过头了：i > length+1 */
    if (p == NULL) {
        printf("  [插入失败] 位序 %d 超过 length+1 = %d\n", i, Length(head) + 1);
        return 0;
    }

    /* ④ 新结点 */
    LNode *s = (LNode *)malloc(sizeof(LNode));
    if (s == NULL) {
        printf("  [插入失败] 内存分配失败\n");
        return 0;
    }
    s->data = e;

    /* ⑤ 先接后断：s 接上 p 原来的后继，p 再指向 s */
    s->next = p->next;
    p->next = s;

    return 1;
}

/*
 * ListDelete —— 删除第 i 个结点，用 *e 带回它的值
 * 参数：head、位序 i（1 ~ length）、int* e
 * 返回：1 成功，0 失败
 * 复杂度：O(n)（要找第 i-1 个结点）
 *
 * 【步骤】
 *   ① i < 1 非法
 *   ② 找第 i-1 个结点 p
 *   ③ p == NULL 或 p->next == NULL：i 超范围
 *   ④ q = p->next（要删的结点），*e = q->data
 *   ⑤ p->next = q->next（跨过 q）
 *   ⑥ free(q)，q = NULL
 *
 * 【关键】先保存 q 的后继（其实 p->next = q->next 已经保存了），
 * 再 free(q)。绝不能先 free 再读 q->next。
 */
int ListDelete(LinkList head, int i, int *e)
{
    if (i < 1) {
        printf("  [删除失败] 位序 %d 非法（必须 >= 1）\n", i);
        return 0;
    }

    /* 找第 i-1 个结点 */
    LNode *p = head;
    int j = 0;
    while (p != NULL && j < i - 1) {
        p = p->next;
        j++;
    }

    /* i 超范围：前驱不存在，或者前驱后面没结点了 */
    if (p == NULL || p->next == NULL) {
        printf("  [删除失败] 位序 %d 超过表长 %d\n", i, Length(head));
        return 0;
    }

    LNode *q = p->next;         /* q 是要删的结点 */
    *e = q->data;               /* 把值带回去 */

    p->next = q->next;          /* 跨过 q */

    free(q);                    /* 释放 q */
    q = NULL;                   /* 防止野指针 */

    return 1;
}

/* ============================================================
 * 三、测试
 * ============================================================ */
int main(void)
{
    LinkList L = InitList();
    int e;

    if (L == NULL) {
        printf("初始化失败\n");
        return 1;
    }

    printf("========== 单链表基本操作测试 ==========\n\n");

    /* ---------- 1. 建表 ---------- */
    printf("【1】依次在表尾插入 10 20 30 40 50\n");
    for (int v = 10; v <= 50; v += 10) {
        /* 追加位置 = 当前长度 + 1 */
        ListInsert(L, Length(L) + 1, v);
    }
    PrintList("L", L);
    printf("  表长 = %d\n\n", Length(L));

    /* ---------- 2. 按序号查找 ---------- */
    printf("【2】按序号查找\n");
    int pos[] = {1, 3, 5, 0, 6, 100};
    for (int k = 0; k < 6; k++) {
        LNode *p = GetElem(L, pos[k]);
        if (p != NULL) {
            printf("  第 %d 个 = %d\n", pos[k], p->data);
        } else {
            printf("  第 %d 个：不存在（返回 NULL）\n", pos[k]);
        }
    }
    printf("\n");

    /* ---------- 3. 按值查找 ---------- */
    printf("【3】按值查找\n");
    int vals[] = {10, 30, 50, 99};
    for (int k = 0; k < 4; k++) {
        int p = LocateElem(L, vals[k]);
        if (p != 0) {
            printf("  值 %d 的位序 = %d\n", vals[k], p);
        } else {
            printf("  值 %d 未找到（返回 0）\n", vals[k]);
        }
    }
    printf("\n");

    /* ---------- 4. 插入 ---------- */
    printf("【4】插入操作\n");
    printf("  在第 3 个位置插入 99：\n");
    ListInsert(L, 3, 99);
    PrintList("L", L);

    printf("  在第 1 个位置插入 88（测试头结点是否统一处理）：\n");
    ListInsert(L, 1, 88);
    PrintList("L", L);

    printf("  在第 %d 个位置插入 77（追加到表尾）：\n", Length(L) + 1);
    ListInsert(L, Length(L) + 1, 77);
    PrintList("L", L);

    printf("  在第 100 个位置插入 66（非法）：\n");
    ListInsert(L, 100, 66);
    printf("  表长 = %d\n\n", Length(L));

    /* ---------- 5. 删除 ---------- */
    printf("【5】删除操作\n");
    printf("  删除第 2 个：\n");
    if (ListDelete(L, 2, &e)) {
        printf("    被删除的值 = %d\n", e);
    }
    PrintList("L", L);

    printf("  删除第 1 个：\n");
    if (ListDelete(L, 1, &e)) {
        printf("    被删除的值 = %d\n", e);
    }
    PrintList("L", L);

    printf("  删除最后一个（第 %d 个）：\n", Length(L));
    if (ListDelete(L, Length(L), &e)) {
        printf("    被删除的值 = %d\n", e);
    }
    PrintList("L", L);

    printf("  删除第 0 个（非法）：\n");
    ListDelete(L, 0, &e);
    printf("  删除第 100 个（非法）：\n");
    ListDelete(L, 100, &e);
    printf("  表长 = %d\n\n", Length(L));

    /* ---------- 6. 删空 ---------- */
    printf("【6】反复删除第 1 个，直到空表\n");
    while (Length(L) > 0) {
        ListDelete(L, 1, &e);
    }
    PrintList("L", L);
    printf("  表长 = %d\n", Length(L));
    printf("  再删第 1 个：");
    printf("%s\n", ListDelete(L, 1, &e) ? "成功" : "失败（空表，正确）");

    /* ---------- 7. 销毁 ---------- */
    FreeList(L);
    L = NULL;
    printf("\n链表已销毁，指针已置 NULL。\n");

    printf("\n========== 测试结束 ==========\n");
    return 0;
}
