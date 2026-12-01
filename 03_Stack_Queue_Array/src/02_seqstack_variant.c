/*
 * ============================================================
 * 02_seqstack_variant.c —— 另一种顺序栈约定 + 共享栈
 * ============================================================
 *
 * 【这个文件有两部分，都是 408 的高频考点】
 *
 * 第一部分：top 指向"栈顶元素的下一个空位"的顺序栈
 *          （和 01 文件的写法完全不同，判断题/填空题常考）
 *
 * 第二部分：共享栈 —— 两个栈共用一段数组，从两头向中间长
 *
 * ------------------------------------------------------------
 * 第一部分：第二种 top 约定
 * ------------------------------------------------------------
 *
 * 01 文件里：top 指向【栈顶元素】本身，初始 -1，满时 MAXSIZE-1
 * 本文件里 ：top 指向【栈顶元素的下一个空位】，初始 0，满时 MAXSIZE
 *
 * 具体对比表（建议抄到笔记本上）：
 *
 *   +----------------------+---------------------+----------------------+
 *   |       项目           |  top 指向栈顶元素    |  top 指向下一个空位   |
 *   +----------------------+---------------------+----------------------+
 *   |  初始化              |   top = -1          |   top = 0            |
 *   |  栈空条件            |   top == -1         |   top == 0           |
 *   |  栈满条件            |   top == MAXSIZE-1  |   top == MAXSIZE     |
 *   |  元素个数            |   top + 1           |   top                |
 *   |  入栈                |   ++top; data[top]=x|   data[top]=x; ++top |
 *   |  出栈                |   x=data[top]; --top|   --top; x=data[top] |
 *   |  取栈顶              |   data[top]         |   data[top-1]        |
 *   +----------------------+---------------------+----------------------+
 *
 * 【一句话记忆法】
 *   "指向栈顶元素" → 先动 top 再写（入栈），先读再动 top（出栈）
 *   "指向下一个空位" → 先写再动 top（入栈），先动 top 再读（出栈）
 *   两种写法永远是"对称反着来"的，记一种就能推出另一种。
 *
 * 【408 为什么两种都考？】
 *   因为很多教材（比如严蔚敏版）用的是第二种（top=0 起，指向栈顶后一位），
 *   而另一些教材（比如王道）爱用第一种（top=-1 起，指向栈顶元素）。
 *   出题老师会按不同教材出题，所以你必须两种都认得，
 *   看到题目给的初值，立刻能判断是哪种约定。
 *
 * ------------------------------------------------------------
 * 第二部分：共享栈
 * ------------------------------------------------------------
 *
 * 【要解决什么问题？】
 *   假设你有 100 个格子的空间，现在要放两个栈。
 *   方案 A：左边 50 个给栈 0，右边 50 个给栈 1。
 *            问题：如果栈 0 只用 10 个，栈 1 却要用 80 个，
 *            栈 1 会溢出（上溢），而栈 0 那 40 个格子闲着，白白浪费。
 *   方案 B（共享栈）：100 个格子两个栈共用，
 *            栈 0 从最左边（下标 0）往右长，
 *            栈 1 从最右边（下标 MAXSIZE-1）往左长，
 *            两个栈顶"相向而行"，只有在【总共装满 100 个】时才溢出。
 *            任何一个栈单独用得多，都能借用对方的空闲空间，空间利用率最高。
 *
 * 【生活比喻】
 *   两个人合用一张长桌，一个人从桌子最左边摆书，另一个人从最右边摆书。
 *   只要两人摆的书加起来没超过桌子长度，就永远不冲突。
 *   比"每人各分半张桌子"灵活得多——一个人书少的时候，
 *   另一个人可以多占，不会出现"一边堆满、一边空着"的浪费。
 *
 * 【结构定义】
 *   typedef struct {
 *       int data[MAXSIZE];
 *       int top0;    // 栈 0 的栈顶下标，从 -1 开始往右长
 *       int top1;    // 栈 1 的栈顶下标，从 MAXSIZE 开始往左长
 *   } ShareStack;
 *
 *   注意 top1 初值是 MAXSIZE，不是 MAXSIZE-1！
 *   这和"top 指向下一个空位"的思想一致：
 *   栈 1 第一个元素要放在 MAXSIZE-1，所以它的"下一个空位"是 MAXSIZE。
 *
 *   +----+----+----+----+----+----+----+----+
 *   | 0  | 1  | 2  | .. |    | .. |n-2 |n-1 |
 *   +----+----+----+----+----+----+----+----+
 *     ↑                  ↑              ↑
 *   栈0底            两栈相遇处       栈1底
 *   (top0 在左)      ↑top0+1==top1↑   (top1 在右)
 *
 *   栈 0 入栈：++top0，写 data[top0]，向右长
 *   栈 1 入栈：--top1，写 data[top1]，向左长
 *
 * 【栈满条件：top0 + 1 == top1】
 *   这个条件的意思是：栈 0 的栈顶右边那个格子，正好就是栈 1 的栈顶。
 *   中间没有任何空隙了，再放任何一个元素就会两个栈顶重叠，所以满了。
 *
 *   手推验证：MAXSIZE = 6
 *   初始 top0=-1, top1=6。
 *   栈0 入 a：top0=0, 放 data[0]。top0+1=1, top1=6，1 != 6，未满。
 *   栈1 入 b：top1=5, 放 data[5]。top0+1=1, top1=5，1 != 5，未满。
 *   栈0 入 c：top0=1, 放 data[1]。top0+1=2, top1=5，未满。
 *   栈1 入 d：top1=4, 放 data[4]。top0+1=2, top1=4，未满。
 *   栈0 入 e：top0=2, 放 data[2]。top0+1=3, top1=4，未满。
 *   栈1 入 f：top1=3, 放 data[3]。top0+1=3, top1=3，相等 → 满！
 *   此时数组 6 个格子全满：data[0..2] 是栈0，data[3..5] 是栈1。
 *   正好 6 个元素，符合"总共装满才满"。
 *
 * 【易错点】
 *   很多人把栈满条件写成 top0 == top1。
 *   但如果写成 top0 == top1，那在 top0+1 == top1 时（中间还空着一个
 *   位置 data[top1]）就判定满了，会浪费一个格子，和"共享栈提高利用率"
 *   的初衷矛盾。所以正确条件是 top0 + 1 == top1。
 *
 * 【编译运行】
 *   C:/msys64/ucrt64/bin/gcc.exe -std=c99 -Wall -Wextra 02_seqstack_variant.c -o 02_seqstack_variant.exe
 *   ./02_seqstack_variant.exe
 * ============================================================
 */

#include <stdio.h>

#define MAXSIZE 8       /* 故意取小一点，方便手动填满观察上溢 */

/* ============================================================
 * 第一部分：top 指向"栈顶元素下一个空位"的顺序栈
 * ============================================================ */

typedef struct {
    int data[MAXSIZE];
    int top;            /* 指向栈顶元素的下一个空位；栈空时 top == 0 */
} SqStack2;

/*
 * InitStack2 —— 初始化
 * 与 01 不同：这里 top 置 0，表示"下一个可写位置是 data[0]"
 */
void InitStack2(SqStack2 *S)
{
    S->top = 0;
}

/*
 * StackEmpty2 —— 栈空判定：top == 0
 * 因为 top 就是"已有元素个数"，个数为 0 即空。
 * 这一点比 01 的写法更直观：长度直接就是 top。
 */
int StackEmpty2(SqStack2 S)
{
    return (S.top == 0) ? 1 : 0;
}

/*
 * StackFull2 —— 栈满判定：top == MAXSIZE
 * 因为合法下标 0~MAXSIZE-1 都写满时，top 已经指到了 MAXSIZE，
 * 也就是"下一个空位"已经超出数组末尾。
 */
int StackFull2(SqStack2 S)
{
    return (S.top == MAXSIZE) ? 1 : 0;
}

/*
 * Push2 —— 入栈
 *
 * 与 01 的顺序【正好相反】：
 *   01：先 ++top，再写 data[top]
 *   02：先写 data[top]，再 ++top
 *
 * 为什么？因为 top 指向"空位"，空位就是当前 top，
 * 所以先往 data[top] 写，写完这个位置就不空了，top 才往后挪一格。
 */
int Push2(SqStack2 *S, int x)
{
    if (S->top == MAXSIZE) {
        printf("    [入栈失败] 栈满（上溢），%d 进不去\n", x);
        return 0;
    }
    S->data[S->top] = x;    /* 先写进当前空位 */
    S->top++;               /* top 后移一格 */
    return 1;
}

/*
 * Pop2 —— 出栈
 *
 * 与 01 的顺序也相反：
 *   01：先读 data[top]，再 --top
 *   02：先 --top（回到真正的栈顶元素），再读 data[top]
 */
int Pop2(SqStack2 *S, int *x)
{
    if (S->top == 0) {
        printf("    [出栈失败] 栈空（下溢）\n");
        return 0;
    }
    S->top--;               /* top 退一格，指向真正的栈顶元素 */
    *x = S->data[S->top];   /* 读出这个元素 */
    return 1;
}

/*
 * GetTop2 —— 取栈顶
 * 栈顶元素在 top-1 的位置（因为 top 指空位）。
 * 空栈时 top == 0，top-1 == -1 会越界，所以必须先判空！
 */
int GetTop2(SqStack2 S, int *x)
{
    if (S.top == 0) {
        return 0;
    }
    *x = S.data[S.top - 1];
    return 1;
}

/*
 * 求元素个数：直接就是 top，不用 +1 也不用 -1，最省心。
 */
int StackLength2(SqStack2 S)
{
    return S.top;
}

/* ============================================================
 * 第二部分：共享栈
 * ============================================================ */

typedef struct {
    int data[MAXSIZE];
    int top0;           /* 栈 0 栈顶下标，初值 -1，向右增长 */
    int top1;           /* 栈 1 栈顶下标，初值 MAXSIZE，向左增长 */
} ShareStack;

/*
 * InitShareStack —— 初始化共享栈
 * top0 = -1 表示栈 0 空；top1 = MAXSIZE 表示栈 1 空。
 * 两个栈都空时，数组其实一个元素都没用。
 */
void InitShareStack(ShareStack *S)
{
    S->top0 = -1;
    S->top1 = MAXSIZE;
}

/*
 * ShareStackFull —— 判满
 * 核心条件：top0 + 1 == top1
 * 含义：栈 0 的下一个空位（top0+1）已经撞上了栈 1 的栈顶（top1），
 * 中间没有任何空隙，再放就重叠。
 *
 * 【为什么不是 top0 == top1？】
 * 若 top0 == top1，说明两个栈顶指向同一格，
 * 但那格 data[top0] 其实可以给栈 0 用（当 top0+1==top1 时，
 * data[top1] 还是空的），所以 top0==top1 判满会浪费一个格子。
 * 正确条件是 top0 + 1 == top1。
 */
int ShareStackFull(ShareStack S)
{
    return (S.top0 + 1 == S.top1) ? 1 : 0;
}

/*
 * PushShare —— 向共享栈的第 which 号栈（0 或 1）入栈
 *
 * 参数：S —— 共享栈指针
 *       which —— 0 表示操作左边那个栈，1 表示操作右边那个栈
 *       x —— 入栈元素
 * 返回：1 成功，0 失败
 *
 * 注意：两个栈的判满条件是【唯一的、共用的】——
 * 只要 top0+1 == top1，不管往哪个栈里放都放不进去了。
 * 因为它们共用同一段空间，一边满了就意味着整体满了。
 */
int PushShare(ShareStack *S, int which, int x)
{
    /* 无论哪个栈，先统一判满 */
    if (S->top0 + 1 == S->top1) {
        printf("    [共享栈入栈失败] 两栈已相遇，空间耗尽（上溢），%d 进不去\n", x);
        return 0;
    }

    if (which == 0) {
        S->top0++;                  /* 栈 0 向右长 */
        S->data[S->top0] = x;
    } else if (which == 1) {
        S->top1--;                  /* 栈 1 向左长 */
        S->data[S->top1] = x;
    } else {
        printf("    [参数错误] which 只能是 0 或 1\n");
        return 0;
    }
    return 1;
}

/*
 * PopShare —— 从第 which 号栈出栈
 */
int PopShare(ShareStack *S, int which, int *x)
{
    if (0 == which) {
        if (S->top0 == -1) {
            printf("    [栈0出栈失败] 栈 0 为空\n");
            return 0;
        }
        *x = S->data[S->top0];
        S->top0--;
    } else if (1 == which) {
        if (S->top1 == MAXSIZE) {
            printf("    [栈1出栈失败] 栈 1 为空\n");
            return 0;
        }
        *x = S->data[S->top1];
        S->top1++;
    } else {
        printf("    [参数错误] which 只能是 0 或 1\n");
        return 0;
    }
    return 1;
}

/*
 * PrintShareStack —— 把共享栈整个数组画出来，标出两个栈顶
 * 用 S0 表示属于栈 0 的元素，S1 表示属于栈 1 的元素，. 表示空闲
 */
void PrintShareStack(ShareStack S)
{
    printf("    数组内容: ");
    for (int i = 0; i < MAXSIZE; i++) {
        if (i <= S.top0) {
            printf("[S0:%2d] ", S.data[i]);
        } else if (i >= S.top1) {
            printf("[S1:%2d] ", S.data[i]);
        } else {
            printf("[ .  ] ");
        }
    }
    printf("\n");
    printf("    下标     : ");
    for (int i = 0; i < MAXSIZE; i++) {
        printf("  %2d   ", i);
    }
    printf("\n");
    printf("    top0=%d, top1=%d, 栈0长度=%d, 栈1长度=%d, 判满(top0+1==top1)=%d\n",
           S.top0, S.top1, S.top0 + 1, MAXSIZE - S.top1, ShareStackFull(S));
}

/* ============================================================
 * 主函数：两部分都演示
 * ============================================================ */
int main(void)
{
    int x;

    printf("============================================================\n");
    printf("  02 顺序栈的第二种约定 + 共享栈\n");
    printf("============================================================\n\n");

    /* ==========================================================
     * 第一部分演示
     * ========================================================== */
    printf("【第一部分】top 指向栈顶元素下一个空位\n\n");

    SqStack2 T;
    InitStack2(&T);
    printf("  初始化后 top = %d（表示空栈，长度 = top = %d）\n",
           T.top, StackLength2(T));

    printf("  连续入栈 1 2 3：\n");
    Push2(&T, 1);
    printf("    Push(1) 后 top = %d, 此时元素在 data[0]\n", T.top);
    Push2(&T, 2);
    printf("    Push(2) 后 top = %d, 此时元素在 data[1]\n", T.top);
    Push2(&T, 3);
    printf("    Push(3) 后 top = %d, 此时元素在 data[2]\n", T.top);

    if (GetTop2(T, &x)) {
        printf("  GetTop2 得到 %d（注意是 data[top-1] = data[%d]）\n", x, T.top - 1);
    }
    printf("  Pop2 弹出：");
    while (!StackEmpty2(T)) {
        Pop2(&T, &x);
        printf("%d ", x);
    }
    printf("（后进先出正确）\n\n");

    /* ==========================================================
     * 第二部分演示：共享栈
     * ========================================================== */
    printf("【第二部分】共享栈（MAXSIZE = %d）\n\n", MAXSIZE);

    ShareStack SS;
    InitShareStack(&SS);
    printf("  初始化后：\n");
    PrintShareStack(SS);
    printf("\n");

    /*
     * 关键演示：栈 0 放很多，栈 1 放很多，空间动态借用。
     * 如果按"各分一半"（每栈 4 个），栈 0 放 6 个就会溢出；
     * 但共享栈允许栈 0 用 6 个，只要总共不超过 8 个就行。
     */
    printf("  往栈 0 连续放 6 个元素（10~60），往栈 1 放 2 个元素（70,80）\n");
    printf("  （如果是各分一半，栈 0 只有 4 格，放 6 个早就溢出了！）\n");
    for (int i = 1; i <= 6; i++) {
        PushShare(&SS, 0, i * 10);
    }
    for (int i = 7; i <= 8; i++) {
        PushShare(&SS, 1, i * 10);
    }
    PrintShareStack(SS);
    printf("  → 栈 0 用了 6 格，栈 1 用了 2 格，总共 8 格，正好装满\n\n");

    printf("  此时再往栈 0 放一个 99（应该上溢，因为 top0+1==top1）：\n");
    PushShare(&SS, 0, 99);
    printf("  再往栈 1 放一个 88（同样上溢）：\n");
    PushShare(&SS, 1, 88);
    printf("\n");

    printf("  从栈 0 弹出 2 个，腾出空间后栈 1 就能继续放了：\n");
    PopShare(&SS, 0, &x);
    printf("    栈0 弹出 %d\n", x);
    PopShare(&SS, 0, &x);
    printf("    栈0 弹出 %d\n", x);
    PrintShareStack(SS);
    printf("  现在往栈 1 放 88：\n");
    if (PushShare(&SS, 1, 88)) {
        printf("    成功！这就是共享栈【互相借用空间】的价值\n");
    }
    PrintShareStack(SS);
    printf("\n");

    printf("  把两个栈都清空：\n");
    while (SS.top0 != -1) {
        PopShare(&SS, 0, &x);
        printf("    栈0 弹出 %d\n", x);
    }
    while (SS.top1 != MAXSIZE) {
        PopShare(&SS, 1, &x);
        printf("    栈1 弹出 %d\n", x);
    }
    PrintShareStack(SS);
    printf("\n");

    printf("  栈 0 空时再弹，应该报错：\n");
    PopShare(&SS, 0, &x);
    printf("  栈 1 空时再弹，应该报错：\n");
    PopShare(&SS, 1, &x);

    printf("\n============================================================\n");
    printf("  演示结束\n");
    printf("============================================================\n");
    return 0;
}
