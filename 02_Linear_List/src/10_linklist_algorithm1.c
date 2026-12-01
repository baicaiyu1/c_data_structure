/*
 * ============================================================
 * 10_linklist_algorithm1.c —— 链表算法（一）：逆置、找中间、合并有序表
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 三个最基础、最高频的链表算法，全部要求 O(n) 时间：
 *
 *   ① Reverse      原地逆置（头插法）
 *   ② FindMiddle   快慢指针找中间结点（只遍历一次）
 *   ③ Merge        合并两个有序链表（双指针尾插）
 *
 * 【共同思想】
 *   "用几个指针在链表上走，边走边改 next"。
 *   链表题不需要背代码，只需要在纸上画指针怎么挪。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall 10_linklist_algorithm1.c -o 10_linklist_algorithm1.exe
 *   ./10_linklist_algorithm1.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

typedef struct LNode {
    int data;
    struct LNode *next;
} LNode, *LinkList;

/* ============================================================
 * 一、工具函数
 * ============================================================ */

/* 创建头结点 */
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

/* 尾插（构造测试数据） */
int Append(LinkList head, int e)
{
    LNode *s = (LNode *)malloc(sizeof(LNode));
    if (s == NULL) {
        return 0;
    }
    s->data = e;
    s->next = NULL;

    LNode *p = head;
    while (p->next != NULL) {
        p = p->next;
    }
    p->next = s;
    return 1;
}

/* 用数组构造链表 */
LinkList BuildList(const int arr[], int n)
{
    LinkList head = InitList();
    if (head == NULL) {
        return NULL;
    }
    for (int i = 0; i < n; i++) {
        if (!Append(head, arr[i])) {
            return head;        /* 分配失败，返回已建部分 */
        }
    }
    return head;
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

/* 求长 */
int Length(LinkList head)
{
    int len = 0;
    for (LNode *p = head->next; p != NULL; p = p->next) {
        len++;
    }
    return len;
}

/* 释放 */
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
 * 二、算法 ①：原地逆置（头插法）
 * ============================================================
 *
 * 【思路】
 * 把原链表从头到尾一个个"摘下来"，头插到一个新表里。
 * 因为头插是逆序，所以插完就反了。
 *
 * 【图解】1 → 2 → 3
 *   p=1, head->next=NULL
 *   摘 1：q=2；1->next=NULL；head->next=1；p=2
 *   摘 2：q=3；2->next=1；head->next=2；p=3
 *   摘 3：q=NULL；3->next=2；head->next=3；p=NULL
 *   结果：3 → 2 → 1
 *
 * 【复杂度】时间 O(n)，空间 O(1)。
 *
 * 【最关键的一行】q = p->next;
 * 不先保存后继，改完 p->next 就找不到下一个结点了。
 */
void Reverse(LinkList head)
{
    LNode *p = head->next;      /* p 指向第一个数据结点 */
    head->next = NULL;          /* 新表暂时为空 */

    while (p != NULL) {
        LNode *q = p->next;     /* ① 先保存后继，防止断链后丢失 */
        p->next = head->next;   /* ② 头插：p 接上新表的第一个结点 */
        head->next = p;         /* ③ 头结点指向 p */
        p = q;                  /* ④ p 前进到原来的下一个 */
    }
}

/* ============================================================
 * 三、算法 ②：快慢指针找中间结点
 * ============================================================
 *
 * 【思路】
 * slow 每次走 1 步，fast 每次走 2 步。
 * fast 走到末尾时，slow 正好在中间。
 *
 * 【图解】1 → 2 → 3 → 4 → 5
 *   slow=1, fast=1
 *   第1轮：slow=2, fast=3
 *   第2轮：slow=3, fast=5
 *   fast->next == NULL，停，slow=3（中间）√
 *
 * 【偶数个】1 → 2 → 3 → 4
 *   第1轮：slow=2, fast=3
 *   第2轮：slow=3, fast=NULL
 *   停，slow=3（偏后的中间，即第 n/2+1 个）
 *
 * 【循环条件为什么是两个？】
 * fast != NULL       ：fast 可能已经走到 NULL（偶数个时）
 * fast->next != NULL ：要访问 fast->next->next，必须保证 fast->next 非空
 * 用 && 连接，利用短路求值，第一个不成立就不会算第二个。
 *
 * 【复杂度】时间 O(n)，空间 O(1)。
 */
LNode *FindMiddle(LinkList head)
{
    if (head->next == NULL) {
        return NULL;                    /* 空表 */
    }

    LNode *slow = head->next;
    LNode *fast = head->next;

    while (fast != NULL && fast->next != NULL) {
        slow = slow->next;              /* 慢的走 1 步 */
        fast = fast->next->next;        /* 快的走 2 步 */
    }

    return slow;
}

/* ============================================================
 * 四、算法 ③：合并两个有序链表
 * ============================================================
 *
 * 【题目】A、B 递增有序，合并成 C 递增有序，利用原结点，空间 O(1)。
 *
 * 【思路】
 * 双指针 pa、pb 分别扫 A、B，每次把较小的结点尾插到 C，
 * 谁先扫完，就把另一个剩下的整段接上。
 *
 * 【图示】A: 1→3→5   B: 2→4→6
 *   1<2 → C:1, pa→3
 *   3>2 → C:1,2, pb→4
 *   3<4 → C:1,2,3, pa→5
 *   5>4 → C:1,2,3,4, pb→6
 *   5<6 → C:1,2,3,4,5, pa→NULL
 *   接上 B 剩余的 6 → 1,2,3,4,5,6
 *
 * 【复杂度】时间 O(m+n)，空间 O(1)。
 *
 * 【易错】
 *   1. 忘了 tail = tail->next，所有结点都接在同一个位置
 *   2. 忘了接剩余段，一个表走完后另一个表剩下的全丢
 *   3. free(B) 后没置空
 */
LinkList Merge(LinkList A, LinkList B)
{
    if (A == NULL) return B;
    if (B == NULL) return A;

    LNode *pa = A->next;
    LNode *pb = B->next;
    LNode *tail = A;                /* 复用 A 的头结点作为 C 的头 */
    A->next = NULL;                 /* C 初始为空 */

    while (pa != NULL && pb != NULL) {
        if (pa->data <= pb->data) {
            tail->next = pa;        /* 接 pa */
            pa = pa->next;          /* pa 后移 */
        } else {
            tail->next = pb;        /* 接 pb */
            pb = pb->next;          /* pb 后移 */
        }
        tail = tail->next;          /* 尾指针后移（别忘！） */
    }

    /* 接上剩下的那一段（最多只有一段非空） */
    tail->next = (pa != NULL) ? pa : pb;

    /* B 的头结点没用了 */
    free(B);
    B = NULL;

    return A;
}

/* ============================================================
 * 五、测试
 * ============================================================ */
int main(void)
{
    printf("========== 链表算法（一）测试 ==========\n\n");

    /* ---------- ① 逆置 ---------- */
    printf("【算法 ①】原地逆置\n");
    int a1[] = {1, 2, 3, 4, 5, 6};
    LinkList L = BuildList(a1, 6);
    if (L == NULL) return 1;
    PrintList("逆置前", L);
    Reverse(L);
    PrintList("逆置后", L);
    printf("  表长仍为 %d（没有新建结点）\n\n", Length(L));
    FreeList(L);

    /* 空表逆置 */
    LinkList empty = InitList();
    if (empty != NULL) {
        Reverse(empty);
        PrintList("空表逆置", empty);
        FreeList(empty);
    }
    printf("\n");

    /* ---------- ② 找中间 ---------- */
    printf("【算法 ②】快慢指针找中间结点\n");
    int a2[] = {1, 2, 3, 4, 5};
    LinkList odd = BuildList(a2, 5);
    if (odd != NULL) {
        LNode *mid = FindMiddle(odd);
        printf("  奇数个 1~5：中间结点 = %d\n", mid ? mid->data : -1);
        FreeList(odd);
    }

    int a3[] = {1, 2, 3, 4};
    LinkList even = BuildList(a3, 4);
    if (even != NULL) {
        LNode *mid = FindMiddle(even);
        printf("  偶数个 1~4：中间结点 = %d（偏后的中间，第 n/2+1 个）\n",
               mid ? mid->data : -1);
        FreeList(even);
    }

    LinkList e2 = InitList();
    if (e2 != NULL) {
        printf("  空表：FindMiddle 返回 %s\n",
               FindMiddle(e2) == NULL ? "NULL（正确）" : "非空");
        FreeList(e2);
    }
    printf("\n");

    /* ---------- ③ 合并有序表 ---------- */
    printf("【算法 ③】合并两个有序链表\n");
    int a4[] = {1, 3, 5, 7};
    int a5[] = {2, 4, 6, 8, 10};
    LinkList A = BuildList(a4, 4);
    LinkList B = BuildList(a5, 5);
    if (A == NULL || B == NULL) return 1;

    PrintList("A", A);
    PrintList("B", B);
    A = Merge(A, B);
    B = NULL;                       /* B 的头结点已在 Merge 里释放 */
    PrintList("合并后", A);
    printf("  表长 = %d\n\n", Length(A));

    FreeList(A);

    /* 一个为空的情况 */
    printf("【边界】A 空，B = [2,4]\n");
    LinkList A2 = InitList();
    int a6[] = {2, 4};
    LinkList B2 = BuildList(a6, 2);
    if (A2 != NULL && B2 != NULL) {
        A2 = Merge(A2, B2);
        PrintList("合并后", A2);
        FreeList(A2);
    }

    printf("\n========== 测试结束 ==========\n");
    return 0;
}
