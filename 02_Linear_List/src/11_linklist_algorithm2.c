/*
 * ============================================================
 * 11_linklist_algorithm2.c —— 链表算法（二）：判环、环入口、倒数第 k、公共结点
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 四个 408 高频"技巧型"链表算法：
 *
 *   ① HasCycle        判断链表是否有环（快慢指针）
 *   ② FindCycleEntry  找环的入口结点（数学推导 + 双指针）
 *   ③ FindKthFromEnd  找倒数第 k 个结点（快慢指针）
 *   ④ FindCommonNode  找两个链表的第一个公共结点（长度差法）
 *
 * 【共同点】
 * 都不需要额外空间（O(1)），都靠"两个指针的速度差/距离差"。
 * 这类题是 408 算法题的"智商题"，理解了就很简单，死记容易忘。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall 11_linklist_algorithm2.c -o 11_linklist_algorithm2.exe
 *   ./11_linklist_algorithm2.exe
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

LinkList BuildList(const int arr[], int n)
{
    LinkList head = InitList();
    if (head == NULL) {
        return NULL;
    }
    for (int i = 0; i < n; i++) {
        if (!Append(head, arr[i])) {
            return head;
        }
    }
    return head;
}

void PrintList(const char *name, LinkList head)
{
    printf("  %s: ", name);
    for (LNode *p = head->next; p != NULL; p = p->next) {
        printf("%d -> ", p->data);
    }
    printf("NULL\n");
}

int Length(LinkList head)
{
    int len = 0;
    for (LNode *p = head->next; p != NULL; p = p->next) {
        len++;
    }
    return len;
}

/* 按值找结点 */
LNode *FindNode(LinkList head, int e)
{
    for (LNode *p = head->next; p != NULL; p = p->next) {
        if (p->data == e) {
            return p;
        }
    }
    return NULL;
}

/* 释放普通链表 */
void FreeList(LinkList head)
{
    LNode *p = head;
    while (p != NULL) {
        LNode *next = p->next;
        free(p);
        p = next;
    }
}

/*
 * FreeListUntil —— 释放 [head, stop) 区间，遇到 stop 就停（不释放 stop）
 * 用于"两个链表共享尾部"的场景：A 释放完后，B 只能释放自己的前半段。
 */
void FreeListUntil(LinkList head, LNode *stop)
{
    LNode *p = head;
    while (p != NULL && p != stop) {
        LNode *next = p->next;
        free(p);
        p = next;
    }
}

/* ============================================================
 * 二、算法 ①：判断是否有环
 * ============================================================
 *
 * 【思路】快慢指针。slow 走 1 步，fast 走 2 步。
 *   - 有环：fast 先进环，绕圈后一定会从后面追上 slow（相对速度 1）。
 *   - 无环：fast 先走到 NULL。
 *
 * 【图解】
 *   1 → 2 → 3 → 4 → 5
 *           ↑         │
 *           └─────────┘
 *   slow、fast 都从 1 出发，fast 先进环，最终在环内某点追上 slow。
 *
 * 【复杂度】时间 O(n)，空间 O(1)。
 *
 * 【易错】循环条件必须写 fast != NULL && fast->next != NULL，
 * 只写一个会在偶数个结点时解引用 NULL。
 */
int HasCycle(LinkList head)
{
    LNode *slow = head;
    LNode *fast = head;

    while (fast != NULL && fast->next != NULL) {
        slow = slow->next;              /* 1 步 */
        fast = fast->next->next;        /* 2 步 */
        if (slow == fast) {
            return 1;                   /* 相遇：有环 */
        }
    }
    return 0;                           /* fast 走到头：无环 */
}

/* ============================================================
 * 三、算法 ②：找环的入口
 * ============================================================
 *
 * 【结论】相遇后，让一个指针从头结点出发，另一个从相遇点出发，
 *         两者都每次走 1 步，再次相遇的位置就是环入口。
 *
 * 【推导】
 *   设：
 *     a = 头结点到入口的距离
 *     b = 入口到相遇点的距离
 *     c = 相遇点回到入口的距离（环长 = b + c）
 *
 *   相遇时：
 *     慢指针走了 a + b
 *     快指针走了 a + b + k(b + c)，k >= 1（多绕了 k 圈）
 *     速度 2 倍：2(a+b) = a+b+k(b+c)
 *     化简：a + b = k(b+c)
 *     再化简：a = (k-1)(b+c) + c
 *
 *   含义：从头走 a 步 = 从相遇点走 c 步（再绕 k-1 圈）。
 *   所以两个指针同速走，一定在入口相遇。
 *
 * 【复杂度】时间 O(n)，空间 O(1)。
 */
LNode *FindCycleEntry(LinkList head)
{
    LNode *slow = head;
    LNode *fast = head;
    LNode *meet = NULL;

    /* ① 先找相遇点 */
    while (fast != NULL && fast->next != NULL) {
        slow = slow->next;
        fast = fast->next->next;
        if (slow == fast) {
            meet = slow;
            break;
        }
    }

    /* ② 无环 */
    if (meet == NULL) {
        return NULL;
    }

    /* ③ 一个从头，一个从相遇点，同速走 */
    LNode *p1 = head;
    LNode *p2 = meet;
    while (p1 != p2) {
        p1 = p1->next;
        p2 = p2->next;
    }
    return p1;                          /* 入口 */
}

/* ============================================================
 * 四、算法 ③：找倒数第 k 个结点
 * ============================================================
 *
 * 【思路】fast 先走 k 步，然后 slow、fast 同步走。
 *         fast 到 NULL 时，slow 正好在倒数第 k 个。
 *
 * 【图解】1 → 2 → 3 → 4 → 5，k = 2
 *   fast 先走 2 步到 3，slow 在 1
 *   slow=2, fast=4
 *   slow=3, fast=5
 *   slow=4, fast=NULL
 *   slow=4 就是倒数第 2 个 √
 *
 * 【复杂度】时间 O(n)，空间 O(1)。
 *
 * 【易错】fast 先走 k 步时，每步都要判空（k 可能大于表长）。
 */
LNode *FindKthFromEnd(LinkList head, int k)
{
    if (k < 1) {
        return NULL;
    }

    LNode *fast = head->next;
    LNode *slow = head->next;

    /* ① fast 先走 k 步 */
    for (int i = 0; i < k; i++) {
        if (fast == NULL) {
            return NULL;                /* k 超过表长 */
        }
        fast = fast->next;
    }

    /* ② 同步走 */
    while (fast != NULL) {
        slow = slow->next;
        fast = fast->next;
    }

    return slow;
}

/* ============================================================
 * 五、算法 ④：两个链表的第一个公共结点
 * ============================================================
 *
 * 【关键理解】单链表每个结点只有一个 next，所以一旦两个链表有公共结点，
 *             从该结点开始后面【全部重合】，形状像 Y，不是 X。
 *
 *   A: a1 → a2 → a3 ↘
 *                      c1 → c2 → c3
 *   B: b1 → b2 ──────↗
 *
 *   第一个公共结点是 c1。
 *
 * 【思路：长度差法】
 *   ① 分别求长度 lenA、lenB
 *   ② 长的先走 |lenA-lenB| 步，使两个指针"到末尾的距离"相同
 *   ③ 同步走，第一个相同的结点就是公共结点
 *
 * 【复杂度】时间 O(m+n)，空间 O(1)。
 *
 * 【易错】比较的是【指针】pa == pb，不是 pa->data == pb->data！
 * 值相同不代表是同一个结点。
 */
LNode *FindCommonNode(LinkList A, LinkList B)
{
    int lenA = Length(A);
    int lenB = Length(B);

    LNode *pa = A->next;
    LNode *pb = B->next;

    /* ① 长的先走差值步 */
    if (lenA > lenB) {
        for (int i = 0; i < lenA - lenB; i++) {
            pa = pa->next;
        }
    } else {
        for (int i = 0; i < lenB - lenA; i++) {
            pb = pb->next;
        }
    }

    /* ② 同步走，找第一个相同指针 */
    while (pa != NULL && pb != NULL) {
        if (pa == pb) {                 /* 比较指针，不是 data！ */
            return pa;
        }
        pa = pa->next;
        pb = pb->next;
    }
    return NULL;                        /* 没有公共结点 */
}

/* ============================================================
 * 六、测试
 * ============================================================ */
int main(void)
{
    printf("========== 链表算法（二）测试 ==========\n\n");

    /* ---------- ① 判环 ---------- */
    printf("【算法 ①】判断是否有环\n");

    /* 无环链表 1..5 */
    int a1[] = {1, 2, 3, 4, 5};
    LinkList noCycle = BuildList(a1, 5);
    if (noCycle == NULL) return 1;
    printf("  1→2→3→4→5：HasCycle = %d（0 表示无环）\n", HasCycle(noCycle));
    FreeList(noCycle);

    /* 有环链表 1..6，6 指回 3 */
    LinkList cycle = BuildList(a1, 5);      /* 1..5 */
    if (cycle == NULL) return 1;
    Append(cycle, 6);                        /* 1..6 */
    LNode *tail = FindNode(cycle, 6);
    LNode *entry3 = FindNode(cycle, 3);
    if (tail != NULL && entry3 != NULL) {
        tail->next = entry3;                 /* 造环：6 → 3 */
    }
    printf("  1→2→3→4→5→6→3（环）：HasCycle = %d（1 表示有环）\n",
           HasCycle(cycle));
    printf("\n");

    /* ---------- ② 找环入口 ---------- */
    printf("【算法 ②】找环的入口\n");
    LNode *entry = FindCycleEntry(cycle);
    if (entry != NULL) {
        printf("  环入口结点的值 = %d（应该是 3）\n", entry->data);
    } else {
        printf("  无环\n");
    }
    printf("  ★ 推导：a = (k-1)(b+c) + c，所以从头和从相遇点同速走会在入口相遇\n\n");

    /* 释放前先断环，否则 FreeList 会绕圈死循环 */
    if (tail != NULL) {
        tail->next = NULL;
    }
    FreeList(cycle);
    cycle = NULL;

    /* ---------- ③ 倒数第 k 个 ---------- */
    printf("【算法 ③】找倒数第 k 个结点\n");
    int a2[] = {10, 20, 30, 40, 50};
    LinkList L = BuildList(a2, 5);
    if (L == NULL) return 1;
    PrintList("L", L);

    int ks[] = {1, 2, 3, 5, 6, 0};
    for (int i = 0; i < 6; i++) {
        LNode *p = FindKthFromEnd(L, ks[i]);
        if (p != NULL) {
            printf("  倒数第 %d 个 = %d\n", ks[i], p->data);
        } else {
            printf("  倒数第 %d 个：不存在（返回 NULL）\n", ks[i]);
        }
    }
    FreeList(L);
    L = NULL;
    printf("\n");

    /* ---------- ④ 公共结点 ---------- */
    printf("【算法 ④】两个链表的第一个公共结点\n");

    /*
     * 构造 Y 型：
     *   A: 1 → 2 → 3 ↘
     *                  6 → 7
     *   B: 4 → 5 ──────↗
     */
    int aA[] = {1, 2, 3};
    int aB[] = {4, 5};
    LinkList A = BuildList(aA, 3);
    LinkList B = BuildList(aB, 2);
    if (A == NULL || B == NULL) return 1;

    /* 手工创建共享部分 6 → 7 */
    LNode *c1 = (LNode *)malloc(sizeof(LNode));
    LNode *c2 = (LNode *)malloc(sizeof(LNode));
    if (c1 == NULL || c2 == NULL) return 1;
    c1->data = 6;
    c2->data = 7;
    c1->next = c2;
    c2->next = NULL;

    /* A 的尾巴（3）和 B 的尾巴（5）都指向 c1 */
    FindNode(A, 3)->next = c1;
    FindNode(B, 5)->next = c1;

    printf("  A: 1 → 2 → 3 → 6 → 7\n");
    printf("  B: 4 → 5 → 6 → 7\n");
    printf("  （6、7 是两个链表共享的结点）\n");

    LNode *common = FindCommonNode(A, B);
    if (common != NULL) {
        printf("  第一个公共结点的值 = %d（应该是 6）\n", common->data);
    } else {
        printf("  没有公共结点\n");
    }

    /* 无公共结点的情况 */
    int aC[] = {8, 9};
    LinkList C = BuildList(aC, 2);
    if (C != NULL) {
        LNode *none = FindCommonNode(A, C);
        printf("  A 和 [8,9] 的公共结点：%s\n",
               none == NULL ? "无（正确）" : "有（错误）");
        FreeList(C);
    }

    /* 释放：A 释放全部（包括共享的 6、7）；B 只释放自己的 4、5 */
    FreeListUntil(A, NULL);
    FreeListUntil(B, c1);       /* 遇到 c1 就停，避免二次释放 */
    A = NULL;
    B = NULL;

    printf("\n========== 测试结束 ==========\n");
    return 0;
}
