/*
 * ============================================================
 * 03_linkstack.c —— 链栈（用单链表实现栈）
 * ============================================================
 *
 * 【顺序栈的痛点是什么？】
 *
 * 01/02 文件里的顺序栈用固定大小的数组，容量写死了。
 * 栈满了就只能报错"上溢"，哪怕内存还多得是，也用不上。
 * 如果事先把 MAXSIZE 开得很大，又可能浪费内存。
 *
 * 链栈就是来解决这个问题的：用链表实现栈，
 * 要多少结点就 malloc 多少，理论上只受内存总量限制，不存在"栈满"。
 *
 * 【链栈到底长什么样？】
 *
 * 栈的特点是"只在一端增删"。用单链表实现时，应该在哪一端操作？
 *
 *   选项 A：在链表【尾部】（表尾）入栈出栈
 *           → 入栈容易（尾插），出栈要找到倒数第二个结点，
 *             单链表只能从头遍历，出栈变成 O(n)，非常糟糕。×
 *
 *   选项 B：在链表【头部】（表头）入栈出栈
 *           → 入栈就是"头插"，出栈就是"删第一个结点"，
 *             两者都只需要改头指针，O(1)，完美。√
 *
 * 所以结论：**链栈用单链表实现，栈顶放在链表头部（表头）**。
 * 这也顺便回答了一个 408 常见判断题：
 *   "链栈的入栈、出栈操作都在表头进行" —— 对。
 *
 * 【画个图，务必看懂（不带头结点的情况）】
 *
 *   栈：栈底 10 → 20 → 30 栈顶
 *   链表：
 *
 *        top
 *         ↓
 *      +----+----+    +----+----+    +----+------+
 *      | 30 |  *-+--> | 20 |  *-+--> | 10 | NULL |
 *      +----+----+    +----+----+    +----+------+
 *       栈顶            中间           栈底
 *
 *   注意方向：top 指向栈顶 30，30->next 指向 20，
 *   20->next 指向栈底 10，10->next 是 NULL。
 *   也就是说：**链表头是栈顶，链表尾是栈底**。
 *   遍历链表得到的顺序是"栈顶→栈底"，正好和出栈顺序一致。
 *
 * 【入栈（Push）的指针变化】
 *
 *   原链表：top -> [30] -> [20] -> [10] -> NULL
 *   要 Push(40)：
 *     ① malloc 新结点 s，s->data = 40
 *     ② s->next = top      （新结点先接上原来的栈顶）
 *     ③ top = s            （top 改指向新结点）
 *
 *   结果：   top -> [40] -> [30] -> [20] -> [10] -> NULL
 *
 *   这三步的顺序绝对不能颠倒！
 *   如果先写 top = s，那原来的栈顶 [30] 就丢了（没有任何指针指向它），
 *   内存泄漏，栈也断了。必须先让 s 接上旧栈顶，再改 top。
 *   （这跟单链表"头插法建表"是同一个套路。）
 *
 * 【出栈（Pop）的指针变化】
 *
 *   原链表：top -> [40] -> [30] -> [20] -> NULL
 *   要 Pop()：
 *     ① 判空：top == NULL 就不能弹
 *     ② p = top             （p 记住要删的栈顶）
 *     ③ *x = p->data        （把值带出去）
 *     ④ top = p->next       （top 跨过 p，指向新的栈顶）
 *     ⑤ free(p); p = NULL   （释放旧栈顶，置空防野指针）
 *
 *   结果：   top -> [30] -> [20] -> NULL，弹出了 40。
 *
 * 【要不要头结点？这是个 408 爱考的点】
 *
 *   不带头结点：
 *     - 空栈条件 top == NULL
 *     - 入栈出栈都要处理"栈空时 top 是 NULL"这个边界
 *     - 代码稍短，但边界处理容易出 bug
 *
 *   带头结点：
 *     - 头结点不存数据，只是个"占位的哨兵"
 *     - 空栈条件 top->next == NULL（头结点永远存在，top 永不为 NULL）
 *     - 入栈出栈永远操作 top->next，不用判断 top 是不是 NULL
 *     - 逻辑更统一，工程上更常用
 *
 *   本文件【两种都实现】并对比，你可以清楚看到差别。
 *   408 答题时两种都算对，但建议写带头结点的版本，不容易错。
 *
 * 【和顺序栈的对比，选择题常考】
 *
 *   +--------------+------------------+------------------+
 *   |    对比项    |      顺序栈      |       链栈       |
 *   +--------------+------------------+------------------+
 *   |  存储方式    |  连续数组        |  离散结点        |
 *   |  栈满        |  会满（上溢）    |  不会满（除非内存耗尽）|
 *   |  入栈时间    |  O(1)            |  O(1)            |
 *   |  出栈时间    |  O(1)            |  O(1)            |
 *   |  空间开销    |  可能浪费/不够   |  每结点多一个指针域 |
 *   |  随机访问    |  不支持（只能访问栈顶）| 不支持     |
 *   +--------------+------------------+------------------+
 *
 * 【编译运行】
 *   C:/msys64/ucrt64/bin/gcc.exe -std=c99 -Wall -Wextra 03_linkstack.c -o 03_linkstack.exe
 *   ./03_linkstack.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

/* ============================================================
 * 一、不带头结点的链栈
 * ============================================================ */

/*
 * LNode —— 链栈的结点
 *
 * 和单链表的结点一模一样：一个数据域 + 一个指针域。
 * 为什么能用完全相同的结构？因为链栈本来就是"操作受限的单链表"，
 * 底层的存储结构没有任何区别，区别只在于"你允许在哪些位置操作"。
 * 这就是"栈是操作受限的线性表"这句话在代码层面的体现。
 */
typedef struct LNode {
    int data;               /* 数据域：装栈里的元素 */
    struct LNode *next;     /* 指针域：指向下一个结点（更靠近栈底的那个） */
} LNode;

/*
 * 不带头结点的链栈，我们直接用 LNode *top 表示"栈顶指针"：
 *   top == NULL          → 空栈
 *   top != NULL          → top 指向栈顶结点
 * 不需要额外的结构体包一层，因为栈只需要记住"栈顶在哪"。
 */

/*
 * InitStackNoHead —— 初始化不带头结点的链栈
 * 参数：LNode **top —— 二级指针！
 *
 * 【为什么是二级指针？】
 * 因为我们要修改调用者的 top 指针本身（把它设成 NULL）。
 * 如果参数写 LNode *top，函数里 top = NULL 只改了副本，
 * 调用者的 top 不受影响。传 LNode **top，函数里写 *top = NULL，
 * 才是真正把外面那个指针置空。
 *
 * 这和单链表"初始化要把头指针置空"是同一个道理。
 */
void InitStackNoHead(LNode **top)
{
    *top = NULL;            /* 空栈的标志 */
}

/*
 * StackEmptyNoHead —— 判空
 * 参数：LNode *top（只读，传一级指针足够）
 * 返回：1 空，0 非空
 */
int StackEmptyNoHead(LNode *top)
{
    return (top == NULL) ? 1 : 0;
}

/*
 * PushNoHead —— 不带头结点链栈的入栈（头插法）
 *
 * 参数：LNode **top —— 要改 top，所以传二级指针
 *       int x —— 入栈元素
 * 返回：1 成功，0 失败（malloc 失败）
 *
 * 【步骤】
 *   ① malloc 新结点 s，检查 NULL
 *   ② s->data = x
 *   ③ s->next = *top        ← 新结点接上原栈顶
 *   ④ *top = s              ← 栈顶指针改为新结点
 *
 * 注意 ③ 和 ④ 的先后：必须先接后改，顺序反了就丢链。
 */
int PushNoHead(LNode **top, int x)
{
    /* ① 申请新结点 */
    LNode *s = (LNode *)malloc(sizeof(LNode));
    if (s == NULL) {
        printf("    [入栈失败] 内存分配失败\n");
        return 0;
    }

    /* ② 装数据 */
    s->data = x;

    /* ③ 新结点的 next 指向【原来的栈顶】 */
    s->next = *top;

    /* ④ 栈顶指针改为指向新结点 */
    *top = s;

    return 1;
}

/*
 * PopNoHead —— 不带头结点链栈的出栈
 *
 * 参数：LNode **top —— 要改 top
 *       int *x —— 带回弹出的值
 * 返回：1 成功，0 失败（空栈）
 *
 * 【步骤】
 *   ① 判空：*top == NULL 就失败
 *   ② p = *top           （p 记住原栈顶，待会儿要 free）
 *   ③ *x = p->data
 *   ④ *top = p->next     （栈顶下移）
 *   ⑤ free(p); p = NULL
 *
 * 【关键】必须先保存 p 再改 *top。因为 *top = p->next 之后，
 * 就没有变量指向原栈顶了——好在 p 还指着它，才能 free。
 * 如果写成 free(*top); *top = (*top)->next; 就完蛋了：
 * free 之后再读 (*top)->next 是"访问已释放内存"（use-after-free），
 * 行为未定义，可能崩溃也可能读到垃圾。这是新手最常犯的错之一。
 */
int PopNoHead(LNode **top, int *x)
{
    /* ① 判空 */
    if (*top == NULL) {
        printf("    [出栈失败] 链栈为空（下溢）\n");
        return 0;
    }

    /* ② p 指向要删的栈顶 */
    LNode *p = *top;

    /* ③ 取值 */
    *x = p->data;

    /* ④ 栈顶指针下移，跨过 p */
    *top = p->next;

    /* ⑤ 释放 p，并置空 */
    free(p);
    p = NULL;

    return 1;
}

/*
 * GetTopNoHead —— 取栈顶值（不删）
 */
int GetTopNoHead(LNode *top, int *x)
{
    if (top == NULL) {
        return 0;
    }
    *x = top->data;
    return 1;
}

/*
 * LengthNoHead —— 求链栈长度
 * 必须从头（栈顶）遍历到尾（栈底），O(n)。
 * 这是链栈不及顺序栈的地方（顺序栈 length 是 O(1)）。
 */
int LengthNoHead(LNode *top)
{
    int len = 0;
    for (LNode *p = top; p != NULL; p = p->next) {
        len++;
    }
    return len;
}

/*
 * PrintStackNoHead —— 从栈顶往栈底打印
 */
void PrintStackNoHead(LNode *top, const char *name)
{
    printf("  %s (共 %d 个, 栈顶在左): ", name, LengthNoHead(top));
    if (top == NULL) {
        printf("(空栈)\n");
        return;
    }
    for (LNode *p = top; p != NULL; p = p->next) {
        printf("%d", p->data);
        if (p->next != NULL) {
            printf(" -> ");
        }
    }
    printf("  [最左是栈顶，最右是栈底]\n");
}

/*
 * DestroyNoHead —— 销毁整个链栈，释放所有结点
 */
void DestroyNoHead(LNode **top)
{
    LNode *p = *top;
    while (p != NULL) {
        LNode *next = p->next;  /* 先存 next，防止 free 后读不到 */
        free(p);
        p = next;
    }
    *top = NULL;
}

/* ============================================================
 * 二、带头结点的链栈
 * ============================================================ */

/*
 * 【带头结点是什么意思？】
 * 在栈顶前面加一个"假的"结点，它不装数据，只负责"永远存在"。
 * 栈顶元素永远是 head->next。
 *
 *   head（头结点，data 无效）
 *     ↓
 *   +----+----+    +----+----+    +----+------+
 *   |  X |  *-+--> | 30 |  *-+--> | 20 | NULL |
 *   +----+----+    +----+----+    +----+------+
 *                    ↑栈顶           ↑栈底
 *
 * 【好处】
 *   空栈时是 head -> NULL，head 本身不为 NULL。
 *   所以入栈出栈永远操作 head->next，不用写 if (top == NULL) 的特判，
 *   代码更统一，边界更少，出 bug 概率更低。
 *
 * 【代价】
 *   多花一个结点的内存（几乎可忽略）。
 */
typedef struct HeadStack {
    LNode *head;            /* 永远指向头结点（哨兵），不会为 NULL */
} HeadStack;

/*
 * InitHeadStack —— 建立头结点
 * 返回 1 成功，0 失败
 */
int InitHeadStack(HeadStack *S)
{
    S->head = (LNode *)malloc(sizeof(LNode));
    if (S->head == NULL) {
        printf("    [初始化失败] 无法创建头结点\n");
        return 0;
    }
    S->head->data = 0;      /* 头结点数据域无效，写 0 占个位 */
    S->head->next = NULL;   /* 空栈 */
    return 1;
}

/*
 * StackEmptyHead —— 判空
 * 注意：判的是 head->next == NULL，不是 head == NULL。
 * 头结点永远存在，所以 head 永远不为 NULL，拿 head 判空是错的。
 */
int StackEmptyHead(HeadStack S)
{
    return (S.head->next == NULL) ? 1 : 0;
}

/*
 * PushHead —— 入栈（头插到 head 之后）
 *
 * 步骤：
 *   ① malloc s，s->data = x
 *   ② s->next = S->head->next   （接上原栈顶）
 *   ③ S->head->next = s          （头结点改指向 s）
 *
 * 对比不带头结点的版本，你会发现代码几乎一样，
 * 只是把 *top 换成了 S.head->next，永远不用判 *top 是不是 NULL。
 */
int PushHead(HeadStack *S, int x)
{
    LNode *s = (LNode *)malloc(sizeof(LNode));
    if (s == NULL) {
        printf("    [入栈失败] 内存分配失败\n");
        return 0;
    }
    s->data = x;
    s->next = S->head->next;
    S->head->next = s;
    return 1;
}

/*
 * PopHead —— 出栈（删 head->next）
 *
 * 步骤：
 *   ① 判空：head->next == NULL 则失败
 *   ② p = head->next
 *   ③ *x = p->data
 *   ④ head->next = p->next
 *   ⑤ free(p); p = NULL
 */
int PopHead(HeadStack *S, int *x)
{
    if (S->head->next == NULL) {
        printf("    [出栈失败] 链栈为空（下溢）\n");
        return 0;
    }

    LNode *p = S->head->next;   /* 要删的栈顶 */
    *x = p->data;
    S->head->next = p->next;    /* 头结点跨过 p */
    free(p);
    p = NULL;
    return 1;
}

/*
 * GetTopHead —— 取栈顶
 */
int GetTopHead(HeadStack S, int *x)
{
    if (S.head->next == NULL) {
        return 0;
    }
    *x = S.head->next->data;
    return 1;
}

/*
 * LengthHead —— 求长度
 * 从 head->next 开始数，不数头结点。
 */
int LengthHead(HeadStack S)
{
    int len = 0;
    for (LNode *p = S.head->next; p != NULL; p = p->next) {
        len++;
    }
    return len;
}

/*
 * PrintStackHead —— 打印
 */
void PrintStackHead(HeadStack S, const char *name)
{
    printf("  %s (共 %d 个, 栈顶在左): ", name, LengthHead(S));
    if (S.head->next == NULL) {
        printf("(空栈)\n");
        return;
    }
    printf("[head] -> ");
    for (LNode *p = S.head->next; p != NULL; p = p->next) {
        printf("%d", p->data);
        if (p->next != NULL) {
            printf(" -> ");
        }
    }
    printf("  [head 后第一个是栈顶]\n");
}

/*
 * DestroyHead —— 销毁（头结点也要释放）
 */
void DestroyHead(HeadStack *S)
{
    LNode *p = S->head;
    while (p != NULL) {
        LNode *next = p->next;
        free(p);
        p = next;
    }
    S->head = NULL;
}

/* ============================================================
 * 三、测试主函数
 * ============================================================ */
int main(void)
{
    int x;

    printf("============================================================\n");
    printf("  03 链栈演示：不带头结点 与 带头结点 两种写法\n");
    printf("============================================================\n\n");

    /* ==========================================================
     * 第一部分：不带头结点的链栈
     * ========================================================== */
    printf("【第一部分】不带头结点的链栈\n\n");

    LNode *top;
    InitStackNoHead(&top);
    printf("  初始化后 top = %s, StackEmpty = %d\n\n",
           top == NULL ? "NULL" : "非NULL", StackEmptyNoHead(top));

    printf("  入栈 10 20 30（每次都是头插，所以 30 最后成为栈顶）\n");
    PushNoHead(&top, 10);
    PrintStackNoHead(top, "push10后");
    PushNoHead(&top, 20);
    PrintStackNoHead(top, "push20后");
    PushNoHead(&top, 30);
    PrintStackNoHead(top, "push30后");
    printf("\n");

    printf("  取栈顶（不删）: ");
    if (GetTopNoHead(top, &x)) {
        printf("%d，长度仍是 %d\n\n", x, LengthNoHead(top));
    }

    printf("  出栈两次：\n");
    if (PopNoHead(&top, &x)) {
        printf("    弹出 %d\n", x);
        PrintStackNoHead(top, "出栈后");
    }
    if (PopNoHead(&top, &x)) {
        printf("    弹出 %d\n", x);
        PrintStackNoHead(top, "出栈后");
    }
    printf("\n");

    printf("  出栈到空，再弹一次制造下溢：\n");
    while (!StackEmptyNoHead(top)) {
        PopNoHead(&top, &x);
        printf("    弹出 %d\n", x);
    }
    PopNoHead(&top, &x);
    printf("\n");

    DestroyNoHead(&top);
    printf("  已销毁，top = %s\n\n", top == NULL ? "NULL" : "非NULL");

    /* ==========================================================
     * 第二部分：带头结点的链栈
     * ========================================================== */
    printf("【第二部分】带头结点的链栈\n\n");

    HeadStack HS;
    if (!InitHeadStack(&HS)) {
        return 1;
    }
    printf("  初始化后 StackEmpty = %d, 注意 head 是非 NULL 的头结点\n", StackEmptyHead(HS));
    PrintStackHead(HS, "HS");
    printf("\n");

    printf("  入栈 1 2 3 4 5：\n");
    for (int i = 1; i <= 5; i++) {
        PushHead(&HS, i);
    }
    PrintStackHead(HS, "HS");
    printf("  长度 = %d, 栈顶 = ", LengthHead(HS));
    if (GetTopHead(HS, &x)) {
        printf("%d\n\n", x);
    }

    printf("  出栈：");
    while (!StackEmptyHead(HS)) {
        PopHead(&HS, &x);
        printf("%d ", x);
    }
    printf("（倒序输出，LIFO 正确）\n\n");

    printf("  空栈再弹：\n");
    PopHead(&HS, &x);

    DestroyHead(&HS);
    printf("\n  带头结点的链栈已销毁。\n");

    printf("\n============================================================\n");
    printf("  演示结束\n");
    printf("============================================================\n");
    return 0;
}
