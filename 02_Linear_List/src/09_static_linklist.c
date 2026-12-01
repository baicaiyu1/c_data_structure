/*
 * ============================================================
 * 09_static_linklist.c —— 静态链表：用数组下标当指针
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 没有指针的语言怎么实现链表？用数组下标！
 *
 *   struct { int data; int next; } node[MaxSize];
 *
 *   - next 存的是【下一个结点的数组下标】，不是内存地址；
 *   - node[0] 固定作为头结点；
 *   - next == -1 表示链表结束（相当于 NULL）；
 *   - next == -2 表示这个格子空闲（本文件自定的约定）。
 *
 * 【生活比喻】
 * 普通链表是"纸条上写门牌号"（真实地址），
 * 静态链表是"纸条上写'第几号柜子'"（数组下标）。
 * 柜子数量固定，你只能在有限的柜子之间跳来跳去。
 *
 * 【本文件的约定】
 *   下标 0      ：头结点，data 无效
 *   next = -1   ：链表结束
 *   next = -2   ：空闲格子
 *   数据从下标 1 开始放
 *
 * 【静态链表的优缺点】
 *   优点：不用指针、能随机访问数组、适合不支持指针的语言/嵌入式环境
 *   缺点：容量固定、插入删除要自己管理空闲格子、不能动态扩容
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall 09_static_linklist.c -o 09_static_linklist.exe
 *   ./09_static_linklist.exe
 * ============================================================
 */

#include <stdio.h>

#define MaxSize 10              /* 数组总容量（含头结点） */

/* 静态链表结点：data 存值，next 存下一个结点的下标 */
typedef struct {
    int data;
    int next;
} SLinkNode;

/* 静态链表：一个结构体包住整个数组，方便传参 */
typedef struct {
    SLinkNode node[MaxSize];
} SLinkList;

/* ============================================================
 * 一、初始化与工具
 * ============================================================ */

/*
 * InitList —— 初始化
 * ① 所有格子的 next 设为 -2（空闲）
 * ② 头结点 node[0].next = -1（空表）
 */
void InitList(SLinkList *L)
{
    for (int i = 0; i < MaxSize; i++) {
        L->node[i].data = 0;
        L->node[i].next = -2;       /* 先全部标记为空闲 */
    }
    L->node[0].next = -1;           /* 头结点：后面没有元素 */
}

/*
 * MallocNode —— 找一个空闲格子，返回它的下标
 * 返回：空闲下标；没有空闲返回 -1
 *
 * 相当于普通链表的 malloc，只是从"数组里找空位"。
 * 注意从下标 1 开始找，0 是头结点，不能占。
 */
int MallocNode(SLinkList *L)
{
    for (int i = 1; i < MaxSize; i++) {
        if (L->node[i].next == -2) {
            return i;
        }
    }
    return -1;                      /* 没有空闲格子 */
}

/*
 * FreeNode —— 把一个格子标记为空闲
 * 相当于 free，但只是把 next 改成 -2，内存（数组格子）还在。
 */
void FreeNode(SLinkList *L, int index)
{
    if (index > 0 && index < MaxSize) {
        L->node[index].next = -2;
    }
}

/*
 * Length —— 求表长
 * 从 node[0].next 开始，顺着下标走，数到 -1 为止。
 */
int Length(SLinkList L)
{
    int len = 0;
    int p = L.node[0].next;
    while (p != -1) {
        len++;
        p = L.node[p].next;
    }
    return len;
}

/*
 * PrintList —— 按逻辑顺序打印
 *
 * 【重点】打印的是"顺着 next 跳"的顺序，不是数组的物理顺序。
 * 输出格式：10(下标1) -> 20(下标2) -> ...
 */
void PrintList(const char *name, SLinkList L)
{
    printf("  %s: ", name);

    int p = L.node[0].next;         /* 从第一个数据结点开始 */
    if (p == -1) {
        printf("（空表）\n");
        return;
    }

    while (p != -1) {
        printf("%d(下标%d) -> ", L.node[p].data, p);
        p = L.node[p].next;
    }
    printf("结束(-1)\n");
}

/*
 * PrintArray —— 打印底层数组的物理状态
 * 让你看清"物理顺序"和"逻辑顺序"可以完全不同。
 */
void PrintArray(SLinkList L)
{
    printf("  底层数组：\n");
    printf("    下标 :");
    for (int i = 0; i < MaxSize; i++) {
        printf("%4d", i);
    }
    printf("\n    data :");
    for (int i = 0; i < MaxSize; i++) {
        printf("%4d", L.node[i].data);
    }
    printf("\n    next :");
    for (int i = 0; i < MaxSize; i++) {
        printf("%4d", L.node[i].next);   /* -2 空闲，-1 结束 */
    }
    printf("\n");
}

/* ============================================================
 * 二、插入与删除
 * ============================================================ */

/*
 * Insert —— 在第 i 个位置插入 e
 * 参数：L、位序 i（1 ~ length+1）、e
 * 返回：1 成功，0 失败
 *
 * 【步骤】
 *   ① 找第 i-1 个结点（前驱）的下标 p
 *   ② 申请一个空闲下标 newIdx
 *   ③ node[newIdx].data = e
 *   ④ node[newIdx].next = node[p].next   （先接）
 *   ⑤ node[p].next = newIdx              （后断）
 *
 * 【和普通链表完全一样】，只是把指针换成了整数下标，
 * 把 NULL 换成了 -1。
 */
int Insert(SLinkList *L, int i, int e)
{
    if (i < 1 || i > Length(*L) + 1) {
        printf("  [插入失败] 位序 %d 非法，合法范围 1 ~ %d\n", i, Length(*L) + 1);
        return 0;
    }

    /* ① 找前驱：从头结点（下标 0）开始，走 i-1 步 */
    int p = 0;
    int j = 0;
    while (j < i - 1 && p != -1) {
        p = L->node[p].next;
        j++;
    }
    if (p == -1) {
        printf("  [插入失败] 找不到前驱\n");
        return 0;
    }

    /* ② 申请空闲格子 */
    int newIdx = MallocNode(L);
    if (newIdx == -1) {
        printf("  [插入失败] 没有空闲格子（数组满了）\n");
        return 0;
    }

    /* ③ 填数据 */
    L->node[newIdx].data = e;

    /* ④⑤ 先接后断 */
    L->node[newIdx].next = L->node[p].next;
    L->node[p].next = newIdx;

    return 1;
}

/*
 * Delete —— 删除第 i 个元素，用 *e 带回
 * 返回：1 成功，0 失败
 *
 * 【步骤】
 *   ① 找第 i-1 个结点（前驱）下标 p
 *   ② q = node[p].next（要删的结点下标）
 *   ③ node[p].next = node[q].next（跨过 q）
 *   ④ *e = node[q].data
 *   ⑤ FreeNode(q)（标记 -2）
 *   ⑥ 可选：把 node[q].data 清零
 */
int Delete(SLinkList *L, int i, int *e)
{
    if (i < 1 || i > Length(*L)) {
        printf("  [删除失败] 位序 %d 非法，合法范围 1 ~ %d\n", i, Length(*L));
        return 0;
    }

    /* ① 找前驱 */
    int p = 0;
    int j = 0;
    while (j < i - 1 && p != -1) {
        p = L->node[p].next;
        j++;
    }
    if (p == -1 || L->node[p].next == -1) {
        return 0;
    }

    /* ② 要删的结点 */
    int q = L->node[p].next;

    /* ③ 跨过 q */
    L->node[p].next = L->node[q].next;

    /* ④ 保存值 */
    *e = L->node[q].data;

    /* ⑤ 标记空闲 */
    FreeNode(L, q);
    L->node[q].data = 0;

    return 1;
}

/*
 * LocateElem —— 按值查找，返回位序（1 开始），找不到返回 0
 *
 * 注意：遍历时 j 从 1 开始，p 从 node[0].next 开始，
 * 每走一步 j++，返回 j 就是位序。
 */
int LocateElem(SLinkList L, int e)
{
    int p = L.node[0].next;
    int j = 1;
    while (p != -1) {
        if (L.node[p].data == e) {
            return j;
        }
        p = L.node[p].next;
        j++;
    }
    return 0;
}

/* ============================================================
 * 三、测试
 * ============================================================ */
int main(void)
{
    SLinkList L;
    int e;

    printf("========== 静态链表测试 ==========\n\n");

    /* ---------- 1. 初始化 ---------- */
    printf("【1】初始化（MaxSize = %d，下标 0 是头结点）\n", MaxSize);
    InitList(&L);
    PrintList("L", L);
    PrintArray(L);
    printf("  表长 = %d\n\n", Length(L));

    /* ---------- 2. 尾插 10 20 30 ---------- */
    printf("【2】依次在表尾插入 10 20 30\n");
    for (int v = 10; v <= 30; v += 10) {
        Insert(&L, Length(L) + 1, v);
    }
    PrintList("L", L);
    PrintArray(L);
    printf("  表长 = %d\n\n", Length(L));

    /* ---------- 3. 中间插入 99 ---------- */
    printf("【3】在第 2 个位置插入 99\n");
    Insert(&L, 2, 99);
    PrintList("L", L);
    PrintArray(L);
    printf("  ★ 注意：逻辑顺序是 10,99,20,30，但物理下标不一定是这个顺序\n\n");

    /* ---------- 4. 按值查找 ---------- */
    printf("【4】按值查找\n");
    printf("  值 20 的位序 = %d\n", LocateElem(L, 20));
    printf("  值 99 的位序 = %d\n", LocateElem(L, 99));
    printf("  值 777 的位序 = %d（0 表示没找到）\n\n", LocateElem(L, 777));

    /* ---------- 5. 删除 ---------- */
    printf("【5】删除第 2 个元素\n");
    if (Delete(&L, 2, &e)) {
        printf("  被删除的值 = %d\n", e);
    }
    PrintList("L", L);
    PrintArray(L);
    printf("\n");

    /* ---------- 6. 删除后复用空闲格子 ---------- */
    printf("【6】再插入 77 到第 2 个位置（会复用刚才释放的格子）\n");
    Insert(&L, 2, 77);
    PrintList("L", L);
    PrintArray(L);
    printf("  ★ 观察 next 为 -2 的格子：空闲格子可以被重新分配\n\n");

    /* ---------- 7. 填满数组 ---------- */
    printf("【7】不断插入，直到数组满\n");
    int v = 100;
    while (Insert(&L, Length(L) + 1, v)) {
        v += 10;
    }
    PrintList("L", L);
    printf("  表长 = %d（最多 %d 个数据结点）\n\n", Length(L), MaxSize - 1);

    /* ---------- 8. 非法操作 ---------- */
    printf("【8】非法操作\n");
    Insert(&L, 0, 1);
    Insert(&L, 999, 1);
    Delete(&L, 0, &e);
    Delete(&L, 999, &e);

    printf("\n========== 测试结束 ==========\n");
    return 0;
}
