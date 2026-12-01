/*
 * ============================================================
 * 06_linkqueue.c —— 链队列（用单链表实现队列）
 * ============================================================
 *
 * 【链队列是什么？】
 * 就是用一个带头结点的单链表实现队列。
 * 队头在链表头部，队尾在链表尾部。
 *
 *   入队 = 在链表尾部插入一个新结点（尾插）
 *   出队 = 删除链表头部的第一个数据结点
 *
 * 【为什么不把队头队尾反过来（队头在尾部）？】
 * 因为出队要删除队头元素。如果队头在链表尾部，
 * 删最后一个结点必须找到它的前驱，而单链表只能从头遍历，O(n)。
 * 反过来，队头在头部，删第一个结点只要改 front->next，O(1)。
 * 而队尾在尾部，尾插时需要"直接找到尾部"，
 * 所以我们用 rear 指针【始终指向尾结点】，也能 O(1)。
 *
 * 两个操作都 O(1)，这才是一个好的链队列设计。
 *
 * ------------------------------------------------------------
 * 结构长什么样？（带头结点）
 * ------------------------------------------------------------
 *
 * 我们用一个结构体把 front 和 rear 两个指针装在一起：
 *
 *   typedef struct {
 *       LNode *front;   // 队头指针，指向【头结点】
 *       LNode *rear;    // 队尾指针，指向【最后一个数据结点】
 *   } LinkQueue;
 *
 * 注意两个极易混淆的点：
 *   ① front 指向的是【头结点】，不是第一个数据结点！
 *      第一个数据结点是 front->next。
 *   ② 空队列时 front 和 rear 都指向头结点，即 front == rear。
 *
 * 【空队列的样子】
 *
 *      front
 *      rear
 *       ↓
 *     +----+------+
 *     |  X | NULL |     ← 这是头结点（data 无效）
 *     +----+------+
 *
 *   front == rear == 头结点，头结点的 next 是 NULL。
 *
 * 【有元素的队列，比如存了 A B C】
 *
 *      front                rear
 *       ↓                    ↓
 *     +----+----+   +----+----+   +----+----+   +----+------+
 *     |  X |  *-+-> |  A |  *-+-> |  B |  *-+-> |  C | NULL |
 *     +----+----+   +----+----+   +----+----+   +----+------+
 *      头结点        第1个数据     第2个数据     第3个数据
 *                    ↑队头元素
 *
 *   front 永远指向头结点，队头元素是 front->next（这里是 A）。
 *   rear 指向最后一个数据结点（这里是 C）。
 *
 * ------------------------------------------------------------
 * 入队（EnQueue）—— 尾插
 * ------------------------------------------------------------
 *
 *   要在 C 后面插入 D：
 *     ① malloc 新结点 s，s->data = D，s->next = NULL
 *     ② rear->next = s      （让原队尾的 next 指向新结点）
 *     ③ rear = s            （rear 改为指向新队尾）
 *
 *   结果：
 *     ... -> [C] -> [D] -> NULL
 *                    ↑
 *                   rear
 *
 *   【特殊情况】空队列入队时，front == rear == 头结点，
 *   第 ② 步 rear->next = s 就是"头结点的 next 指向 s"，
 *   第 ③ 步 rear = s。完全不需要特判，这正是头结点的好处。
 *
 * ------------------------------------------------------------
 * 出队（DeQueue）—— 删 front->next
 * ------------------------------------------------------------
 *
 *   要删除队头元素 A：
 *     ① 判空：front == rear 就失败
 *     ② p = front->next     （p 指向要删的第一个数据结点 A）
 *     ③ *x = p->data
 *     ④ front->next = p->next  （头结点跨过 A）
 *     ⑤ free(p); p = NULL
 *
 *   【★ 最高频的坑：出队最后一个元素 ★】
 *
 *   假设队列里只有一个元素 A：
 *
 *      front
 *      rear
 *       ↓
 *     +----+----+   +----+------+
 *     |  X |  *-+-> |  A | NULL |
 *     +----+----+   +----+------+
 *      头结点        唯一的元素
 *
 *   执行出队：
 *     p = front->next = A
 *     front->next = p->next = NULL
 *     free(A)
 *
 *   如果没有额外处理，结果变成：
 *
 *      front
 *      rear   ← rear 还指着已经 free 掉的 A！野指针！
 *       ↓
 *     +----+------+
 *     |  X | NULL |
 *     +----+------+
 *
 *   rear 指向了一块已被释放的内存，之后再入队，
 *   执行 rear->next = s 就会写到已释放内存，程序崩溃或数据错乱。
 *
 *   【正确做法】出队时判断"删掉的是不是最后一个结点"：
 *     if (p == Q->rear) {        // 说明队列里原本只有一个元素
 *         Q->rear = Q->front;    // 把 rear 拉回头结点，恢复空队列状态
 *     }
 *
 *   为什么判断 p == rear 就表示"原本只有一个元素"？
 *   因为如果原来有多个元素，rear 指向的是最后一个，
 *   而 p 是第一个，两者不可能相等（除非只有一个）。
 *
 *   这条 if 是链队列代码里最容易被漏掉的一行，408 算法题里
 *   漏掉它直接扣分，务必背下来。
 *
 * ------------------------------------------------------------
 * 链队列 vs 循环队列
 * ------------------------------------------------------------
 *
 *  +--------------+------------------------+------------------------+
 *  |   对比项     |       循环队列         |        链队列          |
 *  +--------------+------------------------+------------------------+
 *  |  存储         |  连续数组（固定长度）  |  离散结点（动态）      |
 *  |  判满         |  需要（会满）          |  不需要（不会满）      |
 *  |  空间         |  预分配，可能浪费      |  按需分配，多一个指针域|
 *  |  适合场景     |  长度可预估            |  长度变化大            |
 *  +--------------+------------------------+------------------------+
 *
 * 【编译运行】
 *   C:/msys64/ucrt64/bin/gcc.exe -std=c99 -Wall -Wextra 06_linkqueue.c -o 06_linkqueue.exe
 *   ./06_linkqueue.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

/* ============================================================
 * 一、类型定义
 * ============================================================ */

/*
 * QNode —— 队列结点（和单链表结点完全一样）
 */
typedef struct QNode {
    int data;               /* 数据域 */
    struct QNode *next;     /* 指向下一个结点 */
} QNode;

/*
 * LinkQueue —— 链队列
 *
 * front —— 指向头结点（永远不变地指向那个哨兵）
 * rear  —— 指向最后一个数据结点
 *
 * 空队列时：front == rear == 头结点。
 */
typedef struct {
    QNode *front;
    QNode *rear;
} LinkQueue;

/* ============================================================
 * 二、基本操作
 * ============================================================ */

/*
 * InitQueue —— 初始化链队列：创建头结点
 *
 * 参数：LinkQueue *Q
 * 返回：1 成功，0 失败（malloc 失败）
 *
 * 步骤：
 *   ① malloc 头结点
 *   ② 头结点 next = NULL
 *   ③ Q->front = Q->rear = 头结点   （空队列，两者都指向头结点）
 */
int InitQueue(LinkQueue *Q)
{
    QNode *head = (QNode *)malloc(sizeof(QNode));
    if (head == NULL) {
        printf("    [初始化失败] 头结点分配失败\n");
        return 0;
    }
    head->data = 0;         /* 头结点数据域无效 */
    head->next = NULL;      /* 还没有数据结点 */

    Q->front = head;
    Q->rear = head;

    return 1;
}

/*
 * QueueEmpty —— 判空
 * 条件：front == rear
 * 含义：队头指针和队尾指针指向同一个结点（就是头结点），队列里没数据。
 */
int QueueEmpty(LinkQueue Q)
{
    return (Q.front == Q.rear) ? 1 : 0;
}

/*
 * EnQueue —— 入队（尾插）
 *
 * 参数：Q 链队列指针；x 入队元素
 * 返回：1 成功，0 失败（malloc 失败）
 *
 * 步骤：
 *   ① malloc 新结点 s，s->data = x，s->next = NULL
 *   ② Q->rear->next = s        （原队尾后面接上新结点）
 *   ③ Q->rear = s              （rear 改为指向新队尾）
 *
 * 【为什么不用判空？】
 * 因为空队列时 rear 指向头结点，第 ② 步就是 head->next = s，
 * 逻辑完全正确。头结点让"空队列入队"和"非空队列入队"走同一套代码。
 */
int EnQueue(LinkQueue *Q, int x)
{
    /* ① 新结点 */
    QNode *s = (QNode *)malloc(sizeof(QNode));
    if (s == NULL) {
        printf("    [入队失败] 内存分配失败\n");
        return 0;
    }
    s->data = x;
    s->next = NULL;         /* 新队尾后面什么都没有 */

    /* ② 原队尾的 next 指向新结点 */
    Q->rear->next = s;

    /* ③ rear 指向新队尾 */
    Q->rear = s;

    return 1;
}

/*
 * DeQueue —— 出队（删 front->next）
 *
 * 参数：Q 链队列指针；x 带回出队元素
 * 返回：1 成功，0 失败（队空）
 *
 * 步骤：
 *   ① 判空：front == rear 就失败
 *   ② p = front->next         （p 指向要删的第一个数据结点）
 *   ③ *x = p->data
 *   ④ front->next = p->next   （头结点跨过 p）
 *   ⑤ ★ 如果 p == rear，说明删的是最后一个元素，
 *        要把 rear 拉回头结点：rear = front
 *   ⑥ free(p); p = NULL
 *
 * 【第 ⑤ 步一定要放在 free 之前或之后都行？】
 * 其实只要在 free 之前【读了 p】就够了。
 * 因为判断 p == rear 是比较指针地址，free 之后 p 的值还在
 * （free 不会改 p 这个变量的值），技术上 free 之后再比较也行。
 * 但为了逻辑清晰、避免任何风险，我们放在 free 之前。
 */
int DeQueue(LinkQueue *Q, int *x)
{
    /* ① 判空 */
    if (Q->front == Q->rear) {
        printf("    [出队失败] 队列为空（下溢）\n");
        return 0;
    }

    /* ② p 指向队头数据结点 */
    QNode *p = Q->front->next;

    /* ③ 取值 */
    *x = p->data;

    /* ④ 头结点跨过 p */
    Q->front->next = p->next;

    /* ⑤ ★★ 关键：如果删的是最后一个结点，rear 必须拉回头结点 ★★ */
    if (p == Q->rear) {
        Q->rear = Q->front;
    }

    /* ⑥ 释放 */
    free(p);
    p = NULL;

    return 1;
}

/*
 * GetHead —— 读队头（不删）
 */
int GetHead(LinkQueue Q, int *x)
{
    if (Q.front == Q.rear) {
        return 0;
    }
    *x = Q.front->next->data;
    return 1;
}

/*
 * QueueLength —— 求长度
 * 从 front->next 开始遍历，O(n)。
 * 也可以额外维护一个 count 变量做到 O(1)，这里为了简单就不加了。
 */
int QueueLength(LinkQueue Q)
{
    int len = 0;
    for (QNode *p = Q.front->next; p != NULL; p = p->next) {
        len++;
    }
    return len;
}

/*
 * PrintQueue —— 打印队列
 * 从 front->next 开始，一路打到 NULL。
 * 顺便标出 front 和 rear 指向哪。
 */
void PrintQueue(LinkQueue Q, const char *name)
{
    printf("  %s (长度=%d): [head] -> ", name, QueueLength(Q));

    if (Q.front == Q.rear) {
        printf("NULL  (front==rear==head，空队列)\n");
        return;
    }

    for (QNode *p = Q.front->next; p != NULL; p = p->next) {
        printf("%d", p->data);
        if (p != Q.rear) {
            printf(" -> ");
        } else {
            printf(" <-队尾(rear)");
        }
    }
    printf("\n");
}

/*
 * DestroyQueue —— 销毁整个链队列（包括头结点）
 */
void DestroyQueue(LinkQueue *Q)
{
    QNode *p = Q->front;        /* 从头结点开始，头结点也要释放 */
    while (p != NULL) {
        QNode *next = p->next;
        free(p);
        p = next;
    }
    Q->front = NULL;
    Q->rear = NULL;
}

/* ============================================================
 * 三、测试主函数
 * ============================================================ */
int main(void)
{
    LinkQueue Q;
    int x;

    printf("============================================================\n");
    printf("  06 链队列（带头结点）演示\n");
    printf("  重点观察：出队最后一个元素时 rear 如何被拉回头结点\n");
    printf("============================================================\n\n");

    /* ---------- ① 初始化 ---------- */
    printf("【1】初始化\n");
    if (!InitQueue(&Q)) {
        return 1;
    }
    printf("  front == rear ? %s\n", (Q.front == Q.rear) ? "是（空队列）" : "否");
    printf("  QueueEmpty = %d, 长度 = %d\n", QueueEmpty(Q), QueueLength(Q));
    PrintQueue(Q, "Q");
    printf("\n");

    /* ---------- ② 入队 ---------- */
    printf("【2】入队 A B C D（用 10 20 30 40 代表）\n");
    int vals[] = {10, 20, 30, 40};
    for (int i = 0; i < 4; i++) {
        EnQueue(&Q, vals[i]);
        printf("    入队 %d -> 长度=%d, rear 指向 %d\n",
               vals[i], QueueLength(Q), Q.rear->data);
    }
    PrintQueue(Q, "Q");
    printf("\n");

    /* ---------- ③ 读队头 ---------- */
    printf("【3】读队头（不删）\n");
    if (GetHead(Q, &x)) {
        printf("  队头 = %d, 长度仍为 %d\n\n", x, QueueLength(Q));
    }

    /* ---------- ④ 正常出队 ---------- */
    printf("【4】出队两次\n");
    if (DeQueue(&Q, &x)) {
        printf("    出队 %d, 长度=%d, rear 仍指向 %d\n", x, QueueLength(Q), Q.rear->data);
    }
    if (DeQueue(&Q, &x)) {
        printf("    出队 %d, 长度=%d, rear 仍指向 %d\n", x, QueueLength(Q), Q.rear->data);
    }
    PrintQueue(Q, "Q");
    printf("\n");

    /* ---------- ⑤ ★重点：出队最后一个元素 ★ ---------- */
    printf("【5】★重点演示：出队到只剩最后一个元素，再出队★\n");
    printf("    当前长度 = %d\n", QueueLength(Q));
    while (QueueLength(Q) > 1) {
        DeQueue(&Q, &x);
        printf("    出队 %d, 剩 %d 个\n", x, QueueLength(Q));
    }
    printf("    现在只剩 1 个元素，看看 front 和 rear 的关系：\n");
    printf("      front 指向 head, rear 指向 %d, front == rear ? %s\n",
           Q.rear->data, (Q.front == Q.rear) ? "是" : "否（因为还有1个元素）");
    PrintQueue(Q, "Q");

    printf("    现在出队这最后一个元素：\n");
    if (DeQueue(&Q, &x)) {
        printf("      出队 %d 成功\n", x);
    }
    printf("      出队后 front == rear ? %s\n", (Q.front == Q.rear) ? "是（rear 已被拉回头结点，正确！）" : "否（有 BUG！）");
    printf("      QueueEmpty = %d, 长度 = %d\n", QueueEmpty(Q), QueueLength(Q));
    PrintQueue(Q, "Q");
    printf("    → 如果代码里漏了 'if (p == rear) rear = front;'，\n");
    printf("      此时 rear 会指向已释放的结点，下面入队就会崩溃。\n\n");

    /* ---------- ⑥ 空队再入队，验证 rear 正常 ---------- */
    printf("【6】空队列重新入队 100 200 300（验证 rear 已恢复正确）\n");
    EnQueue(&Q, 100);
    EnQueue(&Q, 200);
    EnQueue(&Q, 300);
    PrintQueue(Q, "Q");
    printf("\n");

    /* ---------- ⑦ 空队出队 ---------- */
    printf("【7】全部出队，然后空队再出队\n");
    printf("    出队顺序: ");
    while (!QueueEmpty(Q)) {
        DeQueue(&Q, &x);
        printf("%d ", x);
    }
    printf("\n");
    DeQueue(&Q, &x);

    /* ---------- ⑧ 销毁 ---------- */
    DestroyQueue(&Q);
    printf("\n  已销毁，front = %s, rear = %s\n",
           Q.front == NULL ? "NULL" : "非NULL",
           Q.rear == NULL ? "NULL" : "非NULL");

    printf("\n============================================================\n");
    printf("  演示结束\n");
    printf("============================================================\n");
    return 0;
}
