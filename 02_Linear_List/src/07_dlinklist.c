/*
 * ============================================================
 * 07_dlinklist.c —— 双链表：插入、删除、双向遍历
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 双链表的每个结点有两个指针：
 *   prior → 前一个结点
 *   next  → 后一个结点
 *
 * 本文件实现：
 *   InitList       带头结点的双链表
 *   Append         尾插（构造测试数据）
 *   InsertNext     在 p 之后插入（4 根指针）
 *   InsertPrior    在 p 之前插入（4 根指针）
 *   DeleteNode     删除 p 本身
 *   PrintForward   从头到尾
 *   PrintBackward  从尾到头（双链表独有的能力）
 *
 * 【最重要的两条恒等式】
 *   p->next->prior == p
 *   p->prior->next == p
 * 每次改完指针，检查这两条是否成立，就知道有没有写错。
 *
 * 【生活比喻】
 * 单链表是"单行道"，只能往前开；双链表是"双向车道"，随时掉头。
 * 代价是每个结点多一个 prior 指针，存储密度更低。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall 07_dlinklist.c -o 07_dlinklist.exe
 *   ./07_dlinklist.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

/* 双链表结点：prior + data + next */
typedef struct DNode {
    int data;
    struct DNode *prior;            /* 前驱 */
    struct DNode *next;             /* 后继 */
} DNode, *DLinkList;

/* ============================================================
 * 一、初始化与销毁
 * ============================================================ */

/*
 * InitList —— 创建头结点，空表
 * 头结点的 prior 置 NULL（它没有前驱），next 置 NULL（没有后继）
 */
DLinkList InitList(void)
{
    DLinkList head = (DLinkList)malloc(sizeof(DNode));
    if (head == NULL) {
        return NULL;
    }
    head->data = 0;
    head->prior = NULL;
    head->next = NULL;
    return head;
}

/*
 * FreeList —— 释放整条链表
 * 顺着 next 走，先保存 next 再 free。
 */
void FreeList(DLinkList head)
{
    DNode *p = head;
    while (p != NULL) {
        DNode *next = p->next;
        free(p);
        p = next;
    }
}

/* ============================================================
 * 二、插入
 * ============================================================ */

/*
 * InsertNext —— 在 p 之后插入值 e
 * 参数：p、e
 * 返回：1 成功，0 失败
 *
 * 【四步，顺序是生死线】
 *   ① s->next = p->next;          s 记住后面是谁
 *   ② if (p->next) p->next->prior = s;   后面的人认 s 当前驱
 *   ③ s->prior = p;               s 记住前面是谁
 *   ④ p->next = s;                前面的人认 s 当后继（最后才断老链）
 *
 * 【为什么不能先 p->next = s？】
 * 一旦 p->next 改成 s，原来的后继 q 的地址就丢了，
 * 第①步 s->next = p->next 会让 s 指向自己，形成自环，q 整条链丢失。
 *
 * 【生活比喻】
 * 把 s 插到 p 和 q 中间：先让 s 左手牵 q、右手牵 p，
 * 再让 q 的右手改牵 s、p 的左手改牵 s。
 * 如果先把 p 的手从 q 上松开，q 就走丢了。
 */
int InsertNext(DNode *p, int e)
{
    if (p == NULL) {
        return 0;
    }

    DNode *s = (DNode *)malloc(sizeof(DNode));
    if (s == NULL) {
        return 0;
    }
    s->data = e;

    /* ① s 的后继 = p 原来的后继 */
    s->next = p->next;

    /* ② p 原来后继的前驱 = s（注意判空：p 可能是最后一个结点） */
    if (p->next != NULL) {
        p->next->prior = s;
    }

    /* ③ s 的前驱 = p */
    s->prior = p;

    /* ④ p 的后继 = s（最后断老链） */
    p->next = s;

    return 1;
}

/*
 * InsertPrior —— 在 p 之前插入值 e
 * 和 InsertNext 完全对称，把 prior / next 互换：
 *
 *   ① s->prior = p->prior;
 *   ② if (p->prior) p->prior->next = s;
 *   ③ s->next = p;
 *   ④ p->prior = s;
 *
 * 【双链表的优势】不用找前驱，p->prior 直接就是，O(1)。
 * 单链表这里要么 O(n) 找前驱，要么用偷梁换柱。
 */
int InsertPrior(DNode *p, int e)
{
    if (p == NULL) {
        return 0;
    }

    DNode *s = (DNode *)malloc(sizeof(DNode));
    if (s == NULL) {
        return 0;
    }
    s->data = e;

    /* ① s 的前驱 = p 原来的前驱 */
    s->prior = p->prior;

    /* ② p 原来前驱的后继 = s（判空：p 可能是第一个数据结点，其前驱是头结点，非空） */
    if (p->prior != NULL) {
        p->prior->next = s;
    }

    /* ③ s 的后继 = p */
    s->next = p;

    /* ④ p 的前驱 = s */
    p->prior = s;

    return 1;
}

/* ============================================================
 * 三、删除
 * ============================================================ */

/*
 * DeleteNode —— 删除 p 本身（p 不能是头结点）
 * 参数：p
 * 返回：1 成功，0 失败
 *
 * 【步骤】
 *   ① p 或 p->prior 为空：不能删（头结点没有前驱）
 *   ② p->prior->next = p->next;      前驱跨过 p
 *   ③ if (p->next) p->next->prior = p->prior;   后继认新前驱
 *   ④ free(p); p = NULL;
 *
 * 【顺序】先改指针，最后 free。绝不能先 free 再读 p->next。
 *
 * 【生活比喻】
 * 把 p 从队伍里摘出来：让 p 前面的人直接牵 p 后面的人，
 * 再让 p 后面的人认 p 前面的人。两边都接好了，p 才能走。
 */
int DeleteNode(DNode *p)
{
    if (p == NULL || p->prior == NULL) {
        printf("  [删除失败] p 为空或 p 是头结点\n");
        return 0;
    }

    /* ① 前驱跨过 p */
    p->prior->next = p->next;

    /* ② 后继的前驱改指 p 的前驱（p 可能是尾结点，要判空） */
    if (p->next != NULL) {
        p->next->prior = p->prior;
    }

    /* ③ 释放 p */
    free(p);
    p = NULL;

    return 1;
}

/* ============================================================
 * 四、辅助：查找、遍历、求长
 * ============================================================ */

/* 按值查找，返回结点指针 */
DNode *FindNode(DLinkList head, int e)
{
    for (DNode *p = head->next; p != NULL; p = p->next) {
        if (p->data == e) {
            return p;
        }
    }
    return NULL;
}

/* 尾插（内部用遍历找尾，仅用于构造测试数据） */
int Append(DLinkList head, int e)
{
    DNode *tail = head;
    while (tail->next != NULL) {
        tail = tail->next;
    }
    return InsertNext(tail, e);
}

/* 求表长 */
int Length(DLinkList head)
{
    int len = 0;
    for (DNode *p = head->next; p != NULL; p = p->next) {
        len++;
    }
    return len;
}

/*
 * PrintForward —— 从前往后打印
 */
void PrintForward(const char *name, DLinkList head)
{
    printf("  %s（正向）: NULL <- ", name);
    for (DNode *p = head->next; p != NULL; p = p->next) {
        printf("%d <-> ", p->data);
    }
    printf("NULL\n");
}

/*
 * PrintBackward —— 从后往前打印
 * 先走到尾结点，再顺着 prior 往回走。
 * 这是双链表独有的能力，单链表做不到。
 */
void PrintBackward(const char *name, DLinkList head)
{
    /* ① 找尾结点 */
    DNode *tail = head;
    while (tail->next != NULL) {
        tail = tail->next;
    }

    /* ② 从尾往前，顺着 prior 走 */
    printf("  %s（反向）: NULL <- ", name);
    for (DNode *p = tail; p != head; p = p->prior) {
        printf("%d <-> ", p->data);
    }
    printf("头结点\n");
}

/* ============================================================
 * 五、测试
 * ============================================================ */
int main(void)
{
    printf("========== 双链表测试 ==========\n\n");

    DLinkList L = InitList();
    if (L == NULL) {
        return 1;
    }

    /* ---------- 1. 尾插构造 10 20 30 ---------- */
    printf("【1】尾插构造 10 20 30\n");
    Append(L, 10);
    Append(L, 20);
    Append(L, 30);
    PrintForward("L", L);
    PrintBackward("L", L);
    printf("  表长 = %d\n\n", Length(L));

    /* ---------- 2. 在 20 之后插入 25 ---------- */
    printf("【2】在 20 之后插入 25\n");
    DNode *p20 = FindNode(L, 20);
    if (p20 != NULL) {
        InsertNext(p20, 25);
    }
    PrintForward("L", L);
    PrintBackward("L", L);
    printf("\n");

    /* ---------- 3. 在 20 之前插入 15 ---------- */
    printf("【3】在 20 之前插入 15\n");
    p20 = FindNode(L, 20);
    if (p20 != NULL) {
        InsertPrior(p20, 15);
    }
    PrintForward("L", L);
    PrintBackward("L", L);
    printf("\n");

    /* ---------- 4. 在表头/表尾插入 ---------- */
    printf("【4】在第一个结点前插入 5，在最后一个结点后插入 35\n");
    InsertPrior(FindNode(L, 10), 5);
    InsertNext(FindNode(L, 30), 35);
    PrintForward("L", L);
    PrintBackward("L", L);
    printf("\n");

    /* ---------- 5. 删除中间结点 25 ---------- */
    printf("【5】删除结点 25\n");
    DNode *p25 = FindNode(L, 25);
    if (p25 != NULL) {
        DeleteNode(p25);
    }
    PrintForward("L", L);
    PrintBackward("L", L);
    printf("\n");

    /* ---------- 6. 删除第一个和最后一个数据结点 ---------- */
    printf("【6】删除第一个数据结点 5\n");
    DeleteNode(FindNode(L, 5));
    PrintForward("L", L);

    printf("【7】删除最后一个数据结点 35\n");
    DeleteNode(FindNode(L, 35));
    PrintForward("L", L);
    PrintBackward("L", L);
    printf("\n");

    /* ---------- 8. 错误：删头结点 ---------- */
    printf("【8】尝试删除头结点（应该失败）\n");
    DeleteNode(L);
    printf("\n");

    printf("  最终表长 = %d\n", Length(L));

    /* ---------- 9. 销毁 ---------- */
    FreeList(L);
    L = NULL;
    printf("\n链表已销毁。\n");

    printf("\n========== 测试结束 ==========\n");
    return 0;
}
