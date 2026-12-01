/*
 * ============================================================
 * 01_seqlist_static.c —— 静态顺序表：全部基本操作 + 边界测试
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 用"固定大小的数组"实现线性表，把 408 大纲要求的基本操作全部写一遍：
 *   InitList      初始化
 *   Empty         判空
 *   Length        求表长
 *   PrintList     打印（同时打印位序和下标，专治"位序/下标"混淆）
 *   ListInsert    在第 i 个位置插入（位序从 1 开始）
 *   ListDelete    删除第 i 个元素
 *   GetElem       按位查找
 *   LocateElem    按值查找
 *
 * 【生活比喻】
 * 静态顺序表就像"买了 10 个格子的固定药盒"：
 *   - 格子数是编译时定死的（MaxSize = 10），运行期间不能变；
 *   - length 是"已经装了几颗药"，不是"药盒有几个格子"；
 *   - 想装第 11 颗？装不下，只能换更大的药盒（改 MaxSize 重新编译）。
 *
 * 【本文件的核心约定（务必记住）】
 *   位序 i：从 1 开始，范围 1 ~ length（插入可到 length+1）
 *   下标 j：从 0 开始，范围 0 ~ length-1
 *   转换：j = i - 1
 *   第 i 个元素存在 data[i-1] 里！
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall 01_seqlist_static.c -o 01_seqlist_static.exe
 *   ./01_seqlist_static.exe
 * ============================================================
 */

#include <stdio.h>

#define MaxSize 10          /* 药盒的格子数：最多装 10 个元素 */

/* ============================================================
 * 一、结构体定义
 * ============================================================
 *
 * data[MaxSize]：真正装数据的数组，10 个 int 格子直接长在结构体里。
 * length       ：当前装了几个元素（表长），不是容量！
 *
 * 生活比喻：data 是 10 个焊死的格子，length 是"已入住人数"。
 */
typedef struct {
    int data[MaxSize];
    int length;
} SqList;

/* ============================================================
 * 二、基本操作
 * ============================================================ */

/*
 * InitList —— 初始化
 * 参数：L 是顺序表的地址（要修改表本身，所以传指针）
 * 返回：无
 *
 * 只把 length 设为 0，不清理 data。
 * 原因：length = 0 就表示"一个元素都没有"，data 里的垃圾值不会被访问。
 * 但 length 必须初始化！否则它是随机值，后续操作会越界。
 */
void InitList(SqList *L)
{
    L->length = 0;
}

/*
 * Empty —— 判空
 * 参数：L（值传递，只读不改，复制一份没关系）
 * 返回：1 表示空表，0 表示非空
 */
int Empty(SqList L)
{
    return (L.length == 0) ? 1 : 0;
}

/*
 * Length —— 求表长
 * 返回：当前元素个数（不是 MaxSize）
 */
int Length(SqList L)
{
    return L.length;
}

/*
 * PrintList —— 打印整张表
 * 参数：L
 * 返回：无
 *
 * 故意把"位序"和"下标"分两行打印，让你一眼看清对应关系：
 *   位序:   1   2   3
 *   值  :  10  20  30
 *   下标:   0   1   2
 * 空表时打印"（空表）"，避免打印一堆垃圾值。
 */
void PrintList(SqList L)
{
    if (L.length == 0) {
        printf("  （空表）\n");
        return;
    }

    printf("  位序:");
    for (int i = 0; i < L.length; i++) {
        printf("%4d", i + 1);           /* 打印位序 = 下标 + 1 */
    }
    printf("\n");

    printf("  值  :");
    for (int i = 0; i < L.length; i++) {
        printf("%4d", L.data[i]);       /* 按顺序打印每个元素 */
    }
    printf("\n");

    printf("  下标:");
    for (int i = 0; i < L.length; i++) {
        printf("%4d", i);               /* 打印真实下标，从 0 开始 */
    }
    printf("\n");
}

/*
 * ListInsert —— 在第 i 个位置插入元素 e
 * 参数：
 *   L：顺序表指针（要修改 length 和 data，必须传地址）
 *   i：位序，合法范围 1 ~ length+1
 *   e：要插入的值
 * 返回：1 成功，0 失败（i 非法或表满）
 *
 * 【算法步骤】
 *   ① 检查 i 是否在 1 ~ length+1
 *   ② 检查表是否已满（length >= MaxSize）
 *   ③ 从后往前，把第 i 个到第 n 个元素依次后移一位
 *   ④ data[i-1] = e
 *   ⑤ length++
 *
 * 【为什么从后往前移？】
 * 如果从前往后，data[i-1] 会先被 data[i-2] 覆盖，然后 data[i] 又被
 * 已经改过的 data[i-1] 覆盖，数据像多米诺骨牌一样全被冲掉。
 * 从后往前移，每次都把元素搬进"空位"，空位从末尾一路前移，绝不覆盖。
 */
int ListInsert(SqList *L, int i, int e)
{
    /* ① 位序合法性：1 ~ length+1（length+1 表示追加到表尾） */
    if (i < 1 || i > L->length + 1) {
        printf("  [插入失败] 位序 %d 非法，合法范围 1 ~ %d\n", i, L->length + 1);
        return 0;
    }

    /* ② 容量检查：表满了就不能再插 */
    if (L->length >= MaxSize) {
        printf("  [插入失败] 表已满（MaxSize = %d）\n", MaxSize);
        return 0;
    }

    /* ③ 从后往前，把第 i 个及以后的元素后移一位
     *    j 是【下标】，从 length 开始（最后一个元素的后一个空位）
     *    一直搬到 j == i，即把 data[i-1] 搬到 data[i] */
    for (int j = L->length; j >= i; j--) {
        L->data[j] = L->data[j - 1];
    }

    /* ④ 位序 i 对应下标 i-1，把新元素放进去 */
    L->data[i - 1] = e;

    /* ⑤ 表长加 1 */
    L->length++;

    return 1;
}

/*
 * ListDelete —— 删除第 i 个元素，并用 *e 带回它的值
 * 参数：
 *   L：顺序表指针
 *   i：位序，合法范围 1 ~ length
 *   e：int 指针，用来把被删的值"带回"给调用者
 * 返回：1 成功，0 失败
 *
 * 【算法步骤】
 *   ① 检查 i 是否在 1 ~ length
 *   ② *e = data[i-1]（先保存被删的值）
 *   ③ 从前往后，把第 i+1 个到第 n 个元素依次前移一位
 *   ④ length--
 *
 * 【为什么从前往后移？】
 * 第 i 个元素的值已经保存到 *e 了，它的位置可以放心被覆盖。
 * 从前往后，每次把后一个元素搬进前一个"空位"，空位从 i-1 一路后移，
 * 不会覆盖还没搬的元素。从后往前则会把还没搬的元素先覆盖掉。
 */
int ListDelete(SqList *L, int i, int *e)
{
    /* ① 位序合法性：1 ~ length（不能删不存在的元素） */
    if (i < 1 || i > L->length) {
        printf("  [删除失败] 位序 %d 非法，合法范围 1 ~ %d\n", i, L->length);
        return 0;
    }

    /* ② 保存被删元素的值，通过指针带回 */
    *e = L->data[i - 1];

    /* ③ 从前往后前移：把 data[j] 搬到 data[j-1] */
    for (int j = i; j < L->length; j++) {
        L->data[j - 1] = L->data[j];
    }

    /* ④ 表长减 1。data[length] 里的旧值不用清，下次插入会覆盖 */
    L->length--;

    return 1;
}

/*
 * GetElem —— 按位查找，取第 i 个元素
 * 参数：L、位序 i、int* e 用来带回结果
 * 返回：1 成功，0 失败
 *
 * 时间复杂度 O(1)：数组支持随机访问，算一次地址就能拿到。
 * 注意 data[i-1]，不是 data[i]！
 */
int GetElem(SqList L, int i, int *e)
{
    if (i < 1 || i > L.length) {
        printf("  [取值失败] 位序 %d 非法，合法范围 1 ~ %d\n", i, L.length);
        return 0;
    }

    *e = L.data[i - 1];             /* 位序 i → 下标 i-1 */
    return 1;
}

/*
 * LocateElem —— 按值查找，返回第一个等于 e 的元素的【位序】
 * 参数：L、要找的值 e
 * 返回：位序（1 开始）；找不到返回 0
 *
 * 时间复杂度 O(n)，平均比较 (n+1)/2 次。
 * 注意循环变量 i 是【下标】，返回时要 i+1 才是位序。
 */
int LocateElem(SqList L, int e)
{
    for (int i = 0; i < L.length; i++) {
        if (L.data[i] == e) {
            return i + 1;           /* 下标 i → 位序 i+1 */
        }
    }
    return 0;                       /* 0 表示没找到（位序没有 0） */
}

/* ============================================================
 * 三、测试：把各种边界都走一遍
 * ============================================================ */
int main(void)
{
    SqList L;
    int e;

    printf("========== 静态顺序表完整测试 ==========\n\n");

    /* ---------- 测试 1：初始化与空表 ---------- */
    printf("【测试 1】初始化\n");
    InitList(&L);
    printf("  表长 = %d，是否为空 = %d\n", Length(L), Empty(L));
    PrintList(L);
    printf("\n");

    /* ---------- 测试 2：依次在表尾追加 ---------- */
    printf("【测试 2】依次在表尾追加 10 20 30 40 50\n");
    for (int v = 10; v <= 50; v += 10) {
        /* 追加位置 = length + 1 */
        ListInsert(&L, L.length + 1, v);
    }
    PrintList(L);
    printf("  表长 = %d\n\n", Length(L));

    /* ---------- 测试 3：在中间插入 ---------- */
    printf("【测试 3】在第 3 个位置插入 99\n");
    printf("  （第 3 个及以后的元素要整体后移一位）\n");
    ListInsert(&L, 3, 99);
    PrintList(L);
    printf("  表长 = %d\n\n", Length(L));

    /* ---------- 测试 4：非法位序 ---------- */
    printf("【测试 4】非法插入位序\n");
    printf("  尝试在第 0 个位置插入：\n");
    ListInsert(&L, 0, 111);
    printf("  尝试在第 100 个位置插入：\n");
    ListInsert(&L, 100, 222);
    printf("\n");

    /* ---------- 测试 5：按位查找 ---------- */
    printf("【测试 5】按位查找\n");
    if (GetElem(L, 2, &e)) {
        printf("  第 2 个元素 = %d（下标 1）\n", e);
    }
    if (GetElem(L, 6, &e)) {
        printf("  第 6 个元素 = %d（下标 5）\n", e);
    }
    printf("  尝试查第 99 个元素：\n");
    GetElem(L, 99, &e);
    printf("\n");

    /* ---------- 测试 6：按值查找 ---------- */
    printf("【测试 6】按值查找\n");
    printf("  值 30 的位序 = %d\n", LocateElem(L, 30));
    printf("  值 40 的位序 = %d\n", LocateElem(L, 40));
    printf("  值 999 的位序 = %d（0 表示没找到）\n\n", LocateElem(L, 999));

    /* ---------- 测试 7：删除 ---------- */
    printf("【测试 7】删除第 3 个元素\n");
    if (ListDelete(&L, 3, &e)) {
        printf("  被删除的值 = %d\n", e);
    }
    PrintList(L);
    printf("  表长 = %d\n\n", Length(L));

    printf("  尝试删除第 0 个：\n");
    ListDelete(&L, 0, &e);
    printf("  尝试删除第 99 个：\n");
    ListDelete(&L, 99, &e);
    printf("\n");

    /* ---------- 测试 8：装满再插 ---------- */
    printf("【测试 8】把表装满，再尝试插入\n");
    /* 现在 length = 5，从第 6 个位置开始追加 60 70 80 90 100 */
    for (int v = 60; v <= 100; v += 10) {
        ListInsert(&L, L.length + 1, v);
    }
    PrintList(L);
    printf("  表长 = %d（已满）\n", Length(L));
    printf("  再插入第 11 个元素：\n");
    ListInsert(&L, L.length + 1, 110);
    printf("\n");

    /* ---------- 测试 9：删空 ---------- */
    printf("【测试 9】从表头反复删除，直到空表\n");
    while (!Empty(L)) {
        ListDelete(&L, 1, &e);
    }
    printf("  删除完毕，表长 = %d，是否为空 = %d\n", Length(L), Empty(L));
    PrintList(L);

    printf("\n========== 测试结束 ==========\n");
    return 0;
}
