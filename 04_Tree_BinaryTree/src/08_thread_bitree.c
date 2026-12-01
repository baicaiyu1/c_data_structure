/*
 * ============================================================
 * 08_thread_bitree.c —— 中序线索二叉树（带头结点）
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 线索二叉树是 408 的高频考点，也是很多同学觉得最"绕"的一节。
 * 其实它的出发点特别朴素：
 *
 *      二叉树里有大量的空指针，太浪费了，不如废物利用。
 *
 * 【算一笔账】
 * 一棵有 n 个结点的二叉树，一共有 2n 个指针域（每个结点两个）。
 * 除了根以外，每个结点都被唯一一个指针指着，所以"有用"的指针有 n-1 个。
 * 那么空指针有：2n - (n-1) = n + 1 个。
 * 也就是说，一半以上的指针是 NULL！白白空着。
 *
 * 【怎么废物利用？】
 * 让这些空着的指针指向"遍历时的前驱和后继"：
 *   - 结点没有左孩子时，让 lchild 指向【中序前驱】
 *   - 结点没有右孩子时，让 rchild 指向【中序后继】
 * 这种指针叫【线索】（thread），加了线索的二叉树叫【线索二叉树】。
 *
 * 【问题：怎么区分"真孩子"和"线索"？】
 * 光看指针分不清，所以要加两个标记位：
 *   ltag = 0 → lchild 指向【左孩子】（真指针）
 *   ltag = 1 → lchild 指向【前驱】（线索）
 *   rtag = 0 → rchild 指向【右孩子】
 *   rtag = 1 → rchild 指向【后继】（线索）
 *
 * 【好处：遍历不用栈也不用递归】
 * 有了线索，找"下一个该访问谁"就变成了 O(1) 的指针操作，
 * 空间复杂度从 O(h) 降到 O(1)。这是线索二叉树最大的卖点。
 *
 * 【本文件用的树】
 *              A
 *            /   \
 *           B     C
 *          / \   / \
 *         D   E F   G
 *            /
 *           H
 *
 * 中序序列：D B H E A F C G
 *
 * 【带头结点的线索链表】
 * 教材标准写法是加一个"头结点"，它不存数据，作用像个"环的接口"：
 *   head->lchild = 根        （ltag = 0，当作真指针）
 *   head->rchild = 中序最后一个结点（rtag = 1，是线索）
 *   中序第一个结点的 lchild 线索指向 head
 *   中序最后一个结点的 rchild 线索指向 head
 * 于是整条线索链变成一个【环】，从头到尾走一圈能回到头，很方便。
 *
 * 编译运行：
 *   gcc -std=c99 -Wall -Wextra 08_thread_bitree.c -o 08_thread_bitree.exe
 *   ./08_thread_bitree.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

/*
 * ThreadNode —— 线索二叉树结点
 *
 * ltag/rtag 用 int 存（0 或 1）。
 * 【易错】很多同学把 tag 定义成 char 或者忘了初始化，
 * 结果遍历时把"孩子"当"线索"，程序直接崩。
 * 建树时必须把 ltag = rtag = 0 显式写上。
 */
typedef struct ThreadNode {
    char data;
    struct ThreadNode *lchild;
    struct ThreadNode *rchild;
    int ltag;                /* 0: 指向左孩子   1: 指向前驱 */
    int rtag;                /* 0: 指向右孩子   1: 指向后继 */
} ThreadNode;

/* ---------- 基础工具 ---------- */

/*
 * NewThreadNode —— 造一个结点
 * ltag/rtag 都初始化为 0（表示"目前都当孩子指针用"）
 */
ThreadNode *NewThreadNode(char c)
{
    ThreadNode *p = (ThreadNode *)malloc(sizeof(ThreadNode));
    if (p == NULL) {
        printf("  [错误] 内存分配失败\n");
        return NULL;
    }
    p->data = c;
    p->lchild = NULL;
    p->rchild = NULL;
    p->ltag = 0;
    p->rtag = 0;
    return p;
}

/*
 * BuildDemoTree —— 手工搭出 A~H 那棵树（还没线索化）
 */
ThreadNode *BuildDemoTree(void)
{
    ThreadNode *A = NewThreadNode('A');
    ThreadNode *B = NewThreadNode('B');
    ThreadNode *C = NewThreadNode('C');
    ThreadNode *D = NewThreadNode('D');
    ThreadNode *E = NewThreadNode('E');
    ThreadNode *F = NewThreadNode('F');
    ThreadNode *G = NewThreadNode('G');
    ThreadNode *H = NewThreadNode('H');

    if (!A || !B || !C || !D || !E || !F || !G || !H) {
        return NULL;
    }
    A->lchild = B;  A->rchild = C;
    B->lchild = D;  B->rchild = E;
    C->lchild = F;  C->rchild = G;
    E->lchild = H;
    return A;
}

/* ============================================================
 * 一、中序线索化
 * ============================================================ */

/*
 * InThread —— 递归中序线索化（核心函数！）
 * 参数：p   当前正在处理的结点
 *       pre 指向"刚刚访问过的前一个结点"的【指针的指针】
 * 返回：无
 *
 * 【为什么 pre 要用二级指针 ThreadNode **？】
 * 因为 pre 必须【在整趟递归中共享同一个变量】。
 * 如果传 ThreadNode *pre（一级指针），每层函数拿到的都是副本，
 * 本层把 pre 改成 p，回到上一层 pre 还是旧值，线索全串错。
 * 传二级指针，所有层都通过 *pre 读写同一个变量，才能正确"往后挪"。
 *
 * 【递归三要素】
 *   ① 终止条件：p == NULL 直接返回
 *   ② 每层做什么：
 *        a. 递归处理左子树
 *        b. 处理"自己"：
 *             - 如果我没有左孩子 → 左指针改成指向前驱 pre，ltag = 1
 *             - 如果 pre 没有右孩子 → pre 的右指针改成指向我，rtag = 1
 *             （这一步是"顺手帮前人补上他的后继"，很关键！）
 *           pre = p   （我变成新的"前一个"）
 *        c. 递归处理右子树
 *   ③ 返回值：无
 *
 * 【为什么"帮前人补后继"要放在处理自己的时候做？】
 * 因为只有走到当前结点 p，才知道"p 的前驱的后继是 p"。
 * 前驱的右指针该指向谁，只有到了 p 这里才有答案。
 * 这个"延迟一步"的技巧是本算法最精妙的地方。
 *
 * 【走查】中序 = D B H E A F C G，pre 初始 = head
 *
 *   走到 D：D 没有左孩子 → D->lchild = head, D->ltag = 1
 *           pre(head) 的右孩子... (head->rchild 是 head 自己，不是 NULL，所以不动)
 *           pre = D
 *   走到 B：B 有左孩子，跳过第一个 if
 *           pre(D) 没有右孩子 → D->rchild = B, D->rtag = 1   ← 补上了 D 的后继
 *           pre = B
 *   走到 H：H 没有左孩子 → H->lchild = B, H->ltag = 1
 *           pre(B) 有右孩子 E → 不动
 *           pre = H
 *   走到 E：E 有左孩子 H，跳过
 *           pre(H) 没有右孩子 → H->rchild = E, H->rtag = 1
 *           pre = E
 *   ...
 *   最后走到 G：G 有左孩子 F？不，G 是叶子。
 *           G->lchild = C, G->ltag = 1
 *           pre(C) 没有右孩子 → C->rchild = G, C->rtag = 1
 *           pre = G
 *   递归结束，此时 pre = G（中序最后一个）。
 *   再手工把 G->rchild = head, G->rtag = 1，闭环完成。
 */
void InThread(ThreadNode *p, ThreadNode **pre)
{
    if (p == NULL) {
        return;
    }

    /* ① 递归左子树 */
    InThread(p->lchild, pre);

    /* ② 处理自己 */
    if (p->lchild == NULL) {
        p->lchild = *pre;        /* 左指针指向前驱 */
        p->ltag = 1;             /* 标记：这是线索，不是孩子 */
    }

    if ((*pre)->rchild == NULL) {
        (*pre)->rchild = p;      /* 前人的右指针指向我（后继） */
        (*pre)->rtag = 1;
    }

    *pre = p;                    /* 我成为新的"前一个结点" */

    /* ③ 递归右子树 */
    InThread(p->rchild, pre);
}

/*
 * CreateInThread —— 建立带头结点的中序线索二叉树
 * 参数：root 普通二叉树的根
 * 返回：头结点指针（注意：返回的不是 root！）
 *
 * 【头结点的三个作用】
 *   ① 让"第一个结点的前驱"和"最后一个结点的后继"都有地方指（指向 head）；
 *   ② 让整条线索链成为环，遍历时可以"走到 head 就停"；
 *   ③ 头结点的 lchild 指向根，所以通过 head 能找到整棵树。
 */
ThreadNode *CreateInThread(ThreadNode *root)
{
    if (root == NULL) {
        return NULL;
    }

    /* 头结点：不存有效数据，只做"环的接口" */
    ThreadNode *head = (ThreadNode *)malloc(sizeof(ThreadNode));
    if (head == NULL) {
        printf("  [错误] 头结点分配失败\n");
        return NULL;
    }
    head->data = '#';            /* 无意义，占位 */
    head->ltag = 0;              /* ltag=0 表示 lchild 是真指针（指向根） */
    head->rtag = 1;              /* rtag=1 表示 rchild 是线索 */
    head->lchild = root;         /* 头 -> 根 */
    head->rchild = head;         /* 先指向自己，最后会改成"中序最后一个" */

    ThreadNode *pre = head;      /* pre 从头结点出发 */
    InThread(root, &pre);

    /* 收尾：把中序最后一个结点的右线索指向 head，head 的右指针指向它 */
    pre->rchild = head;
    pre->rtag = 1;
    head->rchild = pre;

    return head;
}

/* ============================================================
 * 二、在线索树上找前驱 / 后继 / 遍历
 * ============================================================ */

/*
 * FirstNode —— 求以 p 为根的子树中，中序第一个结点（最左下的结点）
 * 参数：p
 * 返回：最左结点
 *
 * 【规则】只要 ltag == 0（左指针是真孩子），就一直往左走。
 * ltag == 1 说明左边是线索，不能跟着走，否则会绕回去死循环。
 */
ThreadNode *FirstNode(ThreadNode *p)
{
    while (p != NULL && p->ltag == 0) {
        p = p->lchild;
    }
    return p;
}

/*
 * LastNode —— 求以 p 为根的子树中，中序最后一个结点（最右下的结点）
 * 参数：p
 * 返回：最右结点
 */
ThreadNode *LastNode(ThreadNode *p)
{
    while (p != NULL && p->rtag == 0) {
        p = p->rchild;
    }
    return p;
}

/*
 * NextNode —— 求 p 的中序后继（关键考点！）
 * 参数：p
 * 返回：后继结点
 *
 * 【两种情况（必须背）】
 *   ① rtag == 1：右指针本来就是线索，直接就是后继，返回 p->rchild。
 *   ② rtag == 0：说明有右子树。中序是"左 根 右"，
 *      访问完 p 之后，下一个该访问的是【右子树里最左边的结点】。
 *      所以返回 FirstNode(p->rchild)。
 *
 * 【为什么不能简单地 "p = p->rchild" 就完事？】
 * 因为右孩子不一定是后继！比如 A 的右孩子是 C，但中序里 A 的后继是 F。
 * 必须钻进右子树去找最左下的那个。
 */
ThreadNode *NextNode(ThreadNode *p)
{
    if (p->rtag == 1) {
        return p->rchild;               /* 线索直接指向后继 */
    }
    return FirstNode(p->rchild);        /* 有右子树 → 找右子树最左下 */
}

/*
 * PreNode —— 求 p 的中序前驱（和 NextNode 完全对称）
 * 参数：p
 * 返回：前驱结点
 *
 *   ① ltag == 1：左指针是线索，直接返回 p->lchild。
 *   ② ltag == 0：有左子树。中序里 p 的前一个，是【左子树里最右边的结点】。
 */
ThreadNode *PreNode(ThreadNode *p)
{
    if (p->ltag == 1) {
        return p->lchild;
    }
    return LastNode(p->lchild);
}

/*
 * InOrderThreadTraverse —— 用线索遍历整棵树（不用栈、不用递归）
 * 参数：head 头结点
 * 返回：无
 *
 * 【算法】从第一个结点出发，一路 NextNode 下去，
 * 走到 head 就说明转了一圈回来了，停。
 *
 * 【复杂度】
 *   时间 O(n)：每个结点访问一次，NextNode 里的 while 总共也只走 O(n) 步
 *              （每条边只被"向下"走一次）。
 *   空间 O(1)：没有栈！这是比递归遍历强的地方。
 */
void InOrderThreadTraverse(ThreadNode *head)
{
    if (head == NULL) {
        return;
    }

    for (ThreadNode *p = FirstNode(head); p != head; p = NextNode(p)) {
        printf("%c ", p->data);
    }
}

/*
 * ReverseInOrder —— 反向遍历（从最后一个结点开始，一路找前驱）
 * 参数：head
 * 返回：无
 *
 * 用来验证"前驱线索"是否也建对了。
 * 输出应该是中序序列的倒序：G C F A E H B D
 */
void ReverseInOrder(ThreadNode *head)
{
    if (head == NULL) {
        return;
    }

    /* 头结点的 rchild 正好指向中序最后一个结点，直接从它开始往左找 */
    for (ThreadNode *p = head->rchild; p != head; p = PreNode(p)) {
        printf("%c ", p->data);
    }
}

/*
 * PrintThreadTable —— 打印每个结点的 tag 和线索指向，肉眼核对
 * 参数：head
 * 返回：无
 *
 * 这个表是学习线索二叉树的"照妖镜"：
 * 你能一眼看出哪些指针是真孩子、哪些是线索。
 */
void PrintThreadTable(ThreadNode *head)
{
    printf("  结点 | ltag | lchild 指向 | rtag | rchild 指向\n");
    printf("  -----+------+-------------+------+-------------\n");

    for (ThreadNode *p = FirstNode(head); p != head; p = NextNode(p)) {
        char lbuf[16], rbuf[16];

        if (p->lchild == NULL) {
            snprintf(lbuf, sizeof(lbuf), "NULL");
        } else if (p->lchild == head) {
            snprintf(lbuf, sizeof(lbuf), "head");
        } else {
            snprintf(lbuf, sizeof(lbuf), "%c%s", p->lchild->data,
                     (p->ltag == 1) ? "(线索)" : "");
        }

        if (p->rchild == NULL) {
            snprintf(rbuf, sizeof(rbuf), "NULL");
        } else if (p->rchild == head) {
            snprintf(rbuf, sizeof(rbuf), "head");
        } else {
            snprintf(rbuf, sizeof(rbuf), "%c%s", p->rchild->data,
                     (p->rtag == 1) ? "(线索)" : "");
        }

        printf("   %c   |  %d   | %-11s |  %d   | %s\n",
               p->data, p->ltag, lbuf, p->rtag, rbuf);
    }
}

/*
 * FreeThreadTree —— 释放线索树
 * 参数：head
 * 返回：无
 *
 * 【坑】不能像普通二叉树那样递归释放！
 * 因为线索指针会"指回去"，递归会无限循环。
 * 正确做法：按线索遍历，把每个结点单独 free。
 * 注意 head 也要 free。
 */
void FreeThreadTree(ThreadNode *head)
{
    if (head == NULL) {
        return;
    }

    ThreadNode *p = FirstNode(head);
    while (p != head) {
        ThreadNode *next = NextNode(p);   /* 先记下下一个，再 free */
        free(p);
        p = next;
    }
    free(head);
}

/* ============================================================
 * 三、测试
 * ============================================================ */
int main(void)
{
    printf("========== 中序线索二叉树 ==========\n\n");

    ThreadNode *root = BuildDemoTree();
    if (root == NULL) {
        return 1;
    }

    printf("【0】线索化之前的树：\n");
    printf("              A\n");
    printf("            /   \\\n");
    printf("           B     C\n");
    printf("          / \\   / \\\n");
    printf("         D   E F   G\n");
    printf("            /\n");
    printf("           H\n\n");

    /* ---------- 1. 线索化 ---------- */
    printf("【1】中序线索化\n");
    ThreadNode *head = CreateInThread(root);
    if (head == NULL) {
        return 1;
    }
    printf("  线索化完成。头结点 head 的 lchild 指向根 %c\n", head->lchild->data);
    printf("  头结点 head 的 rchild 指向中序最后一个结点 %c\n\n", head->rchild->data);

    /* ---------- 2. 看线索表 ---------- */
    printf("【2】逐结点查看 ltag / rtag（这就是考卷上要你标的表）\n");
    PrintThreadTable(head);
    printf("\n");

    /* ---------- 3. 用线索遍历 ---------- */
    printf("【3】用线索遍历（不递归、不用栈）\n");
    printf("  中序（正）：");
    InOrderThreadTraverse(head);
    printf("\n");
    printf("  中序（倒）：");
    ReverseInOrder(head);
    printf("\n");
    printf("  正序应该是：D B H E A F C G\n");
    printf("  倒序应该是：G C F A E H B D\n\n");

    /* ---------- 4. 找某个结点的前驱后继 ---------- */
    printf("【4】随便挑几个结点，看它的前驱和后继\n");
    char targets[] = {'D', 'A', 'E', 'G'};
    for (int i = 0; i < 4; i++) {
        /* 先找到这个结点（演示用，直接遍历找） */
        ThreadNode *p = FirstNode(head);
        while (p != head && p->data != targets[i]) {
            p = NextNode(p);
        }
        if (p == head) {
            continue;
        }

        ThreadNode *pr = PreNode(p);
        ThreadNode *nx = NextNode(p);

        printf("  结点 %c：", p->data);
        if (pr == head) {
            printf("前驱 = 无（是第一个）");
        } else {
            printf("前驱 = %c", pr->data);
        }
        if (nx == head) {
            printf("，后继 = 无（是最后一个）\n");
        } else {
            printf("，后继 = %c\n", nx->data);
        }
    }
    printf("\n");

    /* ---------- 5. 两种找后继的规则对照 ---------- */
    printf("【5】找后继的两条规则（背下来）\n");
    printf("  规则一：rtag == 1 → 后继就是 p->rchild（线索直接给答案）\n");
    printf("  规则二：rtag == 0 → 后继是 p 的右子树中最左下的结点\n");
    printf("  验证：\n");
    printf("    A 的 rtag=%d（有右子树）→ 后继应是 C 子树最左下 = %c\n",
           head->lchild->rtag, NextNode(head->lchild)->data);
    printf("    D 的 rtag=%d（是线索）  → 后继就是右线索 = %c\n",
           FirstNode(head)->rtag, FirstNode(head)->rchild->data);
    printf("\n");

    /* ---------- 6. 线索化的意义 ---------- */
    printf("【6】线索化的意义\n");
    printf("  普通二叉树：找后继必须从根重新走一遍，O(n) 或 O(h)\n");
    printf("  线索二叉树：找后继 O(1)（有线索）或 O(h)（钻右子树），均摊 O(1)\n");
    printf("  空间：线索遍历不需要栈，O(1)；递归遍历需要 O(h) 的栈\n\n");

    FreeThreadTree(head);
    head = NULL;
    printf("线索树已释放（注意：必须按线索遍历释放，不能递归释放）。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
