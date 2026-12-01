/*
 * ============================================================
 * 02_seqlist_dynamic.c —— 动态顺序表：初始化、扩容、插入、删除、查找
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 静态顺序表一旦装满就没办法了。动态顺序表用 malloc 申请堆内存，
 * 装不下时用 realloc 换一块更大的，把老数据搬过去。
 *
 * 本章最重要的三个函数：
 *   malloc  —— 申请内存，失败返回 NULL，必须检查！
 *   realloc —— 扩大/缩小内存，可能搬到新地址，必须用临时指针接！
 *   free    —— 归还内存，之后指针要置 NULL，防止悬空指针！
 *
 * 【生活比喻】
 * 动态顺序表就像"可换租的房子"：
 *   - 一开始租一居室（initSize 个格子）；
 *   - 东西多了，找中介换两居室（realloc）；
 *   - 中介可能给你同一栋楼的另一间（原地扩大），也可能换小区（搬家复制）；
 *   - 换房失败时，老房子还在，千万别把老钥匙扔了（不能直接覆盖原指针）。
 *
 * 【本文件的结构】
 *   SeqList 结构体：int *data + length + maxSize
 *   InitList        初始化，申请初始容量
 *   IncreaseSize    扩容
 *   ListInsert      插入（满了自动扩容）
 *   ListDelete      删除
 *   GetElem         按位查找
 *   LocateElem      按值查找
 *   PrintList       打印（同时显示容量和表长）
 *   DestroyList     销毁，释放内存
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>         /* malloc / realloc / free 在这里 */

/*
 * 动态顺序表的结构体
 *
 * data    ：指向堆上的数组，不是数组本身！它只存一个地址（8 字节）。
 * length  ：当前元素个数。
 * maxSize ：当前容量（最多能装多少个）。
 *
 * 生活比喻：data 是"仓库地址"这张纸条，真正的货在仓库（堆）里。
 */
typedef struct {
    int *data;
    int length;
    int maxSize;
} SeqList;

/* ============================================================
 * 一、初始化与销毁
 * ============================================================ */

/*
 * InitList —— 初始化动态顺序表
 * 参数：
 *   L        ：表指针
 *   initSize ：初始容量（至少为 1）
 * 返回：1 成功，0 失败（内存分配失败或参数非法）
 *
 * 步骤：
 *   ① 检查 initSize 是否合法
 *   ② malloc 申请 initSize 个 int 的内存
 *   ③ 检查 malloc 返回值是否为 NULL
 *   ④ 设置 length = 0、maxSize = initSize
 */
int InitList(SeqList *L, int initSize)
{
    /* ① 容量必须为正数 */
    if (initSize < 1) {
        printf("  [初始化失败] 初始容量必须 >= 1\n");
        return 0;
    }

    /* ② 申请内存。sizeof(int) 通常是 4，但不要写死 4，让编译器算 */
    L->data = (int *)malloc((size_t)initSize * sizeof(int));

    /* ③ 必须检查！内存不足时 malloc 返回 NULL，
     *    不检查就 L->data[0] = ... 会直接崩溃 */
    if (L->data == NULL) {
        printf("  [初始化失败] 内存分配失败\n");
        return 0;
    }

    /* ④ 初始化状态 */
    L->length = 0;
    L->maxSize = initSize;
    return 1;
}

/*
 * DestroyList —— 销毁顺序表，把内存还给系统
 * 返回：无
 *
 * free 之后必须把 data 置 NULL！
 * 因为 free 只是"内存被回收"，data 里存的地址值并没有变，
 * 它现在指向一块"已经不属于你"的内存（悬空指针）。
 * 置 NULL 后，万一误用，程序会立刻崩溃，容易定位；
 * 不置 NULL 则可能悄悄写坏别人的数据，极难排查。
 */
void DestroyList(SeqList *L)
{
    if (L->data != NULL) {
        free(L->data);
        L->data = NULL;         /* 防止悬空指针 */
    }
    L->length = 0;
    L->maxSize = 0;
}

/* ============================================================
 * 二、扩容
 * ============================================================ */

/*
 * IncreaseSize —— 扩容
 * 参数：
 *   L       ：表指针
 *   addSize ：要增加的容量（必须 > 0）
 * 返回：1 成功，0 失败
 *
 * 【关键坑：realloc 不能直接赋给 L->data】
 *
 * 错误写法：
 *     L->data = realloc(L->data, newSize);
 *     if (L->data == NULL) { ... }
 * 如果 realloc 失败返回 NULL，L->data 变成 NULL，
 * 原来那块内存的地址就彻底丢了 —— 既不能用也 free 不了，内存泄漏！
 *
 * 正确写法：先用临时指针接，确认非空，再赋给 L->data。
 */
int IncreaseSize(SeqList *L, int addSize)
{
    if (addSize <= 0) {
        return 0;
    }

    int newCapacity = L->maxSize + addSize;

    /* ① 用临时指针接 realloc 的返回值 */
    int *newData = (int *)realloc(L->data, (size_t)newCapacity * sizeof(int));

    /* ② 失败：老内存还在，L->data 仍然有效，直接返回 */
    if (newData == NULL) {
        printf("  [扩容失败] 内存不足，当前容量仍为 %d\n", L->maxSize);
        return 0;
    }

    /* ③ 成功：更新指针和容量 */
    L->data = newData;
    L->maxSize = newCapacity;
    printf("  [扩容成功] 容量 %d → %d\n", newCapacity - addSize, newCapacity);
    return 1;
}

/* ============================================================
 * 三、基本操作
 * ============================================================ */

/*
 * PrintList —— 打印表的内容、表长、容量
 */
void PrintList(SeqList L)
{
    printf("  length = %d, maxSize = %d\n", L.length, L.maxSize);

    if (L.length == 0) {
        printf("  内容：（空表）\n");
        return;
    }

    printf("  位序:");
    for (int i = 0; i < L.length; i++) {
        printf("%4d", i + 1);
    }
    printf("\n  值  :");
    for (int i = 0; i < L.length; i++) {
        printf("%4d", L.data[i]);
    }
    printf("\n");
}

/*
 * ListInsert —— 在第 i 个位置插入 e，满了会自动扩容
 * 参数：L、位序 i（1 ~ length+1）、值 e
 * 返回：1 成功，0 失败
 *
 * 和静态版的区别：多了一步"容量检查 + 扩容"。
 * 扩容策略这里用"每次增加 5 个"，方便观察。工程上常用"容量翻倍"，
 * 因为翻倍的均摊代价更低（复制次数是几何级数）。
 */
int ListInsert(SeqList *L, int i, int e)
{
    /* ① 位序检查 */
    if (i < 1 || i > L->length + 1) {
        printf("  [插入失败] 位序 %d 非法，合法范围 1 ~ %d\n", i, L->length + 1);
        return 0;
    }

    /* ② 容量检查：满了就扩容 */
    if (L->length >= L->maxSize) {
        printf("  表已满，尝试扩容...\n");
        if (!IncreaseSize(L, 5)) {      /* 每次增加 5 个 */
            return 0;                   /* 扩容失败，插入失败 */
        }
    }

    /* ③ 从后往前，元素后移一位 */
    for (int j = L->length; j >= i; j--) {
        L->data[j] = L->data[j - 1];
    }

    /* ④ 放入新元素（位序 i → 下标 i-1） */
    L->data[i - 1] = e;

    /* ⑤ 表长加 1 */
    L->length++;
    return 1;
}

/*
 * ListDelete —— 删除第 i 个元素，用 *e 带回
 * 参数：L、位序 i（1 ~ length）、int* e
 * 返回：1 成功，0 失败
 */
int ListDelete(SeqList *L, int i, int *e)
{
    if (i < 1 || i > L->length) {
        printf("  [删除失败] 位序 %d 非法，合法范围 1 ~ %d\n", i, L->length);
        return 0;
    }

    *e = L->data[i - 1];            /* 先保存被删的值 */

    /* 从前往后，元素前移一位 */
    for (int j = i; j < L->length; j++) {
        L->data[j - 1] = L->data[j];
    }

    L->length--;
    return 1;
}

/*
 * GetElem —— 按位查找，O(1)
 */
int GetElem(SeqList L, int i, int *e)
{
    if (i < 1 || i > L.length) {
        return 0;
    }
    *e = L.data[i - 1];
    return 1;
}

/*
 * LocateElem —— 按值查找，返回位序，找不到返回 0
 */
int LocateElem(SeqList L, int e)
{
    for (int i = 0; i < L.length; i++) {
        if (L.data[i] == e) {
            return i + 1;
        }
    }
    return 0;
}

/* ============================================================
 * 四、测试
 * ============================================================ */
int main(void)
{
    SeqList L;
    int e;

    printf("========== 动态顺序表测试 ==========\n\n");

    /* ---------- 1. 初始化容量 3 ---------- */
    printf("【1】初始化：初始容量 3\n");
    if (!InitList(&L, 3)) {
        return 1;                   /* 初始化失败，直接退出 */
    }
    PrintList(L);
    printf("\n");

    /* ---------- 2. 插入 5 个元素，触发两次扩容 ---------- */
    printf("【2】依次追加 10 20 30 40 50（容量 3 不够，会自动扩容）\n");
    for (int v = 10; v <= 50; v += 10) {
        ListInsert(&L, L.length + 1, v);
        PrintList(L);
    }
    printf("\n");

    /* ---------- 3. 中间插入 ---------- */
    printf("【3】在第 2 个位置插入 99\n");
    ListInsert(&L, 2, 99);
    PrintList(L);
    printf("\n");

    /* ---------- 4. 按位查找 ---------- */
    printf("【4】按位查找\n");
    if (GetElem(L, 1, &e)) printf("  第 1 个 = %d\n", e);
    if (GetElem(L, 6, &e)) printf("  第 6 个 = %d\n", e);
    printf("  第 100 个：%s\n", GetElem(L, 100, &e) ? "找到" : "不存在");
    printf("\n");

    /* ---------- 5. 按值查找 ---------- */
    printf("【5】按值查找\n");
    printf("  99 的位序 = %d\n", LocateElem(L, 99));
    printf("  50 的位序 = %d\n", LocateElem(L, 50));
    printf("  12345 的位序 = %d（0 表示没找到）\n\n", LocateElem(L, 12345));

    /* ---------- 6. 删除 ---------- */
    printf("【6】删除第 2 个元素\n");
    if (ListDelete(&L, 2, &e)) {
        printf("  被删除的值 = %d\n", e);
    }
    PrintList(L);
    printf("\n");

    /* ---------- 7. 不断插入，观察扩容 ---------- */
    printf("【7】继续追加 60 ~ 100，观察扩容过程\n");
    for (int v = 60; v <= 100; v += 10) {
        ListInsert(&L, L.length + 1, v);
    }
    PrintList(L);
    printf("\n");

    /* ---------- 8. 非法操作 ---------- */
    printf("【8】非法操作测试\n");
    printf("  第 0 个位置插入：\n");
    ListInsert(&L, 0, 1);
    printf("  删除第 999 个：\n");
    ListDelete(&L, 999, &e);
    printf("\n");

    /* ---------- 9. 销毁 ---------- */
    printf("【9】销毁表\n");
    DestroyList(&L);
    printf("  data 是否为 NULL：%s\n", (L.data == NULL) ? "是" : "否");
    printf("  length = %d, maxSize = %d\n", L.length, L.maxSize);

    printf("\n========== 测试结束 ==========\n");
    return 0;
}
