/*
 * ============================================================
 * 04_bitree_traverse_recursive.c —— 二叉树的四种遍历（递归版）
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 遍历是二叉树这一章的"命根子"。408 里所有二叉树的题，
 * 十道有八道是"遍历一下、顺手做点事"。
 *
 * 本文件把四个遍历全部写一遍，并且把【递归的进出过程】打印出来，
 * 让你亲眼看到"函数是怎么一层层进去、又一层层回来的"。
 *
 *   先序 PreOrder  ：根 → 左 → 右
 *   中序 InOrder   ：左 → 根 → 右
 *   后序 PostOrder ：左 → 右 → 根
 *   层次 LevelOrder：一层一层从左到右（这个不是递归，用队列）
 *
 * 【一个比喻，帮你永远记住三种顺序】
 * 把二叉树想成一个"公司组织架构"：你是老板（根），
 * 手下有左部门和右部门，每个部门里又是同样的小架构。
 * 现在你要"视察"所有人：
 *   - 先序：进公司先给老板打招呼，再去左部门、右部门  →（先管自己）
 *   - 中序：先把左部门的人都见完，再跟老板握手，再去右部门 →（自己夹中间）
 *   - 后序：左部门、右部门全见完，最后才跟老板汇报 →（最后管自己）
 *
 * 【一句话记忆法（考点）】
 * "先序/中序/后序"里的"先/中/后"，说的都是【根】被访问的时机。
 * 左子树永远先于右子树，这一点三种顺序都一样，不会变。
 *
 * 【本文件用的树】
 *
 *               A
 *             /   \
 *            B     C
 *           / \   / \
 *          D   E F   G
 *             /
 *            H
 *
 * 注意 E 有一个左孩子 H，这样树是不平衡的，更有代表性。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 04_bitree_traverse_recursive.c -o 04_bitree_traverse_recursive.exe
 *   ./04_bitree_traverse_recursive.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

/* 二叉链表结点：和 03 号文件一模一样 */
typedef struct BTNode {
    char data;
    struct BTNode *lchild;
    struct BTNode *rchild;
} BTNode;

/* ============================================================
 * 一、造结点 / 建树 / 释放
 * ============================================================ */

/*
 * NewNode —— 造一个叶子结点（左右都空）
 */
BTNode *NewNode(char c)
{
    BTNode *p = (BTNode *)malloc(sizeof(BTNode));
    if (p == NULL) {
        printf("  [错误] 内存分配失败\n");
        return NULL;
    }
    p->data = c;
    p->lchild = NULL;
    p->rchild = NULL;
    return p;
}

/*
 * BuildDemoTree —— 手工搭出本文件开头画的那棵 A~H 的树
 * 返回：根 A
 *
 * 【为什么不写"前序建树"？】
 * 因为这一节的重点是"遍历"，不是"建树"。
 * 手工一个个连指针，反而能让你看清树的结构。
 * 每个 NewNode 都可能返回 NULL（内存不够），所以统一检查一次。
 */
BTNode *BuildDemoTree(void)
{
    BTNode *A = NewNode('A');
    BTNode *B = NewNode('B');
    BTNode *C = NewNode('C');
    BTNode *D = NewNode('D');
    BTNode *E = NewNode('E');
    BTNode *F = NewNode('F');
    BTNode *G = NewNode('G');
    BTNode *H = NewNode('H');

    if (A == NULL || B == NULL || C == NULL || D == NULL ||
        E == NULL || F == NULL || G == NULL || H == NULL) {
        printf("  [错误] 建树失败\n");
        return NULL;
    }

    /* 把关系一个个接起来：父->lchild / 父->rchild */
    A->lchild = B;   A->rchild = C;
    B->lchild = D;   B->rchild = E;
    C->lchild = F;   C->rchild = G;
    E->lchild = H;

    return A;
}

/* 后序释放：先左、再右、最后自己 */
void FreeBT(BTNode *T)
{
    if (T == NULL) {
        return;
    }
    FreeBT(T->lchild);
    FreeBT(T->rchild);
    free(T);
}

/* ============================================================
 * 二、三种递归遍历（带过程追踪版）
 * ============================================================ */

/*
 * 下面三个函数都有一个额外参数 depth，用来打印"我在第几层"。
 * 真正的考试代码里没有这个参数，加上它纯粹是为了让你看见递归的走向。
 * 你可以把 depth 理解成"当前递归走了多深"，根是 0。
 */

/*
 * PreOrderTrace —— 先序遍历（带过程追踪）
 * 参数：T、depth
 * 返回：无
 *
 * 【递归三要素】
 *   ① 终止条件：T == NULL 直接返回
 *   ② 每层做什么：访问根，然后递归左，再递归右
 *   ③ 返回值：无（只是打印，不需要返回东西）
 *
 * 【执行轨迹】以 A 为根时：
 *   enter A (层0) → 打印 A → enter B → 打印 B → enter D → 打印 D
 *   → D 的左是 NULL(返回) → D 的右是 NULL(返回) → exit D
 *   → enter E → 打印 E → enter H → 打印 H → H 左右都空 → exit H
 *   → E 的右空 → exit E → exit B
 *   → enter C → ...
 * 你会发现：打印顺序 = 你"第一次踩到"这个结点的顺序。
 */
void PreOrderTrace(BTNode *T, int depth)
{
    if (T == NULL) {
        return;
    }

    for (int k = 0; k < depth; k++) {
        printf("  ");
    }
    printf("[进] 先序访问 %c（第 %d 层，depth=%d）\n", T->data, depth + 1, depth);

    PreOrderTrace(T->lchild, depth + 1);
    PreOrderTrace(T->rchild, depth + 1);

    for (int k = 0; k < depth; k++) {
        printf("  ");
    }
    printf("[出] %c 的左右都处理完了\n", T->data);
}

/*
 * InOrderTrace —— 中序遍历（带过程追踪）
 * 参数：T、depth
 * 返回：无
 *
 * 【关键差异】printf 从"递归前"挪到了"两次递归之间"。
 * 就这一个位置的变化，输出顺序完全不同。
 * 中序遍历的特点是：一个结点被打印时，它的【整棵左子树】已经打印完了。
 */
void InOrderTrace(BTNode *T, int depth)
{
    if (T == NULL) {
        return;
    }

    InOrderTrace(T->lchild, depth + 1);

    for (int k = 0; k < depth; k++) {
        printf("  ");
    }
    printf(">>> 中序访问 %c（第 %d 层）\n", T->data, depth + 1);

    InOrderTrace(T->rchild, depth + 1);
}

/*
 * PostOrderTrace —— 后序遍历（带过程追踪）
 * 参数：T、depth
 * 返回：无
 *
 * 后序的特点：一个结点被打印时，它的左右子树都已经打印完了。
 * 所以后序序列的【最后一个】一定是根。
 * 这个性质在"由后序+中序还原二叉树"里是解题的钥匙。
 */
void PostOrderTrace(BTNode *T, int depth)
{
    if (T == NULL) {
        return;
    }

    PostOrderTrace(T->lchild, depth + 1);
    PostOrderTrace(T->rchild, depth + 1);

    for (int k = 0; k < depth; k++) {
        printf("  ");
    }
    printf("<<< 后序访问 %c（第 %d 层）\n", T->data, depth + 1);
}

/*
 * 下面三个是"纯净版"，只输出序列，不打印过程。
 * 考试就写这种。注意三者代码只差 printf 的位置。
 */
void PreOrder(BTNode *T)
{
    if (T == NULL) {
        return;
    }
    printf("%c ", T->data);
    PreOrder(T->lchild);
    PreOrder(T->rchild);
}

void InOrder(BTNode *T)
{
    if (T == NULL) {
        return;
    }
    InOrder(T->lchild);
    printf("%c ", T->data);
    InOrder(T->rchild);
}

void PostOrder(BTNode *T)
{
    if (T == NULL) {
        return;
    }
    PostOrder(T->lchild);
    PostOrder(T->rchild);
    printf("%c ", T->data);
}

/* ============================================================
 * 三、层次遍历（用队列，不用递归）
 * ============================================================ */

#define QMAX 100

/*
 * LevelOrder —— 层次遍历：从上到下、从左到右，一层一层来
 * 参数：T
 * 返回：无
 *
 * 【为什么层次遍历不能用递归？】
 * 递归天生是"一条道走到黑"（深度优先），而层次遍历要求"广度优先"：
 * 把同一层的所有结点都处理完，才轮到下一层。
 * 这需要"先来的先处理"——正是【队列】的特性。
 *
 * 【算法步骤（务必背下来）】
 *   ① 根入队
 *   ② 队列非空时循环：
 *        a. 队头出队，访问它
 *        b. 如果它有左孩子，左孩子入队
 *        c. 如果它有右孩子，右孩子入队
 *
 * 【为什么先左后右？】因为题目要求"从左到右"。
 * 如果先右后左入队，出来的就是"从右到左"，就错了。
 *
 * 【走查】以上面的树为例：
 *   初始队列：[A]
 *   出 A，打印 A，入 B、C      → 队列 [B, C]
 *   出 B，打印 B，入 D、E      → 队列 [C, D, E]
 *   出 C，打印 C，入 F、G      → 队列 [D, E, F, G]
 *   出 D，打印 D（无孩子）     → 队列 [E, F, G]
 *   出 E，打印 E，入 H         → 队列 [F, G, H]
 *   出 F，打印 F               → 队列 [G, H]
 *   出 G，打印 G               → 队列 [H]
 *   出 H，打印 H               → 队列 []
 *   结果：A B C D E F G H
 */
void LevelOrder(BTNode *T)
{
    if (T == NULL) {
        return;
    }

    BTNode *q[QMAX];               /* 队列：存的是结点指针，不是结点本身 */
    int front = 0, rear = 0;       /* front 指向队头，rear 指向"下一个空位" */

    q[rear++] = T;                 /* ① 根入队 */

    while (front < rear) {         /* ② 队列不空（front == rear 就是空） */
        BTNode *p = q[front++];    /* a. 出队 */

        printf("%c ", p->data);    /*    访问 */

        if (p->lchild != NULL) {
            if (rear < QMAX) {
                q[rear++] = p->lchild;   /* b. 左孩子入队 */
            }
        }
        if (p->rchild != NULL) {
            if (rear < QMAX) {
                q[rear++] = p->rchild;   /* c. 右孩子入队 */
            }
        }
    }
}

/*
 * LevelOrderByLevel —— 层次遍历，但按"层"分开打印
 * 参数：T
 * 返回：树的层数（高度）
 *
 * 【技巧】每一轮开始前，队列里正好是"这一层"的全部结点，
 * 个数 = rear - front。把这批全部处理完，就正好处理完一层。
 * 这个"记录当前层结点数"的技巧，是 408 求树宽、求每层最大值的基础。
 */
int LevelOrderByLevel(BTNode *T)
{
    if (T == NULL) {
        return 0;
    }

    BTNode *q[QMAX];
    int front = 0, rear = 0;
    int level = 1;

    q[rear++] = T;

    while (front < rear) {
        int cnt = rear - front;    /* 本轮要处理的结点个数 = 当前层结点数 */
        printf("  第 %d 层（%d 个结点）：", level, cnt);

        for (int i = 0; i < cnt; i++) {
            BTNode *p = q[front++];
            printf("%c ", p->data);

            if (p->lchild != NULL && rear < QMAX) {
                q[rear++] = p->lchild;
            }
            if (p->rchild != NULL && rear < QMAX) {
                q[rear++] = p->rchild;
            }
        }
        printf("\n");
        level++;
    }

    return level - 1;              /* 循环里多加了 1，减回去 */
}

/* ============================================================
 * 四、对比总结用的小工具
 * ============================================================ */

/*
 * PrintTreeShape —— 横向打印，方便对照
 */
void PrintTreeShape(BTNode *T, int depth)
{
    if (T == NULL) {
        return;
    }
    PrintTreeShape(T->rchild, depth + 1);
    for (int k = 0; k < depth; k++) {
        printf("    ");
    }
    printf("%c\n", T->data);
    PrintTreeShape(T->lchild, depth + 1);
}

/* ============================================================
 * 五、测试
 * ============================================================ */
int main(void)
{
    printf("========== 二叉树的四种遍历（递归版）==========\n\n");

    BTNode *root = BuildDemoTree();
    if (root == NULL) {
        return 1;
    }

    printf("【0】这棵树长这样（横着打印，顺时针转 90 度看）：\n");
    printf("         A\n");
    printf("       /   \\\n");
    printf("      B     C\n");
    printf("     / \\   / \\\n");
    printf("    D   E F   G\n");
    printf("       /\n");
    printf("      H\n\n");
    printf("  实际打印：\n");
    PrintTreeShape(root, 1);
    printf("\n");

    /* ---------- 1. 三个纯净序列 ---------- */
    printf("【1】三种遍历序列（必背）\n");
    printf("  先序（根左右）：");  PreOrder(root);  printf("\n");
    printf("  中序（左根右）：");  InOrder(root);   printf("\n");
    printf("  后序（左右根）：");  PostOrder(root); printf("\n");
    printf("\n");
    printf("  【核对诀窍】\n");
    printf("    先序第一个 = 根 = A √\n");
    printf("    后序最后一个 = 根 = A √\n");
    printf("    中序里，根的左边全是左子树，右边全是右子树 √\n\n");

    /* ---------- 2. 层次遍历 ---------- */
    printf("【2】层次遍历（队列实现）\n");
    printf("  序列：");
    LevelOrder(root);
    printf("\n\n");

    printf("【3】层次遍历 + 按层分组\n");
    int h = LevelOrderByLevel(root);
    printf("  树的高度 = %d\n\n", h);

    /* ---------- 3. 递归过程追踪 ---------- */
    printf("【4】先序遍历的递归过程（看清楚怎么进去怎么出来）\n");
    PreOrderTrace(root, 0);
    printf("\n");

    printf("【5】中序遍历的递归过程（注意 >>> 出现的时机）\n");
    InOrderTrace(root, 0);
    printf("\n");

    printf("【6】后序遍历的递归过程（注意 <<< 出现在最后）\n");
    PostOrderTrace(root, 0);
    printf("\n");

    /* ---------- 4. 小结 ---------- */
    printf("【7】复杂度小结\n");
    printf("  时间复杂度：每个结点恰好访问一次 → O(n)\n");
    printf("  空间复杂度：取决于递归栈深度 = 树高 h\n");
    printf("              最好情况（平衡）O(log n)，最坏（单链表状）O(n)\n");
    printf("  层次遍历的空间：队列最多同时存一层结点 → 最坏 O(n)\n\n");

    FreeBT(root);
    root = NULL;
    printf("树已释放。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
