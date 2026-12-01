/*
 * ============================================================
 * 04_circular_queue.c —— 循环队列（牺牲一个单元法）
 * ============================================================
 *
 * 【先搞清楚：队列是什么？】
 *
 * 队列和栈正好相反：栈是"后进先出（LIFO）"，
 * 队列是"先进先出（FIFO，First In First Out）"。
 *
 * 【生活比喻】
 *   食堂打饭排队：
 *     - 后来的人只能站在队尾（入队 enqueue 只能在队尾）；
 *     - 打饭的人从队头离开（出队 dequeue 只能在队头）；
 *     - 先来的先打到饭（先进先出）。
 *   又比如：打印机任务队列、键盘缓冲区、客服电话排队，
 *   只要讲"先来先服务"，背后都是队列。
 *
 * 队列有两个"指针"（顺序队列里其实是下标）：
 *   front —— 指向【队头元素】
 *   rear  —— 指向【队尾元素的下一个位置】（约定不同，含义不同，
 *            本文件采用这个约定，这也是 408 最常考的约定）
 *
 * ------------------------------------------------------------
 * 为什么要"循环"？—— 假溢出（false overflow）
 * ------------------------------------------------------------
 *
 * 先用最朴素的想法：数组 data[MAXSIZE]，front 和 rear 都从 0 开始，
 * 入队 rear++，出队 front++。看看会发生什么。
 *
 * 假设 MAXSIZE = 5，初始 front = rear = 0。
 *
 *   a) 入队 A B C D：
 *      下标: 0    1    2    3    4
 *            A    B    C    D    .
 *            ↑                   ↑
 *          front               rear=4
 *      还有 1 个空位（下标 4）。此时 (rear+1)%5 = 0 != front，没满。
 *
 *   b) 出队 A、B：
 *      下标: 0    1    2    3    4
 *            .    .    C    D    .
 *                      ↑         ↑
 *                    front=2   rear=4
 *      注意：前面 0、1 两个位置空出来了，但 front 已经走过去，不能再用。
 *
 *   c) 再入队 E、F：
 *      rear 从 4 走到 5，再走到 6…… 数组下标最大才 4，直接越界！
 *      可是明明 0、1 两个格子还空着啊！
 *      这就是【假溢出】：数组没真正满，但 rear 已经走到末尾，
 *      后面的空间再也用不上了。
 *
 * 【解决办法：把数组"掰弯"成一个环】
 *
 * 让 rear 走到末尾后，下一个位置回到 0：
 *   rear = (rear + 1) % MAXSIZE
 * 这样 0、1 两个空位就能继续被使用。
 *
 *   +-----+-----+-----+-----+-----+
 *   |  0  |  1  |  2  |  3  |  4  |
 *   +-----+-----+-----+-----+-----+
 *      ↑                       ↑
 *      └───── 环起来 ───────────┘
 *
 * 把数组想象成一个首尾相连的圆盘，下标 4 的下一个是 0。
 * 这就是"循环队列"。
 *
 * ------------------------------------------------------------
 * 新问题：队空和队满怎么区分？
 * ------------------------------------------------------------
 *
 * 如果还是用 % 运算，会出现一个尴尬：
 *   - 队空时：front == rear（都指向 0，比如刚初始化）
 *   - 队满时：也满足 (rear+1)%MAXSIZE == front，
 *     但很多情况下此时 rear 绕一圈追上了 front，front 和 rear 也可能相等！
 *
 * 举例 MAXSIZE=5，入队 A B C D E：
 *   rear 依次 1,2,3,4,0（模 5 回绕），front 一直 0。
 *   当入队第 5 个 E 后，rear = 0 = front。
 *   这时候判断 front == rear，到底是"空"还是"满"？
 *   单看 front 和 rear 无法区分！
 *
 * 408 里给了三种解决方案：
 *
 *   方案一：牺牲一个存储单元（本文件主角）
 *   方案二：设一个 size 变量记录元素个数（05 文件）
 *   方案三：设一个 tag 标记最近一次操作是入队还是出队（05 文件）
 *
 * ------------------------------------------------------------
 * 方案一：牺牲一个单元法（本节重点）
 * ------------------------------------------------------------
 *
 * 核心思想：**永远留一个格子空着不用**。
 * 这样一来，"队满"时 rear 不会真的追上 front，
 * 而总是停在 front 的前一个位置，于是：
 *
 *   队空条件： front == rear
 *   队满条件： (rear + 1) % MAXSIZE == front
 *
 * 为什么这两个条件不会冲突？因为满的时候 rear+1 才等于 front，
 * 也就是 rear 和 front 差 1 格（循环意义下），两者并不相等，可以区分。
 *
 * 【画个图，MAXSIZE=5，存 4 个就满（牺牲 1 格）】
 *
 *   队满时（存了 A B C D，第 5 格空着）：
 *   下标:  0     1     2     3     4
 *         A     B     C     D     .
 *         ↑                       ↑
 *       front                  rear=4
 *   (rear+1)%5 = 0 = front  → 满 √
 *
 *   队空时：
 *   下标:  0     1     2     3     4
 *         .     .     .     .     .
 *         ↑
 *      front=rear=2
 *   front == rear → 空 √
 *
 * 【元素个数公式（必背）】
 *
 *   元素个数 = (rear - front + MAXSIZE) % MAXSIZE
 *
 * 为什么加 MAXSIZE 再取模？
 *   因为 rear 可能比 front 小（绕回来了，比如 front=3, rear=1），
 *   rear - front 是负数，直接算会得到负个数。
 *   加上 MAXSIZE 保证变成正数，再 % MAXSIZE 把多加的倍数削掉。
 *
 *   手推：
 *     情况一：front=2, rear=4, MAXSIZE=5
 *       (4-2+5)%5 = 7%5 = 2   → 有 2 个（下标 2、3）√
 *     情况二：front=3, rear=1, MAXSIZE=5
 *       (1-3+5)%5 = 3%5 = 3   → 有 3 个（下标 3、4、0）√
 *     情况三：front=rear=0
 *       (0-0+5)%5 = 0         → 空 √
 *
 * 【入队、出队操作】
 *
 *   入队 x（先判满）：
 *     data[rear] = x;
 *     rear = (rear + 1) % MAXSIZE;
 *
 *   出队（先判空）：
 *     x = data[front];
 *     front = (front + 1) % MAXSIZE;
 *
 * 注意入队时 rear 是"队尾下一个位置"，所以先写 data[rear] 再挪 rear，
 * 这和 02 文件"top 指向下一个空位"的顺序完全一致。
 *
 * 【编译运行】
 *   C:/msys64/ucrt64/bin/gcc.exe -std=c99 -Wall -Wextra 04_circular_queue.c -o 04_circular_queue.exe
 *   ./04_circular_queue.exe
 * ============================================================
 */

#include <stdio.h>

#define MAXSIZE 6       /* 数组长度 6，但最多只能存 5 个元素（牺牲 1 格） */

/*
 * SqQueue —— Sequential Queue，循环队列结构体
 *
 * front —— 队头元素的下标
 * rear  —— 队尾元素的下一个位置的下标
 *
 * 两者都在 0 ~ MAXSIZE-1 之间，靠 % MAXSIZE 回绕。
 */
typedef struct {
    int data[MAXSIZE];
    int front;
    int rear;
} SqQueue;

/*
 * 前向声明：QueueLength 的定义在文件后面，
 * 但 EnQueue 里要用到它（打印"当前存了几个"），
 * 所以先在这里声明一下函数原型，告诉编译器"这个函数存在，别报错"。
 * 这是 C 语言的标准做法：先声明，后定义，用的时候就能找到。
 */
int QueueLength(SqQueue Q);

/* ============================================================
 * 一、基本操作
 * ============================================================ */

/*
 * InitQueue —— 初始化空队列
 * front = rear = 0。此时 front == rear，判空成立。
 *
 * 【为什么初值取 0 而不是 -1？】
 * 因为这是"下标"不是"栈顶指针"，0 是合法下标。
 * 取 -1 的话，取模运算 (rear+1)%MAXSIZE 会算出负数，很麻烦。
 * 取 0 让所有下标都非负，% 运算结果也就非负，简单。
 */
void InitQueue(SqQueue *Q)
{
    Q->front = 0;
    Q->rear = 0;
}

/*
 * QueueEmpty —— 判空
 * 条件：front == rear
 */
int QueueEmpty(SqQueue Q)
{
    return (Q.front == Q.rear) ? 1 : 0;
}

/*
 * QueueFull —— 判满（牺牲一个单元法）
 * 条件：(rear + 1) % MAXSIZE == front
 *
 * 【为什么不是 rear == front？】
 * 因为 rear == front 是"空"的条件。如果满也用这个，就分不清了。
 * 牺牲一个单元后，满载时 rear 停在 front 前一格，
 * 用 (rear+1)%MAXSIZE == front 判断，和空的条件区分开。
 */
int QueueFull(SqQueue Q)
{
    return ((Q.rear + 1) % MAXSIZE == Q.front) ? 1 : 0;
}

/*
 * EnQueue —— 入队
 * 参数：Q 队列指针；x 入队元素
 * 返回：1 成功；0 失败（队满）
 *
 * 步骤：
 *   ① 判满
 *   ② data[rear] = x      （rear 指向的正是下一个空位）
 *   ③ rear = (rear+1) % MAXSIZE
 */
int EnQueue(SqQueue *Q, int x)
{
    /* ① 判满 */
    if ((Q->rear + 1) % MAXSIZE == Q->front) {
        printf("    [入队失败] 队列已满（牺牲单元法：实际存了 %d 个，容量 %d）\n",
               QueueLength(*Q), MAXSIZE - 1);
        return 0;
    }

    /* ② 把 x 放到 rear 指向的空位 */
    Q->data[Q->rear] = x;

    /* ③ rear 后移一格，到末尾就回到 0 */
    Q->rear = (Q->rear + 1) % MAXSIZE;

    return 1;
}

/*
 * DeQueue —— 出队
 * 参数：Q 队列指针；x 带回出队元素
 * 返回：1 成功；0 失败（队空）
 *
 * 步骤：
 *   ① 判空
 *   ② *x = data[front]
 *   ③ front = (front+1) % MAXSIZE
 *
 * 【注意】这里不需要"删除"数据，只要把 front 往后挪，
 * 那个格子逻辑上就不属于队列了，下次入队会覆盖它。
 */
int DeQueue(SqQueue *Q, int *x)
{
    /* ① 判空 */
    if (Q->front == Q->rear) {
        printf("    [出队失败] 队列为空（下溢）\n");
        return 0;
    }

    /* ② 取队头 */
    *x = Q->data[Q->front];

    /* ③ front 后移，循环意义下前进 */
    Q->front = (Q->front + 1) % MAXSIZE;

    return 1;
}

/*
 * GetHead —— 读队头（不删）
 */
int GetHead(SqQueue Q, int *x)
{
    if (Q.front == Q.rear) {
        return 0;
    }
    *x = Q.data[Q.front];
    return 1;
}

/*
 * QueueLength —— 求元素个数
 * 公式：(rear - front + MAXSIZE) % MAXSIZE
 *
 * 【为什么 + MAXSIZE 再 % MAXSIZE？】
 * 处理 rear < front 的"绕圈"情况，避免负数。
 * 详见文件头的推导。
 */
int QueueLength(SqQueue Q)
{
    return (Q.rear - Q.front + MAXSIZE) % MAXSIZE;
}

/*
 * PrintQueue —— 把队列内容按"从队头到队尾"的顺序打印出来
 *
 * 遍历方法：从 front 开始，每次 (i+1)%MAXSIZE，走 length 步。
 * 不能简单 for(i=front; i<rear; i++)，因为可能跨过数组末尾绕回来。
 */
void PrintQueue(SqQueue Q, const char *name)
{
    int len = QueueLength(Q);
    printf("  %s (front=%d, rear=%d, 长度=%d): ", name, Q.front, Q.rear, len);

    if (len == 0) {
        printf("(空队列)\n");
        return;
    }

    printf("队头[ ");
    int i = Q.front;
    for (int k = 0; k < len; k++) {
        printf("%d ", Q.data[i]);
        i = (i + 1) % MAXSIZE;      /* 循环意义下前进 */
    }
    printf("]队尾\n");
}

/*
 * PrintRawArray —— 把底层数组原样打出来，标出 front / rear 在哪
 * 这个函数就是为了让你"看见"循环队列内部到底长什么样。
 */
void PrintRawArray(SqQueue Q)
{
    printf("    底层数组: ");
    for (int i = 0; i < MAXSIZE; i++) {
        /* 判断下标 i 是否在队列的有效范围内 */
        int is_valid = 0;
        int len = QueueLength(Q);
        int idx = Q.front;
        for (int k = 0; k < len; k++) {
            if (idx == i) {
                is_valid = 1;
                break;
            }
            idx = (idx + 1) % MAXSIZE;
        }
        if (is_valid) {
            printf("[%2d] ", Q.data[i]);
        } else {
            printf("[ . ] ");
        }
    }
    printf("\n    下标      : ");
    for (int i = 0; i < MAXSIZE; i++) {
        printf(" %2d  ", i);
    }
    printf("\n    指针位置  : ");
    for (int i = 0; i < MAXSIZE; i++) {
        char buf[8] = "     ";
        if (i == Q.front && i == Q.rear) {
            snprintf(buf, sizeof(buf), "F/R  ");
        } else if (i == Q.front) {
            snprintf(buf, sizeof(buf), "F    ");
        } else if (i == Q.rear) {
            snprintf(buf, sizeof(buf), "R    ");
        }
        printf("%s", buf);
    }
    printf("\n");
}

/* ============================================================
 * 二、测试主函数
 * ============================================================ */
int main(void)
{
    SqQueue Q;
    int x;

    printf("============================================================\n");
    printf("  04 循环队列（牺牲一个单元法）\n");
    printf("  MAXSIZE = %d，最多存 %d 个元素\n", MAXSIZE, MAXSIZE - 1);
    printf("============================================================\n\n");

    /* ---------- ① 初始化 ---------- */
    printf("【1】初始化\n");
    InitQueue(&Q);
    PrintQueue(Q, "Q");
    PrintRawArray(Q);
    printf("  QueueEmpty = %d\n\n", QueueEmpty(Q));

    /* ---------- ② 入队，观察 rear 前进 ---------- */
    printf("【2】入队 10 20 30 40（rear 一路前进）\n");
    int vals[] = {10, 20, 30, 40};
    for (int i = 0; i < 4; i++) {
        EnQueue(&Q, vals[i]);
        printf("    入队 %d 后: front=%d, rear=%d, 长度=%d\n",
               vals[i], Q.front, Q.rear, QueueLength(Q));
    }
    PrintQueue(Q, "Q");
    PrintRawArray(Q);
    printf("\n");

    /* ---------- ③ 出队两个，观察 front 前进 ---------- */
    printf("【3】出队两次（front 前进，队头元素离开）\n");
    if (DeQueue(&Q, &x)) {
        printf("    出队 %d, front=%d, rear=%d, 长度=%d\n", x, Q.front, Q.rear, QueueLength(Q));
    }
    if (DeQueue(&Q, &x)) {
        printf("    出队 %d, front=%d, rear=%d, 长度=%d\n", x, Q.front, Q.rear, QueueLength(Q));
    }
    PrintQueue(Q, "Q");
    PrintRawArray(Q);
    printf("\n");

    /* ---------- ④ 再入队，验证"假溢出"被解决 ---------- */
    printf("【4】再入队 50 60（rear 走到末尾后回绕到 0，用上了前面的空位）\n");
    EnQueue(&Q, 50);
    printf("    入队 50 后: front=%d, rear=%d, 长度=%d\n", Q.front, Q.rear, QueueLength(Q));
    EnQueue(&Q, 60);
    printf("    入队 60 后: front=%d, rear=%d, 长度=%d\n", Q.front, Q.rear, QueueLength(Q));
    PrintQueue(Q, "Q");
    PrintRawArray(Q);
    printf("    → 注意 rear 从 5 回绕到了 1 附近，这就是'循环'的意义\n\n");

    /* ---------- ⑤ 填满，验证判满条件 ---------- */
    printf("【5】继续入队，直到满（最多存 %d 个）\n", MAXSIZE - 1);
    printf("    当前长度 = %d\n", QueueLength(Q));
    while (!QueueFull(Q)) {
        int v = 100 + QueueLength(Q);
        EnQueue(&Q, v);
        printf("    入队 %d 后: front=%d, rear=%d, 长度=%d, 满?=%d\n",
               v, Q.front, Q.rear, QueueLength(Q), QueueFull(Q));
    }
    PrintQueue(Q, "Q");
    PrintRawArray(Q);
    printf("    现在再入队 999：\n");
    EnQueue(&Q, 999);
    printf("    → 看到了吗？数组第 6 格其实是空的，但判定为满，\n");
    printf("      这就是'牺牲一个单元'的代价\n\n");

    /* ---------- ⑥ 边出边进，验证循环复用 ---------- */
    printf("【6】边出队边入队，验证空间持续复用（跑 8 轮）\n");
    for (int r = 0; r < 8; r++) {
        if (DeQueue(&Q, &x)) {
            printf("    出队 %3d -> ", x);
        }
        int nv = 200 + r;
        if (EnQueue(&Q, nv)) {
            printf("入队 %3d -> ", nv);
        }
        printf("front=%d rear=%d len=%d\n", Q.front, Q.rear, QueueLength(Q));
    }
    PrintQueue(Q, "Q");
    PrintRawArray(Q);
    printf("\n");

    /* ---------- ⑦ 清空，验证下溢 ---------- */
    printf("【7】全部出队\n");
    printf("    出队顺序: ");
    while (!QueueEmpty(Q)) {
        DeQueue(&Q, &x);
        printf("%d ", x);
    }
    printf("\n    出队完成后 QueueEmpty = %d, 长度 = %d\n\n", QueueEmpty(Q), QueueLength(Q));

    printf("    空队再出队：\n");
    DeQueue(&Q, &x);

    printf("\n============================================================\n");
    printf("  演示结束\n");
    printf("============================================================\n");
    return 0;
}
