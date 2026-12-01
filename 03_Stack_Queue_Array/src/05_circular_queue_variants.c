/*
 * ============================================================
 * 05_circular_queue_variants.c —— 循环队列的另外两种判空判满方案
 * ============================================================
 *
 * 04 文件讲了"牺牲一个单元法"：数组有 MAXSIZE 格，却只能存 MAXSIZE-1 个，
 * 白白浪费一格。408 选择题经常问："还有没有不浪费格子的办法？"
 * 答案是有的，常见两种：
 *
 *   方案二：加一个 size 变量，记录当前元素个数
 *   方案三：加一个 tag 标记，记录最近一次操作是"入队"还是"出队"
 *
 * 本文件把两种都实现一遍，并和 04 的方案一放在一起对比。
 *
 * ------------------------------------------------------------
 * 方案二：设 size 变量
 * ------------------------------------------------------------
 *
 * 在结构体里多放一个 int size，每次入队 size++，出队 size--。
 * 于是：
 *   队空条件： size == 0
 *   队满条件： size == MAXSIZE
 *
 * 为什么这样就解决问题了？因为 size 是"独立的第三方证词"。
 * front 和 rear 相等时，看 size 就知道到底是空还是满：
 *   size == 0   → 空
 *   size == MAXSIZE → 满
 * 两者根本不会混淆。而且数组的 MAXSIZE 格全都能用，一格不浪费。
 *
 * 【代价】多一个 int 变量（4 字节），以及每次入队出队都要维护它。
 *
 * 【408 可能这样问】
 *   "循环队列用 size 计数法，front 指向队头，rear 指向队尾后一位，
 *    MAXSIZE=10，某时刻 front=3, rear=3, size=0，问队列状态？"
 *   答：size==0，队空。
 *
 * ------------------------------------------------------------
 * 方案三：设 tag 标记
 * ------------------------------------------------------------
 *
 * 核心洞察：front == rear 之所以分不清空和满，
 * 是因为我们不知道"上一次操作"是什么。
 *
 *   - 如果上一次是【出队】，说明刚刚把最后一个元素拿走了，
 *     或者根本没入过队 → 现在 front == rear 一定是【空】。
 *   - 如果上一次是【入队】，说明刚刚把队列塞满了，
 *     rear 追上了 front → 现在 front == rear 一定是【满】。
 *
 * 所以加一个 tag：
 *   tag = 0 表示"最近一次操作是出队"
 *   tag = 1 表示"最近一次操作是入队"
 *
 * 判空条件： front == rear && tag == 0
 * 判满条件： front == rear && tag == 1
 *
 * 【入队时】 tag 置 1；【出队时】 tag 置 0。
 *
 * 【初始状态】 front = rear = 0，tag = 0（可以理解为"刚初始化，
 *              等价于刚出队完"，此时是空）。
 *
 * 【为什么 tag 只在这两个条件里用？】
 * 因为当 front != rear 时，队列一定既不满也不空，
 * 直接看 front/rear 就知道了，tag 无关紧要。
 *
 * 【408 可能这样问】
 *   "循环队列用 tag 法，front=rear=5，tag=1，问状态？"
 *   答：tag=1 表示上一次是入队，rear 追上 front，队满。
 *
 * ------------------------------------------------------------
 * 三方案对比表（建议背）
 * ------------------------------------------------------------
 *
 *  +----------+-------------------+-------------------+-------------------+
 *  |  方案    |  队空条件         |  队满条件         |  可存元素数       |
 *  +----------+-------------------+-------------------+-------------------+
 *  | 牺牲单元 |  front == rear    | (rear+1)%M==front |  MAXSIZE - 1      |
 *  | size计数 |  size == 0        |  size == MAXSIZE  |  MAXSIZE          |
 *  | tag标记  | front==rear&&tag==0| front==rear&&tag==1| MAXSIZE         |
 *  +----------+-------------------+-------------------+-------------------+
 *
 * 其中 M 就是 MAXSIZE。
 *
 * 【一个常见的判断题】
 *   "循环队列一定会浪费一个存储单元。" —— 错。
 *   只有"牺牲一个单元法"才浪费，size 法和 tag 法都不浪费。
 *
 * 【编译运行】
 *   C:/msys64/ucrt64/bin/gcc.exe -std=c99 -Wall -Wextra 05_circular_queue_variants.c -o 05_circular_queue_variants.exe
 *   ./05_circular_queue_variants.exe
 * ============================================================
 */

#include <stdio.h>

#define MAXSIZE 6

/* ============================================================
 * 第一部分：size 计数法
 * ============================================================ */

typedef struct {
    int data[MAXSIZE];
    int front;      /* 队头下标 */
    int rear;       /* 队尾下一个位置的下标 */
    int size;       /* 当前元素个数，范围 0 ~ MAXSIZE */
} SizeQueue;

/*
 * InitSizeQueue —— 初始化
 * front = rear = 0，size = 0（空）
 */
void InitSizeQueue(SizeQueue *Q)
{
    Q->front = 0;
    Q->rear = 0;
    Q->size = 0;
}

/*
 * SizeQueueEmpty —— 判空：size == 0
 * 完全不需要看 front 和 rear，只看 size，逻辑最简单。
 */
int SizeQueueEmpty(SizeQueue Q)
{
    return (Q.size == 0) ? 1 : 0;
}

/*
 * SizeQueueFull —— 判满：size == MAXSIZE
 * 注意这里是 == MAXSIZE，不是 MAXSIZE-1。
 * 因为 size 法不牺牲格子，MAXSIZE 个格子能装 MAXSIZE 个元素。
 */
int SizeQueueFull(SizeQueue Q)
{
    return (Q.size == MAXSIZE) ? 1 : 0;
}

/*
 * EnQueueSize —— 入队
 * 步骤：
 *   ① 判满（size == MAXSIZE）
 *   ② data[rear] = x
 *   ③ rear = (rear+1) % MAXSIZE
 *   ④ size++
 *
 * 和 04 的入队比，只多了一步 size++。
 */
int EnQueueSize(SizeQueue *Q, int x)
{
    if (Q->size == MAXSIZE) {
        printf("    [size法入队失败] 队满（%d 个已满）\n", MAXSIZE);
        return 0;
    }

    Q->data[Q->rear] = x;
    Q->rear = (Q->rear + 1) % MAXSIZE;
    Q->size++;

    return 1;
}

/*
 * DeQueueSize —— 出队
 * 步骤：
 *   ① 判空（size == 0）
 *   ② *x = data[front]
 *   ③ front = (front+1) % MAXSIZE
 *   ④ size--
 */
int DeQueueSize(SizeQueue *Q, int *x)
{
    if (Q->size == 0) {
        printf("    [size法出队失败] 队空\n");
        return 0;
    }

    *x = Q->data[Q->front];
    Q->front = (Q->front + 1) % MAXSIZE;
    Q->size--;

    return 1;
}

/*
 * PrintSizeQueue —— 打印整个队列 + 底层数组
 */
void PrintSizeQueue(SizeQueue Q, const char *name)
{
    printf("  %s (front=%d, rear=%d, size=%d): ", name, Q.front, Q.rear, Q.size);
    if (Q.size == 0) {
        printf("(空)\n");
    } else {
        printf("队头[ ");
        int i = Q.front;
        for (int k = 0; k < Q.size; k++) {
            printf("%d ", Q.data[i]);
            i = (i + 1) % MAXSIZE;
        }
        printf("]队尾\n");
    }

    printf("    底层数组: ");
    for (int i = 0; i < MAXSIZE; i++) {
        printf("[%2d] ", Q.data[i]);
    }
    printf("\n");
}

/* ============================================================
 * 第二部分：tag 标记法
 * ============================================================ */

typedef struct {
    int data[MAXSIZE];
    int front;      /* 队头下标 */
    int rear;       /* 队尾下一个位置的下标 */
    int tag;        /* 0: 最近一次是出队操作; 1: 最近一次是入队操作 */
} TagQueue;

/*
 * InitTagQueue —— 初始化
 * tag 置 0，等价于"刚出队完/刚初始化"，配合 front==rear 表示空。
 */
void InitTagQueue(TagQueue *Q)
{
    Q->front = 0;
    Q->rear = 0;
    Q->tag = 0;
}

/*
 * TagQueueEmpty —— 判空：front == rear && tag == 0
 *
 * 读法：两个指针相遇了，而且最近一次是出队 → 是空的。
 */
int TagQueueEmpty(TagQueue Q)
{
    return (Q.front == Q.rear && Q.tag == 0) ? 1 : 0;
}

/*
 * TagQueueFull —— 判满：front == rear && tag == 1
 *
 * 读法：两个指针相遇了，而且最近一次是入队 → 是满的。
 */
int TagQueueFull(TagQueue Q)
{
    return (Q.front == Q.rear && Q.tag == 1) ? 1 : 0;
}

/*
 * EnQueueTag —— 入队
 * 步骤：
 *   ① 判满
 *   ② data[rear] = x
 *   ③ rear = (rear+1) % MAXSIZE
 *   ④ tag = 1     ← 关键！标记这次是入队
 */
int EnQueueTag(TagQueue *Q, int x)
{
    /* 判满：指针相遇且上次是入队 */
    if (Q->front == Q->rear && Q->tag == 1) {
        printf("    [tag法入队失败] 队满\n");
        return 0;
    }

    Q->data[Q->rear] = x;
    Q->rear = (Q->rear + 1) % MAXSIZE;
    Q->tag = 1;             /* 记录：最近一次操作是入队 */

    return 1;
}

/*
 * DeQueueTag —— 出队
 * 步骤：
 *   ① 判空
 *   ② *x = data[front]
 *   ③ front = (front+1) % MAXSIZE
 *   ④ tag = 0     ← 关键！标记这次是出队
 */
int DeQueueTag(TagQueue *Q, int *x)
{
    /* 判空：指针相遇且上次是出队 */
    if (Q->front == Q->rear && Q->tag == 0) {
        printf("    [tag法出队失败] 队空\n");
        return 0;
    }

    *x = Q->data[Q->front];
    Q->front = (Q->front + 1) % MAXSIZE;
    Q->tag = 0;             /* 记录：最近一次操作是出队 */

    return 1;
}

/*
 * TagQueueLength —— 求长度
 *
 * tag 法没有 size 变量，只能靠 front/rear 推：
 *   一般情况： (rear - front + MAXSIZE) % MAXSIZE
 *   但当 front == rear 时，这个公式恒为 0，
 *   而实际可能"满"（tag == 1），此时长度应该是 MAXSIZE。
 *
 * 所以：
 *   if (front == rear)  长度 = tag ? MAXSIZE : 0;
 *   else                长度 = (rear - front + MAXSIZE) % MAXSIZE;
 */
int TagQueueLength(TagQueue Q)
{
    if (Q.front == Q.rear) {
        return Q.tag ? MAXSIZE : 0;
    }
    return (Q.rear - Q.front + MAXSIZE) % MAXSIZE;
}

void PrintTagQueue(TagQueue Q, const char *name)
{
    printf("  %s (front=%d, rear=%d, tag=%d, 长度=%d): ",
           name, Q.front, Q.rear, Q.tag, TagQueueLength(Q));
    if (TagQueueLength(Q) == 0) {
        printf("(空)\n");
        return;
    }
    printf("队头[ ");
    int i = Q.front;
    int len = TagQueueLength(Q);
    for (int k = 0; k < len; k++) {
        printf("%d ", Q.data[i]);
        i = (i + 1) % MAXSIZE;
    }
    printf("]队尾\n");
}

/* ============================================================
 * 三、测试主函数
 * ============================================================ */
int main(void)
{
    int x;

    printf("============================================================\n");
    printf("  05 循环队列的 size 法与 tag 法（MAXSIZE = %d）\n", MAXSIZE);
    printf("  对比：04 的牺牲单元法最多存 %d 个，本文件两种都能存 %d 个\n",
           MAXSIZE - 1, MAXSIZE);
    printf("============================================================\n\n");

    /* ==========================================================
     * size 法演示
     * ========================================================== */
    printf("【一】size 计数法\n\n");

    SizeQueue SQ;
    InitSizeQueue(&SQ);
    PrintSizeQueue(SQ, "SQ");
    printf("  空? = %d, 满? = %d\n\n", SizeQueueEmpty(SQ), SizeQueueFull(SQ));

    printf("  连续入队 1 2 3 4 5 6（这是 6 个！牺牲单元法只能存 5 个，size 法能存 6 个）\n");
    for (int i = 1; i <= MAXSIZE; i++) {
        EnQueueSize(&SQ, i);
        printf("    入队 %d 后 size=%d, front=%d, rear=%d, 满?=%d\n",
               i, SQ.size, SQ.front, SQ.rear, SizeQueueFull(SQ));
    }
    PrintSizeQueue(SQ, "SQ");
    printf("  再入队 7（应满）：\n");
    EnQueueSize(&SQ, 7);
    printf("\n");

    printf("  出队 3 个：");
    for (int i = 0; i < 3; i++) {
        if (DeQueueSize(&SQ, &x)) {
            printf("%d ", x);
        }
    }
    printf("\n");
    PrintSizeQueue(SQ, "SQ");
    printf("\n  再入队 3 个（7 8 9），正好占满绕回来的空位：\n");
    for (int i = 7; i <= 9; i++) {
        EnQueueSize(&SQ, i);
    }
    PrintSizeQueue(SQ, "SQ");
    printf("\n");

    printf("  全部出队：");
    while (!SizeQueueEmpty(SQ)) {
        DeQueueSize(&SQ, &x);
        printf("%d ", x);
    }
    printf("\n  空队再出队：\n");
    DeQueueSize(&SQ, &x);
    printf("\n");

    /* ==========================================================
     * tag 法演示
     * ========================================================== */
    printf("【二】tag 标记法\n\n");

    TagQueue TQ;
    InitTagQueue(&TQ);
    PrintTagQueue(TQ, "TQ");
    printf("  空? = %d, 满? = %d（front==rear 但 tag==0，所以是空）\n\n",
           TagQueueEmpty(TQ), TagQueueFull(TQ));

    printf("  入队 1~%d，填满：\n", MAXSIZE);
    for (int i = 1; i <= MAXSIZE; i++) {
        EnQueueTag(&TQ, i);
        printf("    入队 %d 后 front=%d rear=%d tag=%d 满?=%d\n",
               i, TQ.front, TQ.rear, TQ.tag, TagQueueFull(TQ));
    }
    PrintTagQueue(TQ, "TQ");
    printf("    → 注意 front 和 rear 都等于 0（相遇），但 tag==1，判满！\n");
    printf("    再入队 99：\n");
    EnQueueTag(&TQ, 99);
    printf("\n");

    printf("  出队 2 个：");
    for (int i = 0; i < 2; i++) {
        if (DeQueueTag(&TQ, &x)) {
            printf("%d ", x);
        }
    }
    printf("\n");
    PrintTagQueue(TQ, "TQ");
    printf("    → 出队后 tag 变成 0，此时 front != rear，既不满也不空\n\n");

    printf("  再入队 2 个（77 88）：\n");
    EnQueueTag(&TQ, 77);
    EnQueueTag(&TQ, 88);
    PrintTagQueue(TQ, "TQ");
    printf("    → 又绕回来了，front==rear==2, tag==1，再次判满\n\n");

    printf("  全部出队：");
    while (!TagQueueEmpty(TQ)) {
        DeQueueTag(&TQ, &x);
        printf("%d ", x);
    }
    printf("\n");
    PrintTagQueue(TQ, "TQ");
    printf("    → 全空时 front==rear==2, tag==0，判空正确\n\n");

    printf("  空队再出队：\n");
    DeQueueTag(&TQ, &x);

    printf("\n============================================================\n");
    printf("  演示结束：可以看到 size 法和 tag 法都让 %d 个格子全部可用\n", MAXSIZE);
    printf("============================================================\n");
    return 0;
}
